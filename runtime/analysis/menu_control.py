"""Loopback-only UI and one owned VM. Python stdlib HTTP, existing Pillow decoder."""
import argparse
import base64
from collections import deque
import fcntl
import importlib.util
import io
import json
import os
from pathlib import Path
import queue
import secrets
import signal
import socket
import subprocess
import threading
import time
import webbrowser
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

from menu_live import KEYS, FirmwareFault,FirmwareMonitor, camera_input_module, control_catalog, receive_message, send_message

BASE = Path(__file__).resolve().parent
ROOT = BASE.parents[1]
UI = ROOT / 'analysis/qemu-control'
SETTINGS_FIRMWARE_SHA='2ea02f7ecbc5bb917316fe8ef4ce5ffd87eb66efaae78ba2ce11420552df539b'
spec = importlib.util.spec_from_file_location('start_menu', BASE / 'start-menu.py')
launcher = importlib.util.module_from_spec(spec)
spec.loader.exec_module(launcher)


def native_display_environment(env, native_display):
    """Configure the native window without choosing the QEMU build.

    An isolated USB-Ethernet run names a candidate build that carries the sysbus
    xHCI controller. Overwriting that choice here makes `-device usb-net` fail
    with "No 'usb-bus' bus found", so an explicit build survives.
    """
    env.update(MENU_NATIVE_WINDOW='1', QEMU_NATIVE_DISPLAY=native_display,
               QEMU_NATIVE_INPUT='1')
    env.setdefault('QEMU_SYSTEM_DIR',
                   str(BASE.parent / 'sources/qemu-11.1.2/build-sony-ui'))
    return env


def terminate_owned(process):
    """Legacy entry point: wait only; never signal an owned VM."""
    return wait_functional_camera_owner(process)


def terminate_host_disk_owner(process):
    """Legacy entry point: retain the disk owner until natural exit."""
    return wait_functional_camera_owner(process)


def wait_functional_camera_owner(process):
    """Wait for the launcher's guarded QMP shutdown; never signal its VM group."""
    process.wait(timeout=65)
    try:os.killpg(process.pid, 0)
    except ProcessLookupError:return
    raise RuntimeError('功能相机进程组尚未退出；保留VM与租约，不发送TERM/KILL')


def _env_bool(name, default):
    raw = os.environ.get(name)
    if raw is None or not str(raw).strip():
        return bool(default)
    value = str(raw).strip().lower()
    if value in ('1', 'true', 'yes', 'on'):
        return True
    if value in ('0', 'false', 'no', 'off'):
        return False
    return bool(default)


