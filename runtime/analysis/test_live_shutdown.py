"""Host-only real socketpair shutdown contract; never starts QEMU or a device."""
import os
import socket
import threading
from types import SimpleNamespace

import pytest
import menu_control as control
import menu_live as live


@pytest.fixture(autouse=True)
def host_only(monkeypatch):
    monkeypatch.setenv('MENU_LIVE_KEY_FILE', 'host-only-shutdown-test')
    for key in ('MENU_LIVE_APP_INPUT', 'A7C2_MEDIA_INIT_WATCH', 'MENU_GUI_MODELS',
                'A7C2_STORAGE_PROFILE', 'A7C2_SINGLE_AP_SOCKETS', 'A7C2_SINGLE_AP_SOCKET_ROOT'):
        monkeypatch.delenv(key, raising=False)
    monkeypatch.setattr(live, 'serial_command', lambda *args, **kwargs: b'')


@pytest.fixture
def session(tmp_path):
    sessions = []

    def start(**kwargs):
        out = tmp_path / str(len(sessions))
        out.mkdir()
        (out / 'console.log').write_bytes(b'')
        parent, child = socket.socketpair()
        outcome = []

        def owner():
            try:
                live.run_live(SimpleNamespace(poll=lambda: None), out, child.detach(), **kwargs)
            except Exception as error:
                outcome.append(error)
            else:
                outcome.append(None)

        worker = threading.Thread(target=owner, daemon=True)
        worker.start()
        sessions.append((parent, worker, outcome))
        assert live.receive_message(parent, timeout=2)['type'] == 'ready'
        return parent, worker, outcome

    yield start
    for parent, worker, _ in sessions:
        parent.close()
        worker.join(timeout=2)
        assert not worker.is_alive(), 'host-only socket owner did not finish'


def request(parent, command):
    live.send_message(parent, command)
    return live.receive_message(parent, timeout=2)


def test_explicit_shutdown_accepts_and_returns_without_claiming_process_exit(session):
    parent, worker, outcome = session()
    assert request(parent, {'action': 'shutdown'}) == {'type': 'shutdown', 'accepted': True}
    worker.join(timeout=2)
    assert outcome == [None]


def test_non_SD_session_remains_closable_after_commands(session):
    parent, worker, outcome = session()
    assert request(parent, {'action': 'video_status'})['type'] == 'video_status'
    assert request(parent, {'action': 'shutdown'}) == {'type': 'shutdown', 'accepted': True}
    worker.join(timeout=2)
    assert outcome == [None]


def test_unknown_eof_remains_a_protocol_failure(session):
    parent, worker, outcome = session()
    parent.shutdown(socket.SHUT_WR)
    worker.join(timeout=2)
    assert len(outcome) == 1
    assert isinstance(outcome[0], RuntimeError)
    assert '未收到显式正常关闭请求' in str(outcome[0])
    assert isinstance(outcome[0].__cause__, RuntimeError)
    assert str(outcome[0].__cause__) == 'VM 控制通道已关闭'


def test_SD_shutdown_requires_current_successful_export(session):
    exports = iter([{'ok': True}, {'ok': False, 'error': 'flush not recovered'}, {'ok': True}])
    parent, worker, outcome = session(sd_export=lambda: next(exports))
    assert request(parent, {'action': 'shutdown'})['accepted'] is False
    assert request(parent, {'action': 'export_sd'})['ok'] is True
    assert request(parent, {'action': 'export_sd'})['ok'] is False
    assert request(parent, {'action': 'shutdown'})['accepted'] is False
    assert worker.is_alive()
    assert request(parent, {'action': 'export_sd'})['ok'] is True
    assert request(parent, {'action': 'shutdown'}) == {'type': 'shutdown', 'accepted': True}
    worker.join(timeout=2)
    assert outcome == [None]


def test_post_export_command_invalidates_shutdown_boundary(session):
    parent, worker, outcome = session(sd_export=lambda: {'ok': True})
    assert request(parent, {'action': 'export_sd'})['ok'] is True
    assert request(parent, {'action': 'video_status'})['type'] == 'video_status'
    assert request(parent, {'action': 'shutdown'})['accepted'] is False
    assert request(parent, {'action': 'export_sd'})['ok'] is True
    assert request(parent, {'action': 'shutdown'})['accepted'] is True
    worker.join(timeout=2)
    assert outcome == [None]


@pytest.mark.parametrize('frozen', [None, {'frozen_verified': True, 'frozen_partitions': 18,
                                         'original_freeze_bdev_used': True},
                                  {'frozen_verified': True, 'frozen_partitions': 19,
                                   'original_freeze_bdev_used': False},
                                  {'frozen_verified': True, 'frozen_partitions': 19,
                                   'original_freeze_bdev_used': True}])
