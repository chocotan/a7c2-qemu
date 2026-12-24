#!/usr/bin/env python3
"""Drive real original-cold App32/fast-shm input; retain a guest stack at a stalled frame."""
import argparse
import base64
from contextlib import nullcontext
import hashlib
import io
import json
import os
from pathlib import Path
import re
import runpy
import sys
import time


ISSUE4_RESET_CATEGORY_PIXEL_SHA256 = '75b8b0325031ff7b2c054d38ca83c5ed5af978b1cf183134a66e79cca172f2a6'
ISSUE4_SAVELOAD_TARGET_PIXEL_SHA256 = '926e82386dad4abd08fd8f43ba1f4992ac11186f132cbd8a0889588f34f420b8'


def parse_kernel_symbols(raw):
    symbols = {name: int(address, 16) for address, name in re.findall(
        r'^([0-9a-f]{16})(?: [A-Za-z])? (__entry_task|__per_cpu_offset)\r?$', raw, re.M)}
    if set(symbols) != {'__entry_task', '__per_cpu_offset'} or not all(symbols.values()):
        raise ValueError('Missing actual per-CPU symbols: ' + raw)
    return symbols


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--product', type=Path, required=True, help='prepared product with official imported assets')
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--creative-look', action='store_true')
    parser.add_argument('--count', type=int, default=1000)
    parser.add_argument('--honest-routing', default='')
    parser.add_argument('--factory', type=Path)
    parser.add_argument('--candidate', action='store_true', help='stage this main worktree CP transport and cold insmod adapter')
    parser.add_argument('--issue4', action='store_true',
                        help='run the experimental diagnostic Save/Load regression; not a final fix')
    parser.add_argument('--issue4-mode-p', action='store_true', help='select P before entering Save/Load Settings')
    parser.add_argument('--issue4-stress', type=int, default=6, help='optional extra DOWN count before issue4 navigation')
    args = parser.parse_args()
    if not 1 <= args.count <= 2000:
        parser.error('--count must be 1..2000')
    if args.issue4_mode_p and not args.issue4:
        parser.error('--issue4-mode-p requires --issue4')
    if not 0 <= args.issue4_stress <= 2000:
        parser.error('--issue4-stress must be 0..2000')
    product, output = args.product.resolve(), args.output.absolute()
    analysis = product / 'runtime/analysis'
    if (not product.is_dir() or not args.output.is_absolute() or output != output.resolve()
            or not output.is_relative_to(product / 'runtime/diagnostics')):
        raise ValueError('Existing product and canonical output under its runtime/diagnostics required')
    output.mkdir(mode=0o700)
    temporary = output / 'tmp'
    temporary.mkdir(mode=0o700)
    os.environ.update(TMPDIR=str(temporary), PYTHONDONTWRITEBYTECODE='1',
                      A7C2_VERIFY_SHA='0', A7C2_COLD_FLAG='force',
                      A7C2_BOOT_PROFILE='original-init-cold', A7C2_USE_PERSISTENT_STORAGE='1',
                      MENU_LIVE_APP_INPUT='1')
    if args.honest_routing:
        os.environ['MENU_HONEST_ROUTING'] = args.honest_routing
    reserve, peak = 64 * 1024**3, 12 * 1024**3
    free_before = os.statvfs(output).f_bavail * os.statvfs(output).f_frsize
    if free_before < reserve + peak:
        raise OSError('Issue probe requires 64 GiB reserve plus 12 GiB peak')
    (output / 'storage.json').write_text(json.dumps(dict(owner='issue-2-probe', free_before=free_before,
        peak_budget_bytes=peak, reserve_bytes=reserve, next_consumer='issue-2 root cause and regression',
        reclaim_condition='owned VM exited, references audited, evidence retained'), indent=2) + '\n')
    sys.path.insert(0, str(analysis))
    from PIL import Image
    import fast_shm
    import menu_live
    import persistent_storage
    from menu_live import FirmwareMonitor, serial_command, camera_input_module
    checker = runpy.run_path(str(analysis / 'check-natural-gtk-input.py'))
    runner = runpy.run_path(str(product / 'tools/run-original-cold.py'))
    if args.candidate:
        import original_cold_boot as cold
        main_root = Path(__file__).resolve().parents[2]
        if not hasattr(cold, 'stage_cp_transport'):
            # Local comparison reuses prepared assets without editing the other worktree.
            if not hasattr(cold, 'stage_selected_observer'):
                raise ValueError('Prepare the updated main product before selecting its candidate')
            candidate = runpy.run_path(str(main_root / 'runtime/analysis/original_cold_boot.py'))
            original_stage = cold.stage_selected_observer
            def selected_helpers(payload, bindings):
                return {**original_stage(payload, bindings), **candidate['stage_cp_transport'](payload)}
            cold.stage_selected_observer = selected_helpers
            cold.SOURCE = main_root / 'runtime/analysis/cold'
    if args.factory is None:
        instance = persistent_storage.ensure_instance(output / 'storage')
    else:
        import persistent_disk
        (output / 'storage').mkdir(mode=0o700)
        instance = output / 'storage/default'
        partinf = analysis.parent / 'bodydata-cache' / persistent_storage.PACKAGE_SHA / 'firmware-root/0300_partconf/partinf.conf'
        persistent_disk.create(args.factory.resolve(), partinf, instance)
    runtime = (analysis / 'menu-runs' / ('issue4-' + output.name)
        if os.environ.get('MENU_PINMEM_HDMI_VIDEO_CONNECT') else output / 'run')
    runtime.parent.mkdir(mode=0o700, exist_ok=True)
    runtime.mkdir(mode=0o700)
    result = dict(resolved=False, host_ui_exercised=False, input_route='actual window App32 fast-shm path')
    if os.environ.get('MENU_PINMEM_HDMI_VIDEO_CONNECT'):
        os.environ.update(QEMU_HDMI_UPM_GDB='1', QEMU_UI_LIVE='1',
            MENU_NATIVE_WINDOW='1', QEMU_NATIVE_DISPLAY='none')
    functional = None
    if os.environ.get('MENU_FUNCTIONAL_CAMERA'):
        if (not args.issue4 or os.environ.get('MENU_BACKUP_SYNC') != 'virtual-primary-v1' or
                not os.environ.get('MENU_DTB') or not os.environ.get('QEMU_SONY_BACKUP_FILE') or
                os.environ.get('A7C2_FUNCTIONAL_CAMERA') != os.environ['MENU_FUNCTIONAL_CAMERA']):
            raise ValueError('Experimental issue4 requires the explicit paired camera and prepared Backup/6GiB profile')
        # The launcher relocates DDR only when it writes final <run>/virt.dtb.
        # Declare the target here; FunctionalCameraRunner validates that final DTB before admission.
        layout = 'high-ddr-6g-v1'
        os.environ['MENU_FUNCTIONAL_CAMERA_LAYOUT'] = layout
        from functional_camera_runner import prepare as prepare_functional_camera
        qemu = Path(os.environ.get('QEMU_SYSTEM_DIR',
            str(analysis.parent / 'sources/qemu-11.1.2/build-sony-ui'))) / os.environ.get(
                'QEMU_SYSTEM_BINARY', 'qemu-system-aarch64')
        functional = prepare_functional_camera(os.environ['MENU_FUNCTIONAL_CAMERA'], analysis, runtime, qemu)
        result['functional_camera_layout'] = layout
    with (analysis / 'menu-root/usr/lib/appFw.so').open('rb') as stream:
        result['firmware_app_sha256'] = hashlib.file_digest(stream, 'sha256').hexdigest()
    counter = 0

    def save():
        (output / 'probe-result.json').write_text(json.dumps(result, indent=2) + '\n')

    def drive(proc, run, descriptor, *, display_capture, sd_export, storage_shutdown, fast_shm_view, **unused):
        nonlocal counter
        if functional is not None:
            raw_symbols = serial_command(proc, run / 'console.log',
                "/bin/busybox grep -E ' (__entry_task|__per_cpu_offset)$' /proc/kallsyms").decode()
            functional.kernel_symbols = dict(kernel_symbols=parse_kernel_symbols(raw_symbols),
                kernel_symbols_source='\n'.join(line for line in raw_symbols.splitlines()
                    if '__entry_task' in line or '__per_cpu_offset' in line))
        monitor = FirmwareMonitor(run / 'console.log')
        sender = fast_shm.FastShmAppInput(fast_shm_view, None, proc, monitor)
        session = camera_input_module().InputSession(sender, app_input=True)
        result.update(run=str(run), owner_pid=proc.pid, instance=str(instance))
        save()
        def serial(command):
            return serial_command(proc, run / 'console.log', command, timeout=30)

        def console():
            return (run / 'console.log').read_text(errors='replace')

        def wait(predicate, seconds=20):
            deadline = time.monotonic() + seconds
            while time.monotonic() < deadline:
                monitor.check()
                if proc.poll() is not None:
                    raise RuntimeError('Owned guest exited')
                if predicate(None):
                    return
                time.sleep(.04)
            raise TimeoutError('Actual LCD/input did not settle')

        def refresh(label):
            nonlocal counter
            with (functional.qmp_command('screendump') if functional is not None else nullcontext()):
                message = display_capture()
            image = Image.open(io.BytesIO(base64.b64decode(message['png']))).convert('RGB')
            if functional is not None:
                functional.check()
            counter += 1
            image.save(output / 'current.png')
            # Preserve every changed frame, without writing hundreds of identical polling images.
            digest = hashlib.sha256(image.tobytes()).hexdigest()
            path = output / (digest + '.png')
            if not path.exists():
                image.save(path)
            return dict(pixel_sha256=digest, firstboot_ui=checker['firstboot_frame'](image, console()))

        def action(name, mouse=True, position=None):
            request = dict(action='camera_input', op='position', key=name, position=position) if position else dict(
                action='camera_input', op='tap', key=name, source='activation')
            reply = session.handle(request)
            with (output / 'inputs.jsonl').open('a') as stream:
                stream.write(json.dumps(dict(time=time.monotonic(), **reply)) + '\n')
            if reply.get('ok') is not True:
                raise RuntimeError(str(reply))

        def middle_column_selected():
            with Image.open(output / 'current.png') as image:
                pixels = image.convert('RGB').crop((135, 45, 625, 355)).getdata()
                selected = sum(1 for r, g, b in pixels if r > 150 and 45 < g < 115 and b < 30)
            return selected > 5000

        def issue4_saveload_breadcrumb():
            with Image.open(output / 'current.png') as image:
                raw = image.convert('RGB').crop((0, 0, 400, 42)).tobytes()
            return hashlib.sha256(raw).hexdigest() == 'd03af8a563936533bd548a3b8ea78c65168b71e7ca70c105625f2abff0a90bf0'

        def stacks(label):
            # Existing snapshot helper briefly stops each owned guest thread and always detaches it.
            command = ('for p in /proc/[0-9]*; do\n'
                'if /bin/busybox grep -q /usr/lib/appFw.so "$p/maps" 2>/dev/null; then\n'
                'echo ISSUE2_APP=$p; cat "$p/maps";\n'
                'for t in "$p"/task/[0-9]*; do\n'
                'echo ISSUE2_THREAD=${t##*/}; cat "$t/comm" "$t/wchan" "$t/syscall";\n'
                '/simulation/menu-regs "${t##*/}"; done; fi; done; true')
            (output / (label + '-stacks.raw')).write_bytes(serial(command))

        def pools(label):
            command = 'dd if=/proc/osal/uipc bs=32768 count=2 2>/dev/null'
            (output / (label + '-pools.raw')).write_bytes(serial(command))

        def stress(iterations):
            nonlocal frame
            rows = []
            for index in range(iterations):
                initial = frame
                offset = len(console())
                started = time.monotonic()
                action('DOWN')
                frame = checker['wait_lcd_settled'](initial, refresh, wait, f'down-{index}',
                    lambda image: 'App queue received DOWN' in console()[offset:])
                rows.append(dict(index=index, pixel_sha256=frame['pixel_sha256']))
                result['stress'] = rows
                save()
                if index % 20 == 0:
                    print('ISSUE2_DOWN', index + 1, flush=True)
                time.sleep(max(0, 1 / 3 - (time.monotonic() - started)))
            pools('after-stress')

        try:
            if not fast_shm_view.guest_input_ready():
                raise RuntimeError('Required actual fast-shm input worker is not ready')
            if functional is not None:
                functional.start(proc)
            print('ISSUE2_RUN', run, flush=True)
            if args.candidate:
                if 'VIRTUAL_CP_TRANSPORT_REGISTER rc=0' not in console():
                    raise RuntimeError('Main candidate transport was not actually registered')
                result['transport_guest_identity'] = serial('grep sony_virtual_cp_transport /proc/modules; /usr/bin/openssl dgst -sha256 /simulation/sony_virtual_cp_transport.ko').decode(errors='replace')
            frame = refresh('initial')
            if frame['firstboot_ui'].get('screen_id') == 0x12d:
                checker['select_simplified_chinese'](frame, console, refresh, lambda: action('DOWN'), wait)
                frame = refresh('chinese')
            for index in range(24):
                # Current 0/565 is the reviewed shooting HUD in baseline/current.png; do not press ENTER into it.
                ui = frame['firstboot_ui']
                if ui.get('screen_id') == 0 and ui.get('screen_count') == 565:
                    result['shooting_hud_needs_manual_pixel_review'] = frame['pixel_sha256']
                    break
                step = checker['firstboot_step'](frame, console, refresh, action, wait,
                                                 lambda: output / 'current.png', f'setup-{index}')
                if step.get('ready'):
                    break
                frame = refresh(f'after-{index}')
            else:
                raise RuntimeError('First setup budget exhausted')
            result['firstboot_sequence_completed'] = True
            save()
            print('ISSUE2_READY', flush=True)
            if args.issue4:
                if args.issue4_mode_p:
                    action('MODE', position='P')
                    time.sleep(1)
                    frame = refresh('issue4-mode-p')
                    result['issue4_mode_p_requested'] = True
                for key in ['MENU', 'RIGHT', 'LEFT', 'LEFT', 'LEFT']:
                    action(key)
                    time.sleep(.2)
                    frame = refresh('issue4-' + key)
                if args.issue4_stress:
                    stress(args.issue4_stress)
                focus_attempts = 0
                unchanged = 0
                while middle_column_selected() and focus_attempts < 4:
                    previous = frame['pixel_sha256']
                    action('LEFT')
                    time.sleep(.2)
                    frame = refresh('issue4-left-rail')
                    focus_attempts += 1
                    unchanged = unchanged + 1 if frame['pixel_sha256'] == previous else 0
                    if unchanged >= 2:
                        raise RuntimeError('Menu focus did not leave the middle column after two unchanged LEFT frames')
                if middle_column_selected():
                    raise RuntimeError('Menu focus remained in the middle column; refusing RIGHT')
                result['issue4_focus_left_attempts'] = focus_attempts
                result['issue4_focus_calibrated'] = True
                save()
                action('RIGHT')
                time.sleep(.2)
                frame = refresh('issue4-RIGHT')
                for _ in range(64):
                    if frame['pixel_sha256'] == ISSUE4_RESET_CATEGORY_PIXEL_SHA256:
                        break
                    initial = frame
                    offset = len(console())
                    action('DOWN')
                    frame = checker['wait_lcd_settled'](initial, refresh, wait, 'issue4-reset-category',
                        lambda image: 'App queue received DOWN' in console()[offset:])
                else:
                    raise RuntimeError('Reset/Save category was not reached; refusing blind OK')
                result['issue4_reset_category_observed'] = True
                time.sleep(1)
                frame = refresh('issue4-reset-category-stable')
                if frame['pixel_sha256'] != ISSUE4_RESET_CATEGORY_PIXEL_SHA256:
                    raise RuntimeError('Reset/Save category moved while queued input drained; refusing blind OK')
                action('ENTER')
                def issue4_reset_opened(_):
                    nonlocal frame
                    frame = refresh('issue4-reset-category-open')
                    return issue4_saveload_breadcrumb()
                wait(issue4_reset_opened, 5)
                time.sleep(.5)
                action('DOWN')
                def issue4_saveload_highlighted(_):
                    nonlocal frame
                    frame = refresh('issue4-save-load-highlight')
                    return frame['pixel_sha256'] == ISSUE4_SAVELOAD_TARGET_PIXEL_SHA256
                wait(issue4_saveload_highlighted, 5)
                result['issue4_pre_ok_target_pixels_verified'] = True
                save()
                if not result['issue4_pre_ok_target_pixels_verified']:
                    raise RuntimeError('Save/Load highlight did not match the reviewed 45/57 frame; refusing blind OK')
                final_offset = len(console())
                action('ENTER')
                time.sleep(.2)
                frame = refresh('issue4-ENTER')
                release = 'App queue received CONFIRM key=0x1ac status=0'
                if release not in console()[final_offset:]:
                    try:
                        wait(lambda _: release in console()[final_offset:], 3)
                    except TimeoutError:
                        pass
                released = release in console()[final_offset:]
                result['issue4_saveload_screen_observed'] = 'open screen: scr7001_1003 -> scr7184_0001' in console()
                result['issue4_exclusion_reason_observed'] = 'open screen: scr7001_1003 -> exclusionreason_2line' in console()
                result['issue4_target_verified'] = (released and result['issue4_saveload_screen_observed']
                    and result['issue4_pre_ok_target_pixels_verified'] and not result['issue4_exclusion_reason_observed'])
                result['issue4_ok_release_observed'] = released
                result['issue4_pixel_sha256'] = frame['pixel_sha256']
                save()
                if released and not result['issue4_target_verified']:
                    result['error'] = 'Issue4 OK release occurred without the Save/Load target transition'
                    save()
                if released and result['issue4_target_verified']:
                    time.sleep(1)
                    frame = refresh('issue4-released')
                    result['issue4_released_pixel_sha256'] = frame['pixel_sha256']
                    post_offset = len(console())
                    action('DOWN')
                    post_release = 'App queue received DOWN key=0x30 status=0'
                    try:
                        wait(lambda _: post_release in console()[post_offset:], 3)
                    except TimeoutError:
                        pass
                    frame = refresh('issue4-post-release-down')
                    result['issue4_post_release_input_observed'] = post_release in console()[post_offset:]
                    result['issue4_post_release_pixel_sha256'] = frame['pixel_sha256']
                    for _ in range(4):
                        action('MENU')
                        time.sleep(.3)
                        frame = refresh('issue4-menu-return')
                        if frame['firstboot_ui'].get('screen_id') == 0:
                            break
                    else:
                        raise RuntimeError('Issue4 did not return to shooting HUD after release')
                    def issue4_asleep(_):
                        nonlocal frame
                        frame = refresh('issue4-idle')
                        return frame['firstboot_ui'].get('screen_id') == 0x309
                    wait(issue4_asleep, 80)
                    result['issue4_power_save_observed'] = True
                    def issue4_sleep_off_complete(_):
                        nonlocal frame
                        frame = refresh('issue4-sleep-off-complete')
                        text = console()
                        return ('EV SET_YUV_MUTE ON' in text and
                            'FULL_VDF_PANEL_OUT_OFF' in text and
                            'FULL_VDF_NATIVE_REPLY_FREE' in text and 'cmd=0x118' in text and
                            'FULL_TOUCH_PANEL_COMMIT' in text and 'enable=0' in text and
                            'FULL_TOUCH_PANEL_REPLY_FREE' in text and
                            re.search(r'FUNCTIONAL_CAMERA_INTERLOCK[^\n]*cmd=0x403d[^\n]*mask=0x8000[^\n]*lock=0', text))
                    wait(issue4_sleep_off_complete, 10)
                    black = frame['pixel_sha256']
                    result['issue4_shutdown_completed_observed'] = True
                    save()
                    for _ in range(2):
                        time.sleep(.5)
                        frame = refresh('issue4-sleep-off-stable')
                        if frame['pixel_sha256'] != black:
                            raise RuntimeError('Power-save black frame was not stable before wake input')
                    wake_offset = len(console())
                    action('DOWN')
                    result['issue4_wake_down_requested'] = True
                    save()
                    def issue4_awake(_):
                        nonlocal frame
                        frame = refresh('issue4-wake')
                        return frame['firstboot_ui'].get('screen_id') == 0 and frame['pixel_sha256'] != black
                    wait(issue4_awake, 20)
                    result['issue4_input_wake_observed'] = True
                    wake_text = console()[wake_offset:]
                    result['issue4_apo_wake_triggered_observed'] = 'APO_WAKE_TRIGGERED' in wake_text
                    result['issue4_apo_upm_sent_observed'] = 'APO_WAKE_UPM_SENT' in wake_text
                    result['issue4_wake_boot_observed'] = ('scr0039_boot' in wake_text or 'rep_boot' in wake_text)
                    result['issue4_wake_shooting_observed'] = 'rep_shooting' in wake_text
                    save()
            if args.creative_look:
                pools('before-navigation')
                action('MODE', position='P')
                sequence = ['MENU', 'LEFT', 'LEFT', 'DOWN', 'DOWN', 'RIGHT'] + ['DOWN'] * 5 + ['RIGHT', 'DOWN', 'ENTER']
                for key in sequence:
                    action(key)
                    time.sleep(.2)
                    frame = refresh('navigate-' + key)
                if frame['firstboot_ui'].get('screen_id') != 0xd9:
                    raise RuntimeError('Creative Look page was not reached: ' + str(frame))
                result['creative_look_pixels_for_review'] = frame['pixel_sha256']
                save()
                pools('before-stress')
                stress(args.count)
                if args.candidate:
                    for _ in range(4):
                        action('MENU')
                        time.sleep(.3)
                        frame = refresh('menu-return')
                        if frame['firstboot_ui'].get('screen_id') == 0:
                            break
                    else:
                        raise RuntimeError('Did not return to the original shooting HUD')
                    def asleep(_):
                        nonlocal frame
                        frame = refresh('idle')
                        return frame['firstboot_ui'].get('screen_id') == 0x309
                    wait(asleep, 80)
                    result['post_stress_power_save_observed'] = True
                    black = frame['pixel_sha256']
                    action('DOWN')
                    def awake(_):
                        nonlocal frame
                        frame = refresh('wake')
                        return frame['firstboot_ui'].get('screen_id') == 0 and frame['pixel_sha256'] != black
                    wait(awake, 20)
                    result['post_stress_input_wake_observed'] = True
                    pools('after-wake')
                    save()
                return
            deadline = time.monotonic() + 1500
            while time.monotonic() < deadline:
                mailbox = output / 'command.json'
                if not mailbox.exists():
                    time.sleep(.1)
                    continue
                command = json.loads(mailbox.read_text())
                mailbox.rename(output / f'command-{time.time_ns()}.json')
                if command == {'action': 'stop'}:
                    break
                if command.get('action') == 'key':
                    action(command['key'], position=command.get('position'))
                    time.sleep(.2)
                    frame = refresh(command['key'].lower())
                elif command == {'action': 'snapshot'}:
                    frame = refresh('snapshot')
                elif command == {'action': 'stacks'}:
                    stacks('manual')
                elif command == {'action': 'pools'}:
                    pools('manual')
                elif command.get('action') == 'stress':
                    iterations = command.get('count', 1000)
                    if type(iterations) is not int or not 1 <= iterations <= 2000:
                        raise ValueError('Stress count must be 1..2000')
                    stress(iterations)
                else:
                    raise ValueError('Unknown probe command')
                print('ISSUE2_FRAME', counter, frame, flush=True)
            else:
                raise TimeoutError('Probe command deadline exceeded')
        except BaseException as error:
            result['error'] = repr(error)
            save()
            if not getattr(proc, '_menu_serial_desynchronized', False):
                pools('failure')
                stacks('failure')
            raise
        finally:
            if functional is not None:
                receipt = functional.before_close('issue4-probe-finally')
                result['functional_camera'] = {key: receipt.get(key) for key in (
                    'phase', 'broker_started', 'cleanup', 'hdmi_upm_cleanup', 'error')}
                save()
            if not getattr(proc, '_menu_serial_desynchronized', False):
                cleanup = session.handle(dict(action='camera_input', op='cleanup'))
                if cleanup.get('ok') is not True:
                    raise RuntimeError('Input cleanup failed: ' + str(cleanup))
                exported = sd_export()
                result['sd_export'] = exported
                if exported.get('ok') is not True:
                    raise RuntimeError('SD export failed: ' + str(exported))
                result['internal_storage'] = storage_shutdown(serial, run)
                save()

    original = menu_live.run_live
    fd = fast_shm.create_ram_memfd(24576)
    os.environ.update(A7C2_FAST_SHM='1', A7C2_FAST_SHM_FD=str(fd), MENU_CONTROL_FD='0')
    try:
        menu_live.run_live = drive
        outcome = runner['run'](instance, runtime, 300, live=True)
        if not outcome.get('verified'):
            raise RuntimeError('Probe failed; preserve original result.json: ' + str(outcome.get('error')))
    finally:
        menu_live.run_live = original
        os.close(fd)


if __name__ == '__main__':
    main()
