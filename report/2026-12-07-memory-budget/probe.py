#!/usr/bin/env python3
"""Measure an existing original-cold/input probe without copying its prepared assets."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import runpy
import subprocess
import sys
import threading
import time


ROOT = Path(__file__).resolve().parents[2]
PROJECT_LINE = 'project_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"'


def counters(text):
    result = {}
    for line in text.splitlines():
        fields = line.replace(':', '').split()
        if len(fields) >= 2 and fields[1].isdigit():
            result[fields[0]] = int(fields[1]) * (1024 if fields[-1] == 'kB' else 1)
    return result


def process_tree(pid):
    found, pending = set(), [pid]
    while pending:
        current = pending.pop()
        if current in found:
            continue
        found.add(current)
        try:
            pending.extend(map(int, Path(f'/proc/{current}/task/{current}/children').read_text().split()))
        except FileNotFoundError:
            pass
    return sorted(found)


def cgroup_counters():
    lines = Path('/proc/self/cgroup').read_text().splitlines()
    group = next(line[3:] for line in lines if line.startswith('0::'))
    root = Path('/sys/fs/cgroup') / group.lstrip('/')
    result = {'path': str(root)}
    for name in ('memory.current', 'memory.peak', 'memory.max', 'memory.swap.current',
                 'memory.swap.max', 'memory.events'):
        path = root / name
        if path.exists():
            result[name] = path.read_text().strip()
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--product', type=Path)
    parser.add_argument('--output', type=Path)
    parser.add_argument('--launcher', type=Path)
    parser.add_argument('--count', type=int, default=60)
    parser.add_argument('--selftest', action='store_true')
    args = parser.parse_args()
    if args.selftest:
        assert counters('Rss: 42 kB\nPss_Shmem: 8 kB\noom_kill 0') == {
            'Rss': 43008, 'Pss_Shmem': 8192, 'oom_kill': 0}
        assert os.getpid() in process_tree(os.getpid())
        assert PROJECT_LINE in (ROOT / 'runtime/analysis/qemu-kernel-probe.sh').read_text()
        print('MEMORY_PROBE_SELFTEST_PASS')
        return
    if not all((args.product, args.output, args.launcher)) or not 1 <= args.count <= 2000:
        parser.error('--product, --output, --launcher and --count 1..2000 required')
    product, output = args.product.resolve(), args.output.absolute()
    if (output != output.resolve() or not output.is_relative_to(product / 'runtime/diagnostics')
            or output.exists() or not product.is_dir()):
        raise ValueError('New canonical output under the prepared product runtime/diagnostics required')
    reserve, peak = 64 * 1024**3, 12 * 1024**3
    free = os.statvfs(product).f_bavail * os.statvfs(product).f_frsize
    if free < reserve + peak:
        raise OSError('Memory probe needs 64GiB reserve plus 12GiB new disk peak')
    output.mkdir(mode=0o700)
    (output / 'tmp').mkdir(mode=0o700)
    os.environ.update(TMPDIR=str(output / 'tmp'), PYTHONDONTWRITEBYTECODE='1')
    source = args.launcher.resolve().read_bytes()
    text = source.decode()
    if text.count(PROJECT_LINE) != 1:
        raise ValueError('Launcher path binding changed; refuse an unreviewed adapter')
    # Only bind the asset root; all launcher logic stays byte-identical to the selected source.
    bound = text.replace(PROJECT_LINE, 'project_dir=' + __import__('shlex').quote(str(product / 'runtime')))
    launcher = output / 'qemu-kernel-probe.sh'
    launcher.write_text(bound)
    assert launcher.read_bytes() == bound.encode()
    original_popen = subprocess.Popen
    stop = threading.Event()
    sampler = None
    start = time.monotonic()
    receipt = dict(source=str(args.launcher.resolve()), source_sha256=hashlib.sha256(source).hexdigest(),
                   staged_launcher_sha256=hashlib.sha256(launcher.read_bytes()).hexdigest(),
                   free_before=free, peak_budget_bytes=peak, reserve_bytes=reserve,
                   physical_devices_used=False, host_ui_exercised=False, samples=0, qemu_samples=0,
                   sampler_finished=False, sampler_error=None, diagnostic_errors=[],
                   probe_source_sha256=hashlib.sha256(Path(__file__).read_bytes()).hexdigest(),
                   next_consumer='memory footprint comparison',
                   reclaim_condition='VM exited and references audited; retain original receipts')

    def sample(pid):
        try:
            with (output / 'samples.jsonl').open('x') as stream:
                while not stop.is_set():
                    row = dict(elapsed=time.monotonic() - start, processes=[], cgroup=cgroup_counters())
                    for member in process_tree(pid):
                        base = Path(f'/proc/{member}')
                        try:
                            executable = os.readlink(base / 'exe')
                            if not Path(executable).name.startswith('qemu-system-aarch64'):
                                continue
                            status = counters((base / 'status').read_text())
                            memory = counters((base / 'smaps_rollup').read_text())
                            row['processes'].append(dict(pid=member, executable=executable,
                                                         status=status, memory=memory))
                        except (FileNotFoundError, ProcessLookupError):
                            continue
                    stream.write(json.dumps(row) + '\n')
                    stream.flush()
                    receipt['samples'] += 1
                    receipt['qemu_samples'] += len(row['processes'])
                    stop.wait(.25)
            receipt['sampler_finished'] = True
        except BaseException as error:
            receipt['sampler_error'] = repr(error)

    class MeasuredPopen(original_popen):
        def __init__(self, command, *positional, **kw):
            nonlocal sampler
            selected = (isinstance(command, list) and len(command) > 1
                        and command[0] == 'bash'
                        and command[1] == str(product / 'runtime/analysis/qemu-kernel-probe.sh'))
            if selected:
                if sampler is not None:
                    raise RuntimeError('Probe refuses more than one owned QEMU launch')
                command = [command[0], str(launcher), *command[2:]]
                receipt['launch_elapsed'] = time.monotonic() - start
            super().__init__(command, *positional, **kw)
            if selected:
                receipt['owner_pid'] = self.pid
                sampler = threading.Thread(target=sample, args=(self.pid,), daemon=True)
                sampler.start()

    sys.path.insert(0, str(product / 'runtime/analysis'))
    import menu_live
    original_qmp = menu_live.qmp_transaction

    def measured_qmp(process, stream, command, arguments=None, **kw):
        if command == 'quit':
            receipt['before_quit_elapsed'] = time.monotonic() - start
            receipt['qmp_peer_samples'] = {}
            try:
                for name in ('roms', 'jit'):
                    receipt['qmp_peer_samples'][name] = original_qmp(
                        process, stream, 'human-monitor-command', {'command-line': 'info ' + name})
                for pid in process_tree(process.pid):
                    base = Path(f'/proc/{pid}')
                    try:
                        if not Path(os.readlink(base / 'exe')).name.startswith('qemu-system-aarch64'):
                            continue
                        command_line = (base / 'cmdline').read_bytes()
                        (output / 'qemu-command.json').write_text(json.dumps(
                            command_line.decode().rstrip('\0').split('\0'), indent=2) + '\n')
                        (output / 'qemu-smaps.txt').write_text((base / 'smaps').read_text())
                        for fd in (base / 'fd').iterdir():
                            if os.readlink(fd).startswith('/memfd:a7c2-guest-ram'):
                                info = fd.stat()
                                receipt['ram_memfd'] = dict(logical_bytes=info.st_size,
                                    allocated_bytes=info.st_blocks * 512, device=info.st_dev, inode=info.st_ino)
                    except FileNotFoundError:
                        continue
            except Exception as error:
                receipt['diagnostic_errors'].append(repr(error))
                if getattr(process, '_menu_qmp_desynchronized', False):
                    raise
        return original_qmp(process, stream, command, arguments, **kw)

    subprocess.Popen = MeasuredPopen
    menu_live.qmp_transaction = measured_qmp
    sys.argv = [str(ROOT / 'report/2026-12-07-issue-2-input-stall/probe.py'),
                '--product', str(product), '--output', str(output / 'guest'),
                '--creative-look', '--count', str(args.count), '--candidate']
    try:
        runpy.run_path(sys.argv[0], run_name='__main__')
        receipt['probe_completed'] = True
    except BaseException as error:
        receipt['error'] = repr(error)
        raise
    finally:
        stop.set()
        if sampler is not None:
            sampler.join(timeout=5)
            receipt['sampler_stopped'] = not sampler.is_alive()
        subprocess.Popen = original_popen
        menu_live.qmp_transaction = original_qmp
        receipt['elapsed'] = time.monotonic() - start
        receipt['final_cgroup'] = cgroup_counters()
        receipt['measurement_valid'] = bool(receipt.get('probe_completed') and receipt['sampler_finished']
            and not receipt['sampler_error'] and receipt.get('sampler_stopped')
            and receipt['qemu_samples'] > 0 and not receipt['diagnostic_errors'])
        (output / 'memory.json').write_text(json.dumps(receipt, indent=2) + '\n')
        if receipt.get('probe_completed') and not receipt['measurement_valid']:
            raise RuntimeError('Memory measurement invalid; original guest/measurement receipts retained')


if __name__ == '__main__':
    main()