def test_persistent_shutdown_requires_complete_existing_freeze_contract(session, monkeypatch, frozen):
    monkeypatch.setenv('A7C2_STORAGE_PROFILE', 'product-single-disk-v1')
    parent, worker, outcome = session(sd_export=lambda: {'ok': True}, storage_shutdown=lambda *_: frozen)
    assert request(parent, {'action': 'export_sd'})['ok'] is True
    assert request(parent, {'action': 'shutdown'})['accepted'] is False
    assert request(parent, {'action': 'export_sd', 'shutdown_storage': True})['ok'] is True
    reply = request(parent, {'action': 'shutdown'})
    assert reply['accepted'] is (bool(frozen) and frozen.get('frozen_partitions') == 19
                                 and frozen.get('original_freeze_bdev_used') is True)
    if reply['accepted']:
        worker.join(timeout=2)
        assert outcome == [None]
    else:
        assert worker.is_alive()


@pytest.mark.parametrize('has_export', [False, True])
def test_unknown_storage_profile_never_authorizes_shutdown(session, monkeypatch, has_export):
    monkeypatch.setenv('A7C2_STORAGE_PROFILE', 'unknown-storage')
    parent, worker, _ = session(sd_export=(lambda: {'ok': True}) if has_export else None)
    if has_export:
        assert request(parent, {'action': 'export_sd'})['ok'] is True
    assert request(parent, {'action': 'shutdown'})['accepted'] is False
    assert worker.is_alive()


def test_malformed_shutdown_is_not_accepted(session):
    parent, worker, outcome = session()
    live.send_message(parent, {'action': 'shutdown', 'ignore_save': True})
    worker.join(timeout=2)
    assert len(outcome) == 1 and isinstance(outcome[0], ValueError)


def test_real_diagnostic_fault_still_rejects_shutdown_after_export(session, monkeypatch):
    parent, worker, _ = session(sd_export=lambda: {'ok': True})
    monkeypatch.setattr(live.FirmwareMonitor, 'check', lambda *_: (_ for _ in ()).throw(live.FirmwareFault('real fault')))
    assert request(parent, {'action': 'export_sd'})['ok'] is True
    assert request(parent, {'action': 'shutdown'}) == {'type': 'error', 'error': 'real fault'}
    assert worker.is_alive()


@pytest.mark.parametrize('bad_reply', [None, {'type': 'shutdown', 'accepted': False},
                                     {'type': 'shutdown', 'accepted': 1},
                                     {'type': 'shutdown', 'accepted': True, 'exited': True}])
def test_controller_rejects_missing_or_invalid_acceptance(tmp_path, monkeypatch, bad_reply):
    vm, owner, wire = controller_owner(tmp_path, monkeypatch, bad_reply=bad_reply)
    vm.start()
    assert owner.ready.wait(timeout=2)
    with pytest.raises(RuntimeError):
        vm.close()
    assert vm.state == 'error' and vm.cleanup_error
    assert {'action': 'shutdown'} in wire
    assert owner.finished.wait(timeout=2)


def controller_owner(tmp_path, monkeypatch, *, bad_reply='actual', exit_rc=0, finish_gate=None):
    """Use the real VM worker and socketpair with an in-process protocol owner."""
    out = tmp_path / 'menu-runs/run-host-only'
    out.mkdir(parents=True)
    (out / 'console.log').write_bytes(b'')
    (out / 'runtime-manifest.json').write_text('{}')
    wire = []
    owner = SimpleNamespace(returncode=None, ready=threading.Event(), accepted=threading.Event(), finished=threading.Event())
    owner.poll = lambda: owner.returncode

    def wait(timeout):
        assert owner.finished.wait(timeout), 'protocol owner did not exit'
        return owner.returncode

    owner.wait = wait

    def launch(_command, **kwargs):
        descriptor = os.dup(int(kwargs['env']['MENU_CONTROL_FD']))

        def run():
            try:
                if bad_reply == 'actual':
                    live.run_live(SimpleNamespace(poll=lambda: None), out, descriptor,
                                  sd_export=lambda: {'ok': True})
                else:
                    with socket.socket(fileno=descriptor) as peer:
                        live.send_message(peer, {'type': 'ready', 'run': str(out)})
                        command = live.receive_message(peer, timeout=2)
                        wire.append(command)
                        assert command == {'action': 'export_sd'}
                        live.send_message(peer, {'type': 'sd_export', 'ok': True})
                        command = live.receive_message(peer, timeout=2)
                        wire.append(command)
                        assert command == {'action': 'shutdown'}
                        if bad_reply is not None:
                            live.send_message(peer, bad_reply)
                owner.accepted.set()
                if finish_gate is not None:
                    assert finish_gate.wait(timeout=2), 'test backend exit gate did not release'
                owner.returncode = exit_rc
            except Exception as error:
                owner.error = error
                owner.returncode = 1
            finally:
                owner.finished.set()

        threading.Thread(target=run, daemon=True).start()
        return owner

    vm = control.VM(natural_boot=True, native_display='none')
    vm.continuous_display = False
    original_event = vm.event

    def event(message, *args, **kwargs):
        result = original_event(message, *args, **kwargs)
        if vm.state == 'running':
            owner.ready.set()
        return result

    vm.event = event
    monkeypatch.setattr(control, 'BASE', tmp_path)
    monkeypatch.setattr(control.launcher, 'profile_environment', lambda *args, **kwargs: {})
    monkeypatch.setattr(control.subprocess, 'Popen', launch)
    monkeypatch.setattr(control, 'wait_functional_camera_owner', lambda p: p.wait(timeout=2))
    monkeypatch.setattr(control.os, 'killpg', lambda *_: pytest.fail('host-only test must not signal a process'))
    return vm, owner, wire