class VM:
    def __init__(self, command=None, native_display=None,natural_boot=False,usb_net=False,instance=None,persistent_storage=False,storage_instance=None,boot_profile='direct-bootin',settings_restart=False):
        if native_display not in (None, 'none', 'gtk', 'sdl'):
            raise ValueError('不支持的原生显示后端')
        self.command = command or ['bash', str(BASE / 'run-menu-probe.sh')]
        self.mock = command is not None
        self.supports_input_lifecycle = not self.mock
        self.input_lifecycle = False
        self.touch_input = False
        self.input_state = {'held': [], 'uncertain_codes': [], 'error': ''}
        self.native_display = native_display
        self.continuous_display = native_display is not None and not self.mock
        self.lcd_stream = None
        # The isolated USB-Ethernet switch only exists when this run launched with
        # the candidate build and the derived launcher/DTB.
        self.usb_net = bool(usb_net)
        if boot_profile not in ('direct-bootin','original-init-cold') or (boot_profile=='original-init-cold' and (command is not None or not natural_boot or usb_net)):
            raise ValueError('原冷启动需要真实原生窗口与隔离内部盘；其它设备使用兼容启动')
        self.boot_profile=boot_profile
        self.ram_enabled=False
        self.ram_qemu=None
        self.ram_snapshot=None
        self.ram_restored=False
        self._ram_restore=None
        self.auto_wake_enabled = _env_bool('A7C2_AUTO_WAKE', True)
        self.virtual_lens_hud_enabled = _env_bool('A7C2_VIRTUAL_LENS_HUD', True)
        self.usb_device_build = None
        self.usb_device_enabled = False
        if not self.mock and self.boot_profile == 'original-init-cold':
            try:
                from sony_usb_device import discover_candidate
                self.usb_device_build = discover_candidate(os.environ.get('A7C2_USB_DEVICE_BUILD') or None)
            except (OSError, ValueError):
                self.usb_device_build = None
            if _env_bool('A7C2_RAM_MODE', False):
                try:
                    from original_ram_restore import window_binary
                    self.ram_qemu = str(window_binary())
                    self.ram_enabled = True
                except (OSError, ValueError):
                    self.ram_enabled = False
                    self.ram_qemu = None
            if not self.ram_enabled and self.usb_device_build is not None and _env_bool('A7C2_ENABLE_USB_DEVICE', True):
                self.usb_device_enabled = True
        self.persistent_storage=bool(persistent_storage or boot_profile=='original-init-cold')
        # Default off.  Only this explicit flag admits the reviewed RAM capture card plus
        # independent internal settings disk combination; every other route is unchanged.
        self.settings_restart=bool(settings_restart)
        if self.settings_restart:
            if not natural_boot or command is not None or boot_profile!='direct-bootin':
                raise ValueError('内部设置盘组合需要真实原生兼容启动')
            self.persistent_storage=True
        self.storage_context=None
        self.storage_lease=None
        self.storage_instance=str(Path(storage_instance).absolute()) if storage_instance is not None else None
        self.wifi = None
        self.cmos_source = None
        self.video_recording = None
        self.sd_card = None
        self.sd_pending = 0
        self.natural_boot=natural_boot
        self.lcd_changed = None
        self.run_dir = ''
        self.custom_firmware=False
        self.firmware_selection=None
        self.firmware_verification=None
        self.sd_export=None
        self.card_seed=None
        self.host_sd_lease=None
        self.host_sd_context=None
        self.shutdown_done=threading.Event()
        self.lock = threading.RLock()
        self.state = 'disconnected'
        self.error = ''
        self.firmware_fault=''
        self.cleanup_error=''
        self.functional_camera=False
        self.owned_process=None
        self.snapshot = None
        self.png = None
        self.rgb = None
        self.stale = True
        self.events = deque(maxlen=12)
        self.event_id = 0
        self.thread = None
        self.cancel = threading.Event()
        self.commands = queue.Queue(maxsize=8)
        self.busy = ''
        self.log_path = ''
        if instance is not None:
            from instance_lifecycle import Instance
            self.instance = Instance(instance)
        else:
            self.instance = None
        self.instance_lease = None
        self.settings_generation = None
        self.settings_saved = None

    def _release_instance_lease(self, process=None):
        if self.instance_lease is None:
            return
        if process is not None:
            if process.poll() is None:
                raise RuntimeError('实例仍有运行进程；保留生命周期租约')
            try:
                os.killpg(process.pid, 0)
            except ProcessLookupError:
                pass
            else:
                raise RuntimeError('实例进程组仍未退出；保留生命周期租约')
        self.instance_lease.__exit__(None, None, None)
        self.instance_lease = None

    def _release_host_sd_lease(self,process=None):
        if self.host_sd_context is None:return
        if process is not None:
            if process.poll() is None:raise RuntimeError('宿主磁盘VM仍运行；保留租约')
            try:os.killpg(process.pid,0)
            except ProcessLookupError:pass
            else:raise RuntimeError('宿主磁盘VM子进程仍运行；保留租约')
        inherited=self.host_sd_lease.pop('inherited_fd',None)
        if inherited is not None:os.close(inherited)
        self.host_sd_context.__exit__(None,None,None)
        self.host_sd_context=self.host_sd_lease=None

    def _release_storage_lease(self,process=None):
        if self.storage_context is None:return
        if process is not None:
            if process.poll() is None:raise RuntimeError('内部磁盘VM仍运行；保留租约')
            try:os.killpg(process.pid,0)
            except ProcessLookupError:pass
            else:raise RuntimeError('内部磁盘VM子进程未退出；保留租约')
        inherited=self.storage_lease.pop('inherited_fd',None)
        if inherited is not None:os.close(inherited)
        self.storage_context.__exit__(None,None,None)
        self.storage_context=self.storage_lease=None

    def reset_instance(self, expected_generation, *, confirmed):
        """Host-only logical reset; guest Backup export/restore is separate."""
        with self.lock:
            if self.instance is None:
                raise ValueError('本控制器未绑定持久实例')
            if (self.instance_lease is not None or self.cleanup_error or self.owned_process is not None
                    or (self.thread and self.thread.is_alive())):
                raise ValueError('实例尚未完成停止和清理；不能重置')
            return self.instance.reset(expected_generation, confirmed=confirmed)

    def reset_configuration(self, *, confirmed):
        """Stopped-instance logical reinitialization; preserve virtual SD/history."""
        with self.lock:
            if self.instance is None:raise ValueError('本控制器未绑定持久实例')
            if (self.instance_lease is not None or self.cleanup_error or self.owned_process is not None
                    or (self.thread and self.thread.is_alive())):
                raise ValueError('请先 OFF 并等待相机保存与退出完成')
            from settings_instance import load_for_boot
            with self.instance.run_lease() as token:
                current=load_for_boot(token,SETTINGS_FIRMWARE_SHA)
                if confirmed is not True:
                    from setting_store import StoreError
                    raise StoreError('explicit reset confirmation required')
                if current['generation'] is None:raise ValueError('当前相机尚无保存的配置')
                if self.boot_profile=='original-init-cold':
                    from persistent_settings import reset
                    if self.storage_instance is None:raise ValueError('当前相机尚无已选内部盘')
                    transaction=reset(self.storage_instance,lambda:token.reset(current['generation'],confirmed=confirmed))
                    result=transaction['configuration']
                    self.ram_snapshot=None
                else:result=token.reset(current['generation'],confirmed=confirmed)
            self.settings_generation=result['generation']
            self.settings_saved={k:v for k,v in result.items() if k!='data'}
            self.stale=True
            self.event('当前相机配置已重新初始化；虚拟SD与历史运行资料保留',kind='storage')
            return self.settings_saved

    def configure_storage(self,enabled):
        with self.lock:
            if type(enabled) is not bool or self.mock or not self.natural_boot:
                raise ValueError('内部单盘需要真实原生启动与明确开关')
            if not self.status()['can_start'] or self.state not in ('disconnected','exited','error'):
                raise ValueError('先保存退出 VM，再选择内部存储')
            if not enabled and self.boot_profile=='original-init-cold':
                raise ValueError('原冷启动需要保留内部持久磁盘')
            self.persistent_storage=enabled
            self.event('下一次启动使用内部持久盘' if enabled else '下一次启动使用原启动镜像',kind='firmware')

    def configure_ram(self,enabled):
        with self.lock:
            if type(enabled) is not bool or self.mock or self.boot_profile!='original-init-cold':
                raise ValueError('RAM 模式需要原冷启动与真实内部盘')
            if not self.status()['can_start'] or self.state not in ('disconnected','exited','error'):
                raise ValueError('先保存退出当前 VM，再选择 RAM 模式')
            if enabled:
                from original_ram_restore import window_binary
                binary=window_binary()
                self.ram_qemu=str(binary)
                self.usb_device_enabled=False
            self.ram_enabled=enabled
            if not enabled:self.ram_snapshot=None
            self.event('下一次启动启用 RAM 保存/恢复（已自动关闭 USB 设备）' if enabled else '下一次启动使用普通冷启动',kind='firmware')

    def configure_usb_device(self,enabled):
        with self.lock:
            if type(enabled) is not bool or self.mock or self.boot_profile!='original-init-cold':
                raise ValueError('相机 USB 设备需要原冷启动与真实原生控制器')
            if not self.status()['can_start'] or self.state not in ('disconnected','exited','error'):
                raise ValueError('先保存退出当前 VM，再切换相机 USB 设备')
            if enabled:
                from sony_usb_device import discover_candidate
                receipt=discover_candidate(os.environ.get('A7C2_USB_DEVICE_BUILD') or None)
                if not receipt:
                    raise ValueError('尚未找到已验证的 USB 设备 QEMU 构建；请先运行 ./build-qemu.sh --stage-only --sony-device --ram-state')
                self.usb_device_build=receipt
                self.ram_enabled=False
                self.ram_snapshot=None
            self.usb_device_enabled=enabled
            self.event('下一次启动启用相机 USB 设备（「连接电脑」可用）' if enabled else '下一次启动关闭相机 USB 设备',kind='firmware')

    def configure_auto_wake(self,enabled):
        with self.lock:
            if type(enabled) is not bool or self.mock or not self.natural_boot:
                raise ValueError('省电自动唤醒需要真实原生启动')
            if not self.status()['can_start'] or self.state not in ('disconnected','exited','error'):
                raise ValueError('先保存退出当前 VM，再切换省电自动唤醒')
            self.auto_wake_enabled=enabled
            self.event('下一次启动开启省电自动唤醒（按任意键唤醒并自动重置 60 秒省电计时）' if enabled else '下一次启动关闭省电自动唤醒',kind='firmware')

    def configure_virtual_lens_hud(self,enabled):
        with self.lock:
            if type(enabled) is not bool or self.mock or not self.natural_boot:
                raise ValueError('虚拟镜头 HUD 需要真实原生启动')
            if not self.status()['can_start'] or self.state not in ('disconnected','exited','error'):
                raise ValueError('先保存退出当前 VM，再切换虚拟镜头 HUD')
            self.virtual_lens_hud_enabled=enabled
            self.event('下一次启动开启虚拟镜头 HUD 与软件拍摄/回放' if enabled else '下一次启动关闭虚拟镜头 HUD 与软件拍摄/回放',kind='firmware')

    def save_ram(self):
        with self.lock:
            if self.state!='running' or not self.ram_enabled or not self.ram_qemu:
                raise ValueError('当前运行没有启用已验证的 RAM 模式')
            free=os.statvfs(self.run_dir)
            if free.f_bavail*free.f_frsize<69*1024**3:
                raise ValueError('RAM 保存需要 5GiB 流预算和 64GiB 可用余量')
            try:self.commands.put_nowait({'action':'export_sd','_shutdown':True,'_ram_capture':True})
            except queue.Full:raise ValueError('命令队列已满；RAM 保存尚未请求') from None
            self.shutdown_done.clear();self.state='stopping'
            self.event('正在保存设置、SD 和 RAM；正常退出后可恢复',kind='storage')
        if not self.shutdown_done.wait(1800):raise RuntimeError('RAM 保存/退出尚未完成；原 VM 与租约保留')
        if self.thread:self.thread.join(timeout=15)
        with self.lock:
            if not self.status()['can_start'] or self.state!='exited' or not self.ram_snapshot:
                raise RuntimeError('RAM 保存未完成：'+self.error)
            result=json.loads((Path(self.run_dir)/'result.json').read_bytes())
            if not (result.get('verified') is True and result.get('ram_capture_verified') is True
                    and result.get('owner_group_exited') is True and result.get('qmp_exit',{}).get('returncode')==0):
                self.ram_snapshot=None
                raise RuntimeError('原 RAM 源尚未完成正常 QMP/owner 退出')
            return dict(self.ram_snapshot)

    def restore_ram(self):
        with self.lock:
            if not self.ram_enabled or not self.ram_snapshot or not self.status()['can_start']:
                raise ValueError('先保存 RAM 并等待原 VM 正常退出')
            self._ram_restore=self.ram_snapshot['stream']
            try:self.start()
            except BaseException:
                self._ram_restore=None
                raise
            self.event('RAM 恢复已请求；等待同盘身份及原 AP 续行读回',kind='firmware')

    def select_firmware_test(self, source=None, destination=None):
        from firmware_development import stage_file, original_overlay,guest_path
        with self.lock:
            if not self.natural_boot or self.mock:
                raise ValueError('文件测试需要真实原生启动控制器')
            if not self.status()['can_start'] or self.state not in ('disconnected','exited','error'):
                raise ValueError('先 OFF 并等待保存及全部 VM 进程退出，再选择测试文件')
            base=BASE/'firmware-tests'
            if destination is None:
                destination=((self.firmware_selection or {}).get('guest_path') or (self.firmware_selection or {}).get('restore_path','/usr/lib/appFw.so')) if source is None else '/usr/lib/appFw.so'
            guest_path(destination)
            if self.persistent_storage:
                original=BASE/'menu-root'/destination.lstrip('/')
                if not destination.startswith('/usr/') or not original.is_file() or original.is_symlink():
                    raise ValueError('内部盘文件测试需要替换包内已有的 /usr 普通文件，以便恢复原版')
            if source is None:
                selected=dict(overlay=str(original_overlay(base)),original=True,guest_readback_verified=False,restore_path=destination)
            else:selected=stage_file(base,source,destination)
            self.firmware_selection=selected
            self.firmware_verification=None
            self.ram_snapshot=None
            self.event('下一次启动使用原版固件' if source is None else '测试文件已暂存并核对完整摘要；等待原 guest 读回',kind='firmware')
            return dict(selected)

    def check_firmware_test(self):
        with self.lock:
            selected=self.firmware_selection or {}
            if selected and not selected.get('original'):
                path,size,digest=selected['guest_path'],selected['bytes'],selected['sha256']
            else:
                path=selected.get('restore_path','/usr/lib/appFw.so')
                source=BASE/'menu-root'/path.lstrip('/')
                size=source.stat().st_size
                if path=='/usr/lib/appFw.so':digest=SETTINGS_FIRMWARE_SHA
                else:
                    import hashlib
                    with source.open('rb') as stream:digest=hashlib.file_digest(stream,'sha256').hexdigest()
            request=dict(action='firmware_readback',path=path,bytes=size,sha256=digest)
            self.enqueue(request)
            return request

    def event(self, message, kind='status'):
        self.event_id += 1
        self.events.appendleft({'id': self.event_id, 'time': time.time(), 'message': message, 'kind': kind})

    def _sync_video_state(self, vinfo, run_dir=''):
        if not isinstance(vinfo, dict):
            return
        prev = self.video_recording or {}
        merged = {
            'active': bool(vinfo.get('active')),
            'saving': bool(vinfo.get('saving')),
            'elapsed_ms': int(vinfo.get('elapsed_ms') or 0),
            'frames': int(vinfo.get('frames') or 0),
            'mode_switch': int(vinfo.get('mode_switch') or prev.get('mode_switch') or 1),
            'last_clip': vinfo.get('last_clip') if 'last_clip' in vinfo else prev.get('last_clip'),
            'error': vinfo.get('error') if 'error' in vinfo else prev.get('error', ''),
        }
        dropped_to_idle = ((prev.get('active') or prev.get('saving'))
                           and not merged['active'] and not merged['saving'])
        if ('last_clip' not in vinfo) and dropped_to_idle and run_dir:
            receipt = Path(run_dir) / 'last-video-record.json'
            if receipt.is_file():
                try:
                    data = json.loads(receipt.read_text())
                    if data.get('ok') is True:
                        merged['last_clip'] = data
                        merged['error'] = ''
                    elif data.get('error'):
                        merged['error'] = str(data['error'])
                except (OSError, json.JSONDecodeError):
                    pass
        prev_clip = prev.get('last_clip') or {}
        cur_clip = merged.get('last_clip') or {}
        if cur_clip and (cur_clip.get('path'), cur_clip.get('fnv1a64')) != (prev_clip.get('path'), prev_clip.get('fnv1a64')):
            self.event(f'录像已写入虚拟 SD：{cur_clip.get("path", "")} ({cur_clip.get("bytes", 0)} B)', kind='storage')
        elif merged['active'] and not prev.get('active'):
            self.event('正在录制虚拟视频…', kind='storage')
        elif merged['error'] and merged['error'] != prev.get('error'):
            self.event('录像失败：' + merged['error'], kind='storage')
        self.video_recording = merged

    def status(self):
        with self.lock:
            return dict(state=self.state, error=self.error, snapshot=self.snapshot, stale=self.stale,
                        busy=self.busy, pending=self.commands.qsize(), events=list(self.events),
                        keys=list(KEYS), controls=control_catalog(),
                        input_lifecycle=self.input_lifecycle, touch_input=self.touch_input, input_state=self.input_state,
                        power_state='disconnected' if self.state == 'exited' else self.state,
                        can_start=not (self.thread and self.thread.is_alive()) and not (self.owned_process and self.owned_process.poll() is None)
                            and not self.cleanup_error and self.host_sd_context is None and self.instance_lease is None and self.storage_context is None,
                        can_stop=self.state in ('starting','running','faulted'),
                        native_display=self.native_display, continuous_display=self.continuous_display,
                        lcd_stream_error=self.lcd_stream.error if self.lcd_stream else '',
                        mock=self.mock, custom_firmware=self.custom_firmware,sd_export=self.sd_export,
                        firmware_selection=self.firmware_selection,firmware_verification=self.firmware_verification,
                        persistent_storage=self.persistent_storage,storage_instance=self.storage_instance,boot_profile=self.boot_profile,
                        ram_enabled=self.ram_enabled,ram_snapshot=self.ram_snapshot,ram_restored=self.ram_restored,
                        usb_device_enabled=self.usb_device_enabled,usb_device_available=self.usb_device_build is not None,
                        auto_wake_enabled=self.auto_wake_enabled,virtual_lens_hud_enabled=self.virtual_lens_hud_enabled,
                        wifi=self.wifi, usb_net=self.usb_net, cmos_source=self.cmos_source,
                        video_recording=self.video_recording,
                        sd_card=self.sd_card,
                        settings_persistent=self.instance is not None,settings_generation=self.settings_generation,
                        log=self.log_path, run=self.run_dir)

    def start(self):
        if 'A7C2_SINGLE_AP_SOCKETS' in os.environ or 'A7C2_SINGLE_AP_SOCKET_ROOT' in os.environ:
            from single_ap_sockets import admit
            admit()
        with self.lock:
            if self.thread and self.thread.is_alive():
                raise ValueError('已有 VM 正在启动、运行或停止')
            if self.owned_process and self.owned_process.poll() is None:raise ValueError('上一VM尚未清理，请先重试关闭')
            if self.host_sd_context is not None or self.storage_context is not None or self.cleanup_error:
                raise ValueError('上一VM磁盘租约或清理尚未完成；请先重试关闭，不得重启')
            if self.instance_lease is not None:
                raise ValueError('上次实例生命周期尚未结束；请先清理')
            if self.instance is not None:
                token = self.instance.run_lease()
                token.__enter__()
                self.instance_lease = token
            self.firmware_fault=self.cleanup_error=''
            self.ram_restored=False
            if self._ram_restore is None:self.ram_snapshot=None
            from backup_profile import FUNCTIONAL_CAMERA_PROFILE
            self.functional_camera = not self.mock and os.environ.get('A7C2_FUNCTIONAL_CAMERA') == FUNCTIONAL_CAMERA_PROFILE
            self.input_lifecycle = False
            self.touch_input = False
            self.input_state = {'held': [], 'uncertain_codes': [], 'error': ''}
            self.wifi = None; self.cmos_source = None; self.video_recording = None
            self.rgb = None
            self.sd_card = None
            self.sd_pending = 0
            self.state, self.error, self.stale = 'starting', '', True
            self.run_dir = ''
            self.custom_firmware=False
            self.firmware_verification=None
            self.sd_export=None
            self.shutdown_done.clear()
            self.lcd_stream = None
            self.cancel.clear()
            self.commands = queue.Queue(maxsize=8)
            self.event('启动请求已接受；等待构建、锁与串口初始化完成')
            self.thread = threading.Thread(target=self._run, daemon=True)
            try:
                self.thread.start()
            except BaseException:
                self._release_instance_lease()
                self.state = 'disconnected'
                raise

    def _admit_queued(self, command):
        releasing = camera_input_module().is_release(command)
        if (self.sd_pending or (self.sd_card or {}).get('state') in ('ejecting','inserting','uncertain')) and (
                command.get('action') not in ('snapshot','export_sd','sd_card','video_status')) and not releasing:
            self.event('SD 介质变化未收敛；已拒绝排队的 '+str(command.get('action')),kind='storage')
            return False
        return True

    def enqueue(self, command):
        with self.lock:
            releasing = camera_input_module().is_release(command)
            if self.state != 'running' and not (self.state=='faulted' and (command=={'action':'export_sd'} or releasing)):
                raise ValueError('VM 尚未运行')
            card_state=(self.sd_card or {}).get('state')
            if (self.sd_pending or self.busy=='sd_card' or card_state in ('ejecting','inserting','uncertain')) and (
                    not isinstance(command,dict) or command.get('action') not in ('snapshot','export_sd','video_status')) and not releasing:
                raise ValueError('SD 介质变化未收敛；暂停新的机身输入')
            if isinstance(command, dict) and command.get('action') == 'camera_input':
                if not self.input_lifecycle:
                    raise ValueError('当前输入通道不支持按下/释放生命周期')
                camera_input_module().validate_request(command)
                if command['op'] == 'touch' and not self.touch_input:
                    raise ValueError('当前输入通道不支持触屏')
            elif isinstance(command,dict) and command.get('action')=='firmware_readback':
                if self.mock or not self.natural_boot:raise ValueError('固件读回需要真实原生 guest')
                from firmware_development import validate_check
                validate_check(command)
            elif command == {'action': 'snapshot'}:
                pass
            elif command == {'action': 'video_status'}:
                pass
            elif command=={'action':'export_sd'} and self.natural_boot and not self.mock:
                pass
            elif command=={'action':'shutter_cycle'} and self.natural_boot and not self.mock:
                pass
            elif (isinstance(command,dict) and set(command)=={'action','present'}
                  and command['action']=='sd_card' and type(command['present']) is bool):
                if not self.natural_boot or self.mock:raise ValueError('SD hotplug requires the original camera profile')
            elif (isinstance(command,dict) and set(command)=={'action','enabled'}
                  and command['action']=='wifi' and type(command['enabled']) is bool):
                if not self.usb_net:
                    raise ValueError('本次运行未启用隔离网络')
            elif (isinstance(command,dict) and set(command)=={'action','key','position'}
                  and command['action']=='position' and isinstance(command['key'],str)
                  and isinstance(command['position'],str)):
                entry=control_catalog().get(command['key'],{})
                if not entry.get('available') or command['position'] not in entry.get('positions',{}):
                    raise ValueError('未知或不可用的拨盘位置')
            elif (isinstance(command,dict) and command.get('action')=='cmos_source'
                  and (set(command)=={'action','default'} and command['default'] is True
                       or set(command)=={'action','path'} and isinstance(command['path'],str)
                       and len(command['path'])<4096)):
                if not self.natural_boot or self.mock:raise ValueError('CMOS 源需要原生 guest')
            elif (isinstance(command, dict) and set(command) == {'action', 'key'}
                  and command['action'] == 'key' and isinstance(command['key'], str)
                  and command['key'] in KEYS):
                entry = control_catalog()[command['key']]
                if entry.get('positions'):raise ValueError('位置拨盘必须提供选择值')
                if not entry['available']:
                    raise ValueError(entry['unavailable_reason'])
            else:
                raise ValueError('未知按键或控制命令')
            if self.lcd_stream is not None and hasattr(self.lcd_stream, 'nudge'):
                self.lcd_stream.nudge()
            try:
                self.commands.put_nowait(dict(command))
                if command['action']=='sd_card':self.sd_pending+=1
            except queue.Full:
                raise ValueError('命令队列已满，请稍后重试') from None

    def stop(self):
        with self.lock:
            if self.state not in ('starting','running','faulted','stopping'):
                raise ValueError('没有本控制台正在运行的 VM')
            if self.state=='stopping':return
            must_save = self.state in ('running','faulted') or (
                self.state == 'starting' and (self.functional_camera or self.boot_profile == 'original-init-cold'))
            if must_save and self.natural_boot and not self.mock:
                try:self.commands.put_nowait({'action':'export_sd','_shutdown':True})
                except queue.Full:raise ValueError('命令队列已满；尚未关机，请稍后重试') from None
                self.shutdown_done.clear()
                self.state='stopping'
                self.event('正在刷新并保存虚拟SD；保存成功后关闭VM')
                return
            self.state, self.stale = 'stopping', True
            self.cancel.set()
            self.event('停止请求已接受；正在清理本控制台创建的 VM')

    def close(self):
        with self.lock:
            retry_cleanup=self.cleanup_error
            owned=self.owned_process
        if retry_cleanup:
            try:
                if owned is not None:
                    if self.host_sd_context is not None and owned.poll() is None and not self.cancel.is_set():
                        raise RuntimeError('宿主磁盘尚未通过保存；保留VM与租约，须先验证后正常QMP关闭')
                    wait_functional_camera_owner(owned)
                with self.lock:self._release_instance_lease(owned)
                with self.lock:self._release_host_sd_lease(owned)
                with self.lock:self._release_storage_lease(owned)
            except (OSError,subprocess.TimeoutExpired) as error:
                raise RuntimeError('VM清理仍失败：'+str(error)) from error
            with self.lock:
                self.cleanup_error='';self.owned_process=None;self.state='exited'
                self.event('本控制台的VM重试清理完成')
            return
        with self.lock:
            save=self.natural_boot and not self.mock and (
                self.state in ('running','faulted','stopping') or
                self.state == 'starting' and (self.functional_camera or self.boot_profile == 'original-init-cold'))
        if save:
            self.stop()
            if not self.shutdown_done.wait(timeout=30):
                raise RuntimeError('SD保存尚未完成；VM保留运行，请稍后重试')
            with self.lock:
                if self.state in ('running','faulted'):raise RuntimeError('SD保存失败；VM保留运行：'+self.error)
                if self.cleanup_error:raise RuntimeError('VM清理失败：'+self.cleanup_error)
                if self.state!='exited':raise RuntimeError('SD保存/关闭未完成：'+self.error)
        with self.lock:
            self.cancel.set()
        if self.thread:
            self.thread.join(timeout=12)
            if self.thread.is_alive():raise RuntimeError('VM尚未完成退出；窗口保留')
        with self.lock:
            if self.cleanup_error:raise RuntimeError('VM清理失败：'+self.cleanup_error)

    def force_close(self):
        """Explicit user-confirmed teardown of ONLY this controller's owned VM after graceful close failed."""
        import stat
        with self.lock:
            owned = self.owned_process
            run_dir = self.run_dir
            lcd = self.lcd_stream
            thread = self.thread
            self.cancel.set()
            self.state, self.stale = 'stopping', True
        if lcd is not None:
            try:
                lcd.stop()
            except RuntimeError:
                pass
        if run_dir:
            qmp_path = Path(run_dir) / 'qmp.sock'
            try:
                info = qmp_path.lstat()
                if stat.S_ISSOCK(info.st_mode) and info.st_uid == os.geteuid():
                    with socket.socket(socket.AF_UNIX, socket.SOCK_STREAM) as sock:
                        sock.settimeout(3)
                        sock.connect(str(qmp_path))
                        sock.recv(4096)
                        sock.sendall(b'{"execute":"qmp_capabilities"}\n')
                        sock.recv(4096)
                        sock.sendall(b'{"execute":"quit"}\n')
                        sock.recv(4096)
            except OSError:
                pass
        own_group = False
        if owned is not None and owned.pid > 1:
            try:
                own_group = os.getpgid(owned.pid) == owned.pid
            except OSError:
                own_group = False
            try:
                owned.wait(timeout=2)
            except subprocess.TimeoutExpired:
                pass
            for sig, wait_s in ((signal.SIGTERM, 3), (signal.SIGKILL, 2)):
                if own_group:
                    try:
                        os.killpg(owned.pid, sig)
                    except ProcessLookupError:
                        break
                    except OSError:
                        pass
                else:
                    try:
                        if sig == signal.SIGTERM:
                            owned.terminate()
                        else:
                            owned.kill()
                    except OSError:
                        pass
                deadline = time.monotonic() + wait_s
                while time.monotonic() < deadline:
                    if owned.poll() is not None:
                        if not own_group:
                            break
                        try:
                            os.killpg(owned.pid, 0)
                        except ProcessLookupError:
                            break
                    time.sleep(0.1)
                else:
                    continue
                break
            try:
                owned.wait(timeout=2)
            except subprocess.TimeoutExpired:
                pass
        if thread is not None and thread.is_alive():
            thread.join(timeout=5)
            if thread.is_alive():
                raise RuntimeError('VM 控制线程尚未退出，保留租约')
        if owned is not None:
            if owned.poll() is None:
                raise RuntimeError('VM 进程尚未退出，保留租约')
            if own_group:
                try:
                    os.killpg(owned.pid, 0)
                    raise RuntimeError('VM 进程组仍有残留，保留租约')
                except ProcessLookupError:
                    pass
        with self.lock:
            for release in (self._release_instance_lease, self._release_host_sd_lease, self._release_storage_lease):
                release(owned)
            self.cleanup_error = ''
            self.owned_process = None
            self.state = 'exited'
            self.shutdown_done.set()
            self.event('用户确认后已强制关闭本窗口拥有的 VM')

    def _run(self):
        try:
            if 'A7C2_SINGLE_AP_SOCKETS' in os.environ or 'A7C2_SINGLE_AP_SOCKET_ROOT' in os.environ:
                from single_ap_sockets import admit
                admit()
        except Exception as error:
            with self.lock:
                try:self._release_instance_lease()
                except Exception as release_error:self.cleanup_error='实例租约释放失败：'+str(release_error)
                self.state='error';self.error=str(error);self.event('VM 错误：'+self.error)
                self.shutdown_done.set()
            return
        process = None
        monitor = None
        fast_shm_fd = None
        parent, child = socket.socketpair()
        # run-menu-probe.sh reserves fd9 for its build/runtime flock.
        inherited = socket.socket(fileno=fcntl.fcntl(child.fileno(), fcntl.F_DUPFD_CLOEXEC, 20))
        child.close()
        child = inherited
        log = None
        shutdown_error = None
        try:
            import tempfile
            logs = BASE / 'ui-runs'
            logs.mkdir(exist_ok=True)
            fd, name = tempfile.mkstemp(prefix='ui-', suffix='.log', dir=logs)
            log = os.fdopen(fd, 'wb')
            with self.lock:
                self.log_path = name
            env = launcher.profile_environment(os.environ,natural_boot=self.natural_boot)
            settings_restart=self.settings_restart
            if settings_restart:
                from settings_restart_profile import PROFILE as SETTINGS_RESTART_PROFILE, require_prepared_instance
                if env.get('A7C2_SETTINGS_RESTART_PROFILE')!=SETTINGS_RESTART_PROFILE:
                    raise ValueError('内部设置盘组合需要明确的设置重启配置')
                if not self.storage_instance:
                    raise ValueError('内部设置盘组合需要本任务独立实例路径')
                require_prepared_instance(self.storage_instance)
                if (self.usb_net or self.ram_enabled or env.get('A7C2_HOST_SD')
                        or env.get('A7C2_DIRECTORY_SD') or env.get('A7C2_ORIGINAL_COLD')):
                    raise ValueError('内部设置盘组合不支持USB网络、RAM恢复、宿主SD或原冷启动')
                env['A7C2_SETTINGS_RESTART_PROFILE']=SETTINGS_RESTART_PROFILE
            elif env.get('A7C2_FUNCTIONAL_CAMERA_MEDIA') and (self.usb_net or self.persistent_storage or self.ram_enabled):
                raise ValueError('功能相机RAM卡模式不支持USB网络、内部单盘或RAM恢复组合')
            env['A7C2_BOOT_PROFILE']=self.boot_profile
            for name in ('A7C2_COLD_STORAGE_INSTANCE','A7C2_COLD_STORAGE_ROOT','A7C2_ORIGINAL_COLD',
                         'A7C2_RAM_WINDOW','A7C2_RAM_RESTORE_STREAM','A7C2_RAM_QEMU',
                         'A7C2_SONY_USB_DEVICE','A7C2_USB_DEVICE_BUILD',
                         'A7C2_FAST_SHM','A7C2_FAST_SHM_FD'):
                env.pop(name,None)
            if self.ram_enabled:
                env.update(A7C2_RAM_WINDOW='1',A7C2_RAM_QEMU=self.ram_qemu)
                if self._ram_restore:env['A7C2_RAM_RESTORE_STREAM']=self._ram_restore
            elif self.usb_device_enabled and self.boot_profile=='original-init-cold' and self.usb_device_build:
                from sony_usb_device import PROFILE as SONY_USB_PROFILE
                env.update(A7C2_SONY_USB_DEVICE=SONY_USB_PROFILE,A7C2_USB_DEVICE_BUILD=self.usb_device_build)
            env['A7C2_AUTO_WAKE']='1' if self.auto_wake_enabled else '0'
            env['MENU_AUTO_WAKE']='1' if self.auto_wake_enabled else '0'
            env['A7C2_VIRTUAL_LENS_HUD']='1' if self.virtual_lens_hud_enabled else '0'
            if self.virtual_lens_hud_enabled:
                env['MENU_VIRTUAL_LENS_HUD']='1'
            elif self.boot_profile=='original-init-cold':
                env['MENU_VIRTUAL_LENS_HUD']='0'
            else:
                env.pop('MENU_VIRTUAL_LENS_HUD',None)
            env.pop('A7C2_STORAGE_RESTORE_FILE',None)
            env.pop('A7C2_STORAGE_RESTORE_SELECTION',None)
            if self.firmware_selection is not None:
                env['A7C2_OVERWRITE_DIR']=self.firmware_selection['overlay']
                if self.persistent_storage and self.firmware_selection.get('original'):
                    env['A7C2_STORAGE_RESTORE_FILE']=self.firmware_selection['restore_path']
                    env['A7C2_STORAGE_RESTORE_SELECTION']=self.firmware_selection['overlay']
            storage_fd=None
            for name in ('A7C2_STORAGE_PROFILE','A7C2_EMMC_INSTANCE','A7C2_EMMC_FD','A7C2_EMMC_DEV','A7C2_EMMC_INO'):
                env.pop(name,None)
            if self.persistent_storage:
                if self.mock or not self.natural_boot:raise ValueError('内部单盘只支持真实原生启动')
                from persistent_storage import ensure_instance,instance_lease,inherited_environment
                if settings_restart:
                    # The task's own prepared instance only; the product default is never created or reused.
                    instance=Path(self.storage_instance).absolute()
                else:
                    instance=Path(self.storage_instance) if self.storage_instance else ensure_instance()
                self.storage_instance=str(instance)
                if self.boot_profile=='original-init-cold':
                    # The cold launcher owns the sole lease through preparation, QMP exit and descendants.
                    env['A7C2_USE_PERSISTENT_STORAGE']='1'
                    env['A7C2_COLD_STORAGE_INSTANCE']=str(instance.absolute())
                else:
                    context=instance_lease(instance);leased=context.__enter__()
                    self.storage_context=context;self.storage_lease=leased
                    storage_fd=fcntl.fcntl(leased['fd'],fcntl.F_DUPFD_CLOEXEC,50)
                    leased['inherited_fd']=storage_fd
                    env.update(inherited_environment(dict(leased,fd=storage_fd)))
            from backup_profile import FUNCTIONAL_CAMERA_PROFILE
            self.functional_camera = not self.mock and env.get('A7C2_FUNCTIONAL_CAMERA') == FUNCTIONAL_CAMERA_PROFILE
            if self.usb_net and env.get('A7C2_NATURAL_IMAGING_PROFILE') == '1':
                raise ValueError('Natural imaging requires the isolated PCI DMA profile without USB networking')
            # These are controller-derived capabilities, never inherited input.
            for name in ('A7C2_SETTINGS_PERSIST','A7C2_SETTINGS_RESTORE','A7C2_SETTINGS_RESTORE_SHA'):
                env.pop(name,None)
            if self.instance_lease is not None and not self.mock and self.natural_boot and not settings_restart:
                from settings_instance import load_for_boot
                current=load_for_boot(self.instance_lease,SETTINGS_FIRMWARE_SHA)
                self.settings_generation=current['generation']
                env['A7C2_SETTINGS_PERSIST']='1'
                if current['state']=='backup':
                    env['A7C2_SETTINGS_RESTORE']=str(Path(self.instance.path)/('generation-'+current['generation'])/'backup.bin')
                    env['A7C2_SETTINGS_RESTORE_SHA']=current['sha256']
            host_sd=env.get('A7C2_HOST_SD')=='256gb'
            directory_sd=bool(env.get('A7C2_DIRECTORY_SD'))
            if host_sd and directory_sd:raise ValueError('两种SD后端不能同时使用')
            if self.boot_profile=='original-init-cold' and (host_sd or directory_sd or self.functional_camera):
                raise ValueError('此设备组合仍需兼容启动；原冷启动不会静默换用其它SD或成像后端')
            if directory_sd:
                if self.mock or not self.natural_boot:raise ValueError('目录SD仅真实自然启动可用')
                from directory_sd import directory_lease
                from directory_sd_profile import prepare_profile
                context=directory_lease(env['A7C2_DIRECTORY_SD'])
                lease=context.__enter__()
                self.host_sd_context=context;self.host_sd_lease=lease
                disk_fd=fcntl.fcntl(lease['fd'],fcntl.F_DUPFD_CLOEXEC,40)
                self.host_sd_lease['inherited_fd']=disk_fd
                env.update(prepare_profile(BASE,{**lease,'fd':disk_fd}))
                env['A7C2_DIRECTORY_SD_FD']=str(disk_fd)
            elif host_sd:
                if self.mock or not self.natural_boot:raise ValueError('宿主SD仅真实自然启动可用')
                from host_sd import card_lease
                from host_sd_profile import prepare_profile
                context=card_lease(BASE/'host-sd')
                lease=context.__enter__()
                self.host_sd_context=context;self.host_sd_lease=lease
                disk_fd=fcntl.fcntl(lease['fd'],fcntl.F_DUPFD_CLOEXEC,40)
                self.host_sd_lease['inherited_fd']=disk_fd
                env.update(prepare_profile(BASE,{**lease,'fd':disk_fd}))
                env['A7C2_HOST_SD_FD']=str(disk_fd)
            elif self.usb_net and not self.mock and env.get('MENU_USB_NET') != '1':
                from usb_network import prepare_profile
                env.pop('A7C2_USB_NET_SELFTEST', None)
                env.update(prepare_profile(BASE))
            if self.card_seed and not host_sd and not directory_sd:env['A7C2_SD_IMAGE']=str(self.card_seed)
            if env.get('A7C2_BACKUP_SYNC'):
                from backup_profile import prepare_profile as prepare_backup_profile
                env.update(prepare_backup_profile(BASE,env))
            if self.native_display is not None:
                native_display_environment(env, self.native_display)
            if (not self.mock and self.boot_profile == 'original-init-cold'
                    and not self.ram_enabled and os.environ.get('A7C2_FAST_SHM', '1') != '0'):
                import fast_shm
                fast_shm_fd = fast_shm.create_ram_memfd(24576)
                env['A7C2_FAST_SHM'] = '1'
                env['A7C2_FAST_SHM_FD'] = str(fast_shm_fd)
            env['MENU_CONTROL_FD'] = str(child.fileno())
            env['MENU_CONTROL_OWNER_PID']=str(os.getpid())
            process = subprocess.Popen(self.command, env=env, cwd=BASE.parent,
                                       stdout=log, stderr=subprocess.STDOUT,
                                       start_new_session=True,
                                       pass_fds=(child.fileno(),)
                                       + ((disk_fd,) if host_sd or directory_sd else ())
                                       + ((storage_fd,) if storage_fd is not None else ())
                                       + ((fast_shm_fd,) if fast_shm_fd is not None else ()))
            with self.lock:self.owned_process=process
            child.close()
            reply = receive_message(parent, timeout=300, cancelled=self.cancel.is_set)
            if reply.get('type') != 'ready':
                raise RuntimeError('VM 初始化确认无效')
            self.sd_card = reply.get('sd_card')
            self.input_lifecycle = not self.mock and reply.get('input_lifecycle') is True
            self.touch_input = self.input_lifecycle and reply.get('touch_input') is True
            if self.input_lifecycle:
                self.input_state = reply['input_state']
            if not self.mock:
                run = Path(reply.get('run', '')).resolve()
                if run.parent != (BASE / 'menu-runs').resolve():
                    raise RuntimeError('VM 返回的运行目录不合法')
                runtime_identity=json.loads((run/'runtime-manifest.json').read_text())
                self.custom_firmware=bool((runtime_identity.get('overwrite') or {}).get('entries'))
                self.ram_restored=runtime_identity.get('ram_restore_verified') is True
                if self.ram_restored:self.ram_snapshot=None
                monitor = FirmwareMonitor(run / 'console.log')

            def cancelled():
                if self.cancel.is_set():
                    return True
                if monitor:
                    try:monitor.check()
                    except FirmwareFault as error:
                        if not self.natural_boot:raise
                        with self.lock:
                            if self.firmware_fault!=str(error):self.event('固件异常；VM保留，仅允许保存/关闭：'+str(error))
                            self.firmware_fault=self.error=str(error);self.stale=True
                            if self.state!='stopping':self.state='faulted'
                return False

            if self.continuous_display:
                from continuous_lcd import ContinuousLCD
                def publish_lcd(frame_bytes, info):
                    with self.lock:
                        if (isinstance(frame_bytes, bytes) and len(frame_bytes) == 640 * 480 * 3
                                and not frame_bytes.startswith(b'\x89PNG')):
                            self.rgb, self.png, self.snapshot = frame_bytes, None, info
                        else:
                            self.png, self.rgb, self.snapshot = frame_bytes, None, info
                        if isinstance(info, dict) and 'video_recording' in info:
                            self._sync_video_state(info['video_recording'], self.run_dir)
                        self.stale = bool(self.firmware_fault)
                    if self.lcd_changed is not None:
                        self.lcd_changed()
                self.lcd_stream = ContinuousLCD(run, process, publish_lcd, encode_png=False, fast_shm_fd=fast_shm_fd).start()
            cancelled()
            with self.lock:
                if self.cancel.is_set():
                    return
                if self.state != 'stopping':
                    self.state = 'faulted' if self.firmware_fault else 'running'
                self.run_dir = reply.get('run', '')
                self.event('串口初始化已完成；' + ('等待本次已校验快照' if self.native_display is None else '原生画面由 ramfb 更新'))
                if self.native_display is None and not self.continuous_display:
                    self.commands.put_nowait({'action': 'snapshot'})
            while not cancelled():
                if process.poll() is not None:
                    if process.returncode == 0:
                        with self.lock:
                            self.state, self.stale = 'exited', True
                            self.event('QEMU 窗口已关闭，VM 已退出')
                        break
                    raise RuntimeError('VM 进程意外退出，返回码 ' + str(process.returncode))
                try:
                    command = self.commands.get(timeout=.2)
                except queue.Empty:
                    continue
                with self.lock:
                    if not self._admit_queued(command):
                        continue
                    self.busy = command['action']
                shutdown=bool(command.pop('_shutdown',False))
                capture_ram=bool(command.pop('_ram_capture',False))
                if capture_ram and not (shutdown and self.ram_enabled):raise ValueError('RAM capture requires this owned RAM shutdown')
                saving=command['action']=='export_sd'
                close_error = None
                if shutdown and self.functional_camera:
                    from functional_camera_runner import require_capture_closed
                    try:require_capture_closed(self.run_dir)
                    except (OSError,ValueError) as error:close_error = str(error)
                if close_error is not None:
                    reply = {'type':'sd_export','ok':False,'error':close_error}
                else:
                    wire_command=dict(command,shutdown_storage=True) if shutdown and self.persistent_storage else command
                    if capture_ram:wire_command=dict(wire_command,capture_ram=True)
                    send_message(parent, wire_command)
                    reply=receive_message(parent,timeout=None if saving else 120,cancelled=None if saving else cancelled)
                    if shutdown and self.persistent_storage and reply.get('ok'):
                        frozen=reply.get('internal_storage') or {}
                        if frozen.get('frozen_verified') is not True or frozen.get('frozen_partitions')!=19 or frozen.get('original_freeze_bdev_used') is not True:
                            reply={**reply,'ok':False,'error':'内部存储尚未完成同步冻结；VM保留'}
                with self.lock:
                    if reply.get('type') == 'error':
                        self.error = str(reply.get('error', 'VM 操作失败'))
                        self.stale = True
                        self.event(self.error)
                    elif command['action'] == 'snapshot' and reply.get('type') == 'snapshot':
                        if reply.get('sd_card') is not None:self.sd_card=reply['sd_card']
                        from PIL import Image
                        png = base64.b64decode(reply['png'], validate=True)
                        with Image.open(io.BytesIO(png)) as image:
                            if image.format != 'PNG' or image.size != (640, 480):
                                raise ValueError('快照 PNG 格式错误')
                            image.verify()
                        info = reply['info']
                        self.png = png
                        self.rgb = None
                        self.snapshot = {'sequence': info['sequence'], 'pixel_source_seq': info['pixel_source_seq'],
                                         'sha256': info['sha256'], 'captured_at': reply['captured_at'],
                                         'number': (self.snapshot or {}).get('number', 0) + 1}
                        if 'source' in info:self.snapshot['source']=info['source']
                        self.stale, self.error = False, ''
                        self.event(f'快照 #{self.snapshot["number"]} 已校验；事务 {info["sequence"]}')
                    elif command['action'] == 'camera_input' and reply.get('type') == 'camera_input' and reply.get('request') == command:
                        self.input_state = reply['input_state']
                        if 'video_recording' in reply:
                            self._sync_video_state(reply['video_recording'], self.run_dir)
                        if reply.get('ok') is True:
                            if self.error.startswith('机身输入未完成：') and not self.input_state.get('error'):
                                self.error = ''
                            self.event(str(command['op']) + '：输入已提交；消费结果以固件为准', kind='input')
                        else:
                            self.error = '机身输入未完成：' + str(self.input_state.get('error', 'unknown'))
                            self.stale = True
                            self.event(self.error, kind='input')
                    elif command['action']=='firmware_readback' and reply.get('type')=='firmware_readback':
                        if any(reply.get(key)!=command[key] for key in ('path','bytes','sha256')):
                            raise ValueError('固件读回回复与当前请求不同')
                        self.firmware_verification=reply
                        if reply.get('ok') is True and reply.get('guest_readback_verified') is True and reply.get('root_four_zero_fields') is True:
                            self.event('原 guest 文件完整摘要、长度和权限读回通过',kind='firmware')
                        else:
                            self.error=str(reply.get('error','固件读回未通过'))
                            self.event(self.error,kind='firmware')
                    elif command['action'] == 'shutter_cycle' and reply == {'type': 'shutter_cycle'}:
                        self.event('自然快门序列已提交；消费者与拍照结果待独立证据', kind='input')
                    elif (command['action'] == 'key' and reply.get('type') == 'key'
                          and reply.get('key') == command['key']
                          and set(reply) <= {'type', 'key', 'video_recording'}):
                        if 'video_recording' in reply:
                            self._sync_video_state(reply['video_recording'], self.run_dir)
                        self.event(command['key'] + '：输入已提交', kind='input')
                    elif command['action'] == 'video_status' and reply.get('type') == 'video_status':
                        self._sync_video_state(reply, self.run_dir)
                    elif command['action']=='position' and reply=={'type':'position','key':command['key'],'position':command['position']}:
                        self.event(command['key']+' '+command['position']+'：位置输入已提交',kind='input')
                    elif command['action']=='sd_card' and reply.get('type')=='sd_card':
                        self.sd_card=reply
                        self.sd_pending=max(0,self.sd_pending-1)
                        self.event('虚拟SD状态：'+str(reply.get('state'))+
                                   ('' if reply.get('ok') else ' / '+str(reply.get('error','未完成'))),kind='storage')
                    elif command['action']=='cmos_source' and reply.get('type')=='cmos_source':
                        self.cmos_source={key:value for key,value in reply.items() if key!='type'}
                        self.event('CMOS 画面源：'+(str(reply.get('name')) if reply.get('ok') else '切换失败 '+str(reply.get('error'))),kind='input')
                    elif command['action']=='wifi' and reply.get('type')=='wifi':
                        self.wifi = {key: value for key, value in reply.items() if key != 'type'}
                        if reply.get('ok'):
                            self.event('Wi-Fi 已开启；宿主 ping 通' if reply.get('enabled')
                                       else 'Wi-Fi 已关闭；宿主 ping 不通', kind='network')
                        else:
                            self.error = str(reply.get('error', 'unknown'))
                            self.event('Wi-Fi 切换未完成：' + self.error, kind='network')
                    elif command['action']=='export_sd' and reply.get('type')=='sd_export':
                        if 'input_state' in reply:self.input_state=reply['input_state']
                        if reply.get('ok') and self.instance_lease is not None and not self.mock:
                            try:
                                from settings_instance import publish_snapshot
                                self.settings_saved=publish_snapshot(self.instance_lease,self.run_dir,
                                    reply.get('settings') or {},SETTINGS_FIRMWARE_SHA,self.settings_generation)
                                self.settings_generation=self.settings_saved['generation']
                            except (OSError,ValueError,RuntimeError) as error:
                                reply={**reply,'ok':False,'error':'配置发布失败；VM保留：'+str(error)}
                        self.sd_export=reply
                        if capture_ram and reply.get('ok'):
                            captured=reply.get('ram_capture') or {}
                            if captured.get('completed') is not True or captured.get('stream')!=str(Path(self.run_dir)/'ram.qevm'):
                                raise RuntimeError('RAM capture reply does not match this run')
                            self.ram_snapshot=captured
                        if reply.get('ok') and self.host_sd_context is None:self.card_seed=Path(self.run_dir)/'SD/card.img'
                        self.event('虚拟SD已保存' if reply.get('ok') else '虚拟SD导出失败：'+str(reply.get('error','unknown')),
                                   kind='storage')
                    else:
                        raise RuntimeError('VM 返回不匹配，未将操作视为成功')
                    if shutdown:
                        if reply.get('type')=='sd_export' and reply.get('ok'):
                            self.cancel.set()
                        else:
                            self.state='faulted' if self.firmware_fault else 'running'
                            self.error='SD保存失败；VM未关闭：'+str(reply.get('error','unknown'))
                            self.event(self.error,kind='storage')
                            self.shutdown_done.set()
                    self.busy = ''
            if not self.mock and self.cancel.is_set():
                if process.poll() is None:
                    send_message(parent, {'action': 'shutdown'})
                    reply = receive_message(parent, timeout=5, cancelled=None)
                    if (set(reply) != {'type', 'accepted'} or reply.get('type') != 'shutdown'
                            or reply.get('accepted') is not True):
                        raise RuntimeError('VM 正常关闭请求未获接受：' + str(reply))
                    with self.lock:self.event('VM 正常关闭请求已接受；等待后端保存边界、QMP 与进程退出')
        except Exception as error:
            if not self.mock and self.cancel.is_set():
                shutdown_error = str(error)
            if monitor and not self.cancel.is_set():
                try:
                    monitor.check()
                except (OSError, RuntimeError) as fault:
                    error = fault
            with self.lock:
                if not self.cancel.is_set():
                    self.error = str(error)
                    self.state = 'error'
                    self.event('VM 错误：' + self.error)
        finally:
            cleanup_error = shutdown_error
            if self.lcd_stream is not None:
                try:
                    self.lcd_stream.stop()
                except RuntimeError as error:
                    cleanup_error = str(error)
            parent.close()
            child.close()
            if process is not None:
                try:
                    if cleanup_error:
                        raise RuntimeError(cleanup_error)
                    if self.host_sd_context is not None and process.poll() is None and not self.cancel.is_set():
                        raise RuntimeError('宿主磁盘未完成保存；错误退出时保留VM与租约，不发送TERM')
                    wait_functional_camera_owner(process)
                    if not self.mock and self.cancel.is_set() and process.returncode != 0:
                        raise RuntimeError('VM 正常关闭后端返回码 ' + str(process.returncode))
                    with self.lock:self._release_instance_lease(process)
                    with self.lock:self._release_host_sd_lease(process)
                    with self.lock:self._release_storage_lease(process)
                except (OSError, subprocess.TimeoutExpired) as error:
                    cleanup_error = str(error)
                except RuntimeError as error:
                    cleanup_error = str(error)
            else:
                with self.lock:self._release_instance_lease()
                with self.lock:self._release_host_sd_lease()
                with self.lock:self._release_storage_lease()
            if log is not None:
                log.close()
            if fast_shm_fd is not None:
                try:
                    os.close(fast_shm_fd)
                except OSError:
                    pass
                fast_shm_fd = None
            with self.lock:
                self.busy, self.stale = '', True
                self._ram_restore=None
                while not self.commands.empty():
                    self.commands.get_nowait()
                if cleanup_error:
                    self.cleanup_error=cleanup_error
                    self.state, self.error = 'error', 'VM 清理失败：' + cleanup_error
                    self.event(self.error)
                elif self.cancel.is_set():
                    self.owned_process=None
                    self.state = 'exited'
                    self.event('本控制台的 VM 已退出')
                else:self.owned_process=None
                self.shutdown_done.set()


