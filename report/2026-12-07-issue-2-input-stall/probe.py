#!/usr/bin/env python3
"""Drive real original-cold App32/fast-shm input; retain a guest stack at a stalled frame."""
import argparse
import base64
import hashlib
import io
import json
import os
from pathlib import Path
import re
import runpy
import sys
import time


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--product', type=Path, required=True, help='prepared product with official imported assets')
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--creative-look', action='store_true')
    parser.add_argument('--count', type=int, default=1000)
    parser.add_argument('--honest-routing', default='')
    parser.add_argument('--factory', type=Path)
    parser.add_argument('--candidate', action='store_true', help='stage this main worktree CP transport and cold insmod adapter')
    args = parser.parse_args()
    if not 1 <= args.count <= 2000:
        parser.error('--count must be 1..2000')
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
    runtime = output / 'run'
    runtime.mkdir(mode=0o700)
    result = dict(resolved=False, host_ui_exercised=False, input_route='actual window App32 fast-shm path')
    with (analysis / 'menu-root/usr/lib/appFw.so').open('rb') as stream:
        result['firmware_app_sha256'] = hashlib.file_digest(stream, 'sha256').hexdigest()
    counter = 0

    def save():
        (output / 'probe-result.json').write_text(json.dumps(result, indent=2) + '\n')

    def drive(proc, run, descriptor, *, display_capture, sd_export, storage_shutdown, fast_shm_view, **unused):
        nonlocal counter
        monitor = FirmwareMonitor(run / 'console.log')
        sender = fast_shm.FastShmAppInput(fast_shm_view, None, proc, monitor)
        session = camera_input_module().InputSession(sender, app_input=True)
        if not fast_shm_view.guest_input_ready():
            raise RuntimeError('Required actual fast-shm input worker is not ready')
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
            message = display_capture()
            image = Image.open(io.BytesIO(base64.b64decode(message['png']))).convert('RGB')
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