def test_actual_controller_close_and_actual_live_loop_finish_cleanly(tmp_path, monkeypatch):
    vm, owner, _ = controller_owner(tmp_path, monkeypatch)
    vm.start()
    assert owner.ready.wait(timeout=2)
    vm.close()
    assert vm.state == 'exited' and not vm.error and not vm.cleanup_error
    assert not vm.thread.is_alive() and vm.owned_process is None
    assert owner.returncode == 0


def test_shutdown_acceptance_still_waits_for_backend_process_exit(tmp_path, monkeypatch):
    gate = threading.Event()
    vm, owner, _ = controller_owner(tmp_path, monkeypatch, finish_gate=gate)
    vm.start()
    assert owner.ready.wait(timeout=2)
    try:
        vm.stop()
        assert owner.accepted.wait(timeout=2)
        assert vm.state == 'stopping' and vm.owned_process is owner
        assert not vm.shutdown_done.is_set() and owner.returncode is None
    finally:
        gate.set()
        vm.close()
    assert vm.state == 'exited' and owner.returncode == 0


@pytest.mark.parametrize('explicit', [False, True])
def test_cold_consumer_requires_explicit_shutdown_even_after_verified_save(tmp_path, monkeypatch, explicit):
    import hashlib
    import json
    import original_cold_live as cold
    import sd_export_lifecycle
    import sony_usb_device

    monkeypatch.setenv('A7C2_STORAGE_PROFILE', 'product-single-disk-v1')
    monkeypatch.delenv('A7C2_SETTINGS_PERSIST', raising=False)
    monkeypatch.delenv('A7C2_FAST_SHM_FD', raising=False)
    monkeypatch.setattr(sony_usb_device, 'require_disconnected', lambda *_: None)
    (tmp_path / 'console.log').write_bytes(b'')
    (tmp_path / 'build').mkdir()
    (tmp_path / 'build/result.json').write_text('{}')

    def exported(_once, _serial, _sequence, publish):
        row = {'ok': True, 'card_published': True, 'sha256': 'c' * 64,
               'flush_lifecycle': {'ok': True}}
        (tmp_path / 'SD').mkdir(exist_ok=True)
        publish(row)
        return row

    def freeze(_serial, out):
        raw = b'host-only verified freeze boundary'
        (out / 'persistent-shutdown.raw').write_bytes(raw)
        row = dict(frozen_verified=True, frozen_partitions=19, original_freeze_bdev_used=True,
                   raw_sha256=hashlib.sha256(raw).hexdigest())
        (out / 'persistent-shutdown.json').write_text(json.dumps(row))
        return row

    monkeypatch.setattr(sd_export_lifecycle, 'export_with_flush_lifecycle', exported)
    monkeypatch.setattr(cold.storage, 'prepare_shutdown', freeze)
    parent, child = socket.socketpair()
    monkeypatch.setenv('MENU_CONTROL_FD', str(child.detach()))
    built = dict(sd_card={'bytes': 4096}, ram0_sha256='a' * 64, kernel_sha256='b' * 64,
                 overwrite={'entries': []}, helper_sources={})
    outcome = []

    def owner():
        try:
            outcome.append(cold.live_session(SimpleNamespace(poll=lambda: None), tmp_path, None, built))
        except Exception as error:
            outcome.append(error)

    worker = threading.Thread(target=owner, daemon=True)
    worker.start()
    try:
        assert live.receive_message(parent, timeout=2)['type'] == 'ready'
        assert request(parent, {'action': 'export_sd', 'shutdown_storage': True})['ok'] is True
        assert cold.saved_for_close(tmp_path)
        if explicit:
            assert request(parent, {'action': 'shutdown'}) == {'type': 'shutdown', 'accepted': True}
        else:
            parent.shutdown(socket.SHUT_WR)
    finally:
        parent.close()
        worker.join(timeout=2)
    assert not worker.is_alive() and len(outcome) == 1
    if explicit:
        assert outcome[0]['save_verified'] is True
    else:
        assert isinstance(outcome[0], RuntimeError)
        assert '未收到显式正常关闭请求' in str(outcome[0])


def test_acceptance_does_not_hide_nonzero_owner_exit(tmp_path, monkeypatch):
    vm, owner, _ = controller_owner(tmp_path, monkeypatch, exit_rc=7)
    vm.start()
    assert owner.ready.wait(timeout=2)
    with pytest.raises(RuntimeError):
        vm.close()
    assert owner.returncode == 7
    assert vm.state == 'error' and vm.cleanup_error