class Server(ThreadingHTTPServer):
    daemon_threads = True

    def __init__(self, vm, port=0):
        self.vm, self.token = vm, secrets.token_urlsafe(32)
        super().__init__(('127.0.0.1', port), Handler)
        self.host = '127.0.0.1:' + str(self.server_port)
        self.origin = 'http://' + self.host


class Handler(BaseHTTPRequestHandler):
    def log_message(self, *args):
        pass

    def setup(self):
        super().setup()
        self.connection.settimeout(5)

    def respond(self, status, body, kind='application/json; charset=utf-8', download=False, number=None):
        if not isinstance(body, bytes):
            body = json.dumps(body, ensure_ascii=False).encode()
        self.send_response(status)
        self.send_header('Content-Type', kind)
        self.send_header('Content-Length', str(len(body)))
        self.send_header('Cache-Control', 'no-store')
        self.send_header('X-Content-Type-Options', 'nosniff')
        self.send_header('Referrer-Policy', 'no-referrer')
        self.send_header('Cross-Origin-Resource-Policy', 'same-origin')
        self.send_header('Content-Security-Policy', "default-src 'none'; img-src 'self' blob:; style-src 'self'; script-src 'self'; connect-src 'self'; base-uri 'none'; frame-ancestors 'none'; form-action 'none'")
        if download:
            self.send_header('Content-Disposition', 'attachment; filename="a7c2-snapshot.png"')
        if number is not None:
            self.send_header('X-Snapshot-Number', str(number))
        self.end_headers()
        try:
            self.wfile.write(body)
        except (BrokenPipeError, ConnectionResetError):
            pass

    def authorized(self, api=False, mutation=False):
        if self.headers.get_all('Host') != [self.server.host]:
            return False
        origins = self.headers.get_all('Origin')
        if origins is not None and origins != [self.server.origin]:
            return False
        if mutation and origins != [self.server.origin]:
            return False
        if self.headers.get('Sec-Fetch-Site') == 'cross-site':
            return False
        return not api or secrets.compare_digest(self.headers.get('X-Session-Token', '').encode(), self.server.token.encode())

    def do_GET(self):
        api = self.path.startswith('/api/')
        if not self.authorized(api=api):
            return self.respond(403, {'error': '拒绝无效 Host、Origin 或会话令牌'})
        if self.path == '/api/state':
            return self.respond(200, self.server.vm.status())
        if self.path in ('/api/snapshot', '/api/save'):
            with self.server.vm.lock:
                png = self.server.vm.png
                rgb = self.server.vm.rgb
                number = (self.server.vm.snapshot or {}).get('number')
            if png is None and rgb is not None and len(rgb) == 640 * 480 * 3:
                from PIL import Image
                buf = io.BytesIO()
                Image.frombytes('RGB', (640, 480), rgb).save(buf, format='PNG', compress_level=1)
                png = buf.getvalue()
            if png is None:
                return self.respond(409, {'error': '尚无本次控制台已校验快照'})
            return self.respond(200, png, 'image/png', self.path == '/api/save', number)
        files = {'/': (UI / 'index.html', 'text/html; charset=utf-8'),
                 '/app.js': (UI / 'app.js', 'text/javascript; charset=utf-8'),
                 '/style.css': (UI / 'style.css', 'text/css; charset=utf-8')}
        if self.path not in files:
            return self.respond(404, {'error': '接口不存在'})
        path, kind = files[self.path]
        try:
            return self.respond(200, path.read_bytes(), kind)
        except OSError:
            return self.respond(404, {'error': '资源不可用'})

    def do_POST(self):
        if not self.authorized(api=True, mutation=True):
            return self.respond(403, {'error': '拒绝无效 Host、Origin 或会话令牌'})
        if self.path not in ('/api/start', '/api/stop', '/api/snapshot', '/api/key'):
            return self.respond(404, {'error': '接口不存在'})
        lengths = self.headers.get_all('Content-Length') or []
        if self.headers.get('Transfer-Encoding') or len(lengths) != 1 or not lengths[0].isdigit() or int(lengths[0]) > 256:
            return self.respond(413, {'error': '请求长度无效或超过 256 字节'})
        if self.headers.get('Content-Type') != 'application/json':
            return self.respond(415, {'error': '仅接受 application/json'})
        try:
            payload = json.loads(self.rfile.read(int(lengths[0])))
            if self.path == '/api/key':
                if not isinstance(payload, dict) or set(payload) != {'key'} or not isinstance(payload['key'], str) or payload['key'] not in KEYS:
                    raise ValueError('未知或尚无键码的按键，或参数无效')
                self.server.vm.enqueue({'action': 'key', 'key': payload['key']})
            else:
                if payload != {}:
                    raise ValueError('该接口不接受参数')
                if self.path == '/api/start':
                    self.server.vm.start()
                elif self.path == '/api/stop':
                    self.server.vm.stop()
                else:
                    self.server.vm.enqueue({'action': 'snapshot'})
        except (ValueError, UnicodeError) as error:
            return self.respond(400, {'error': str(error)})
        return self.respond(202, {'accepted': True})


def main():
    parser = argparse.ArgumentParser(description='本机 QEMU 常驻控制台；关闭此进程即停止其 VM')
    parser.add_argument('--no-open', action='store_true')
    parser.add_argument('--port', type=int, default=0)
    parser.add_argument('--natural-boot',action='store_true',help='自然首设+R M2文件服务；不强制菜单')
    args = parser.parse_args()
    if 'A7C2_SINGLE_AP_SOCKETS' in os.environ or 'A7C2_SINGLE_AP_SOCKET_ROOT' in os.environ:
        from single_ap_sockets import admit
        admit()
    vm = VM(natural_boot=args.natural_boot)
    server = Server(vm, args.port)
    url = server.origin + '/#' + server.token
    print('控制台地址（含本次会话令牌，请勿分享）：' + url, flush=True)
    print('按 Ctrl+C 退出服务并清理本控制台的 VM。', flush=True)
    def stop(signum, frame):
        raise KeyboardInterrupt
    signal.signal(signal.SIGTERM, stop)
    try:
        if not args.no_open:
            webbrowser.open(url)
        server.serve_forever(poll_interval=.2)
    except KeyboardInterrupt:
        pass
    finally:
        server.server_close()
        vm.close()


if __name__ == '__main__':
    main()
