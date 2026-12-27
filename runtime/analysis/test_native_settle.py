"""Exercise the probe's actual bind and settle blocks, never its launcher."""
import json
import os
from pathlib import Path
import re
import runpy
import select
import socket
import struct
import subprocess
import sys
from contextlib import ExitStack
from textwrap import dedent
from types import SimpleNamespace

if __name__ == '__main__':
    # A distinct Unix peer; SO_PEERCRED on a pre-fork socketpair would be the parent.
    with socket.socket(socket.AF_UNIX) as peer:
        peer.connect(bytes.fromhex(sys.argv[1]))
        peer.sendall(b'pending event')
        sys.stdin.buffer.read(1)
    sys.exit(0)

import pytest
import menu_live
from fsck_recovery import process_identity


PROBE = Path(__file__).with_name('qemu-menu-probe.py')
SOURCE = PROBE.read_text()


def block(start, stop):
    i = SOURCE.index(start)
    return compile(dedent(SOURCE[i:SOURCE.index(stop, i)]), str(PROBE), 'exec')


HELPERS = block('def diagnostic_done(', 'parser = argparse.')
BIND = block('                qmp("qmp_capabilities")', '                if functional_camera is not None:')
SETTLE = block('                settle = int(', '                if functional_camera is not None and not crashed_during_settle:')
DIAG = block('                prompt_deadline = ', '                deadline = time.monotonic() + int(os.environ.get("MENU_DIAG_TIMEOUT"')


@pytest.mark.parametrize('case', ['exit', 'wrapper-live', 'peer-live', 'no-hup', 'error', 'bad-ticks',
                                  'wrong-peer', 'no-pidfd', 'no-owner', 'claim-changed', 'owner-changed',
                                  'live', 'observe', 'standalone', 'exception'])
def test_native_settle(tmp_path, monkeypatch, case):
    monkeypatch.setenv('MENU_SETTLE_SECONDS', '480')
    api = runpy.run_path(str(PROBE.parents[2]/'source/cp-boot/native-link.py'))
    console = tmp_path/'console.log'
    console.touch()
    clock = 0
    calls, pins = [], []
    original_open = os.pidfd_open

    def pin(pid, flags):
        if case == 'no-pidfd':
            raise OSError('pidfd unavailable')
        pins.append(original_open(pid, flags))
        return pins[-1]

    monkeypatch.setattr(os, 'pidfd_open', pin)
    with ExitStack() as resources:
        listener = resources.enter_context(socket.socket(socket.AF_UNIX))
        listener.bind('')  # Linux auto-bound abstract name, no filesystem socket.
        listener.listen()
        listener.settimeout(5)
        peer = resources.enter_context(subprocess.Popen(
            [sys.executable, '-B', __file__, listener.getsockname().hex()], stdin=subprocess.PIPE))
        sock = resources.enter_context(listener.accept()[0])
        assert sock.recv(1, socket.MSG_PEEK) == b'p'
        proc = resources.enter_context(subprocess.Popen(['/usr/bin/true'], stdin=subprocess.PIPE, bufsize=0))
        assert proc.wait(timeout=5) == 0
        identity = process_identity(peer.pid)
        owner = dict(ready=True, owner_pid=os.getpid(), qemu_pid=peer.pid, qemu_uid=os.getuid(),
                     qemu_gid=os.getgid(), qemu_start_ticks=str(identity['start_ticks'] + (case == 'bad-ticks')),
                     host_boot_id=identity['boot_id'], qmp_peer=dict(pid=peer.pid + (case == 'wrong-peer'),
                     uid=os.getuid(), gid=os.getgid()))
        with api['_directory'](tmp_path) as fd:
            api['_write_json'](fd, 'ap-admission.claim', {'fixture': True})
            claim, claim_sha = api['read_ap_admission_claim'](tmp_path)
            owner.update(claim_sha256=claim_sha, run_root_identity=api['_root'](os.fstat(fd)))
            api['_write_json'](fd, 'native-ap-vm.json', owner)
            bound = api['_read_json'](fd, 'native-ap-vm.json', private=True)
        api['bind_ap_vm_owner'] = lambda *args: (None, None) if case == 'no-owner' else bound
        if case in ('no-hup', 'error'):
            real = select.poll()
            def events(timeout):
                return [(fd, (select.POLLIN if case == 'no-hup' else select.POLLERR | select.POLLHUP)
                         if fd == sock.fileno() else mask) for fd, mask in real.poll(timeout)]
            monkeypatch.setattr(select, 'poll', lambda: SimpleNamespace(register=real.register, poll=events))

        def sleep(seconds):
            nonlocal clock
            clock += seconds
            if clock != 269:
                return
            if case == 'peer-live':
                sock.shutdown(socket.SHUT_RDWR)
            else:
                peer.stdin.close()
                assert peer.wait(timeout=5) == 0
            if case == 'exception':
                console.write_bytes(b'Exception> ')
            if case in ('owner-changed', 'claim-changed'):
                (tmp_path/('native-ap-vm.json' if case == 'owner-changed' else 'ap-admission.claim')).write_text('{}')

        scope = dict(os=os, socket=socket, struct=struct, re=re, qmp_resources=resources, sock=sock,
                     proc=SimpleNamespace(poll=lambda: None) if case == 'wrapper-live' else proc,
                     native_pair=None if case == 'standalone' else tmp_path, native_api=api,
                     native_binary=None, native_admission=None, native_claim=claim, native_claim_sha=claim_sha,
                     native_control_fd=None, native_vm_owner=None, out=tmp_path, live_fd='4' if case == 'live' else None,
                     args=SimpleNamespace(observe=case == 'observe'), time=SimpleNamespace(monotonic=lambda: clock, sleep=sleep),
                     qmp=lambda name, *args: calls.append(name), functional_camera=None, yc_inject='',
                     audio_boot_config=None, manifest={'rc_board_profile': False})
        for stage in (HELPERS, BIND, SETTLE):
            exec(stage, scope)
        assert calls == ['qmp_capabilities'] + ['pmemsave'] * 10
        assert scope['crashed_during_settle'] == (case == 'exception')
        assert clock == (269 if case in ('exit', 'exception') else 480)
        if case in ('live', 'observe', 'standalone', 'no-owner'):
            assert not pins
        if case == 'exit':
            assert len(pins) == 1 and sock.recv(1, socket.MSG_PEEK) == b'p'
            with pytest.raises(BrokenPipeError), menu_live.guard_live_owner(proc, tmp_path):
                scope.update(diagnostic=[':'], serial_command=menu_live.serial_command)
                exec(DIAG, scope)
            receipt = json.loads((tmp_path/'qmp-exit-unknown.json').read_bytes())
            assert receipt['process_exit_observed'] and receipt['serial_boundary_known'] is False
            assert not receipt['signals_sent'] and not receipt['owner_retention_intent']
    for fd in pins:
        with pytest.raises(OSError):
            os.fstat(fd)
