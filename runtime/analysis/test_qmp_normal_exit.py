"""Host-only correlated QMP acknowledgement and successful-exit owner guard tests."""
import json
import subprocess
from types import SimpleNamespace
from unittest.mock import Mock

import pytest
import menu_live as live


class Wire:
    def __init__(self, error=False):
        self.error = error

    def write(self, encoded):
        self.request = json.loads(encoded)
        return len(encoded)

    def flush(self):
        pass

    def readline(self, limit):
        key, value = ("error", {"desc": "refused"}) if self.error else ("return", {})
        return (json.dumps({"id": self.request["id"], key: value}) + "\n").encode()


@pytest.fixture
def owner(monkeypatch):
    process = SimpleNamespace(pid=12345, poll=Mock(return_value=0), wait=Mock(return_value=0))
    retained = []
    monkeypatch.setattr(live, "retain_running_owner",
                        lambda proc, run, cause=None, **kwargs: retained.append((proc, cause, kwargs)))
    return process, retained


def acknowledge(process):
    assert live.qmp_transaction(process, Wire(), "quit") == {"return": {}}


@pytest.mark.parametrize("code", [0, None])
def test_successful_quit_and_confirmed_zero_exit_are_not_unknown(owner, tmp_path, code):
    process, retained = owner
    acknowledge(process)
    with pytest.raises(SystemExit) as caught:
        with live.guard_live_owner(process, tmp_path):
            raise SystemExit(code)
    assert caught.value.code == code
    process.wait.assert_called_once_with(timeout=30)
    assert not retained


def test_success_code_without_quit_ack_keeps_unknown_owner(owner, tmp_path):
    process, retained = owner
    with pytest.raises(SystemExit):
        with live.guard_live_owner(process, tmp_path):
            raise SystemExit(0)
    process.wait.assert_not_called()
    assert len(retained) == 1


@pytest.mark.parametrize("flag", ["_menu_qmp_desynchronized", "_menu_serial_desynchronized"])
def test_ack_does_not_bypass_unknown_boundary(owner, tmp_path, flag):
    process, retained = owner
    acknowledge(process)
    setattr(process, flag, True)
    with pytest.raises(SystemExit):
        with live.guard_live_owner(process, tmp_path):
            raise SystemExit(0)
    process.wait.assert_not_called()
    assert len(retained) == 1


@pytest.mark.parametrize("error", [RuntimeError("guest exception"), SystemExit(1), KeyboardInterrupt()])
def test_actual_errors_survive_even_after_quit_ack(owner, tmp_path, error):
    process, retained = owner
    acknowledge(process)
    with pytest.raises(type(error)) as caught:
        with live.guard_live_owner(process, tmp_path):
            raise error
    assert caught.value is error
    process.wait.assert_not_called()
    assert retained[0][1] is error


@pytest.mark.parametrize("wait_error", [subprocess.TimeoutExpired("owned-qemu", 30), OSError("wait failed")])
def test_unconfirmed_exit_keeps_owner_and_wait_cause(owner, tmp_path, wait_error):
    process, retained = owner
    acknowledge(process)
    process.wait.side_effect = wait_error
    with pytest.raises(type(wait_error)) as caught:
        with live.guard_live_owner(process, tmp_path):
            raise SystemExit(0)
    assert caught.value is wait_error
    assert retained[0][1] is wait_error


def test_nonzero_exit_is_a_failure_even_after_valid_quit(owner, tmp_path):
    process, retained = owner
    acknowledge(process)
    process.wait.return_value = 1
    with pytest.raises(RuntimeError, match="nonzero"):
        with live.guard_live_owner(process, tmp_path):
            raise SystemExit(0)
    assert len(retained) == 1


def test_large_async_event_burst_is_bounded_but_not_starved(monkeypatch):
    monkeypatch.setenv('MENU_FUNCTIONAL_CAMERA_LAYOUT', 'high-ddr-6g-v1')
    class Burst(Wire):
        def __init__(self):
            super().__init__(False)
            self.remaining = 2048

        def readline(self, limit):
            if self.remaining:
                self.remaining -= 1
                return b'{"event":"RESET"}\n'
            return super().readline(limit)

    process = SimpleNamespace()
    stream = Burst()
    assert live.qmp_transaction(process, stream, 'pmemsave', {}) == {'return': {}}
    assert stream.remaining == 0


def test_default_async_event_budget_is_unchanged(monkeypatch):
    monkeypatch.delenv('MENU_FUNCTIONAL_CAMERA_LAYOUT', raising=False)

    class Burst(Wire):
        def __init__(self):
            super().__init__(False)
            self.remaining = 1025

        def readline(self, limit):
            if self.remaining:
                self.remaining -= 1
                return b'{"event":"RESET"}\n'
            return super().readline(limit)

    with pytest.raises(RuntimeError, match='after 1024 events'):
        live.qmp_transaction(SimpleNamespace(), Burst(), 'pmemsave', {})


def test_qmp_error_is_not_a_quit_ack(owner):
    process, _ = owner
    with pytest.raises(RuntimeError, match="refused"):
        live.qmp_transaction(process, Wire(error=True), "quit")
    assert process._menu_qmp_quit_acknowledged is False


def test_followup_request_invalidates_previous_quit_ack(owner):
    process, _ = owner
    acknowledge(process)
    assert process._menu_qmp_quit_acknowledged is True
    live.qmp_transaction(process, Wire(), "query-status")
    assert process._menu_qmp_quit_acknowledged is False
