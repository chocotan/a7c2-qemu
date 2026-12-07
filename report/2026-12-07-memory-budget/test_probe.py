"""Failure-path checks for the optional memory measurement wrapper; no guest or assets."""
import importlib.util
import json
import os
from pathlib import Path
import sys
import threading
from types import ModuleType, SimpleNamespace

import pytest


def setup(tmp_path, monkeypatch, qmp):
    path = Path(__file__).with_name('probe.py')
    spec = importlib.util.spec_from_file_location('memory_probe_tested', path)
    probe = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(probe)
    product = tmp_path / 'product'
    (product / 'runtime/diagnostics').mkdir(parents=True)
    output = product / 'runtime/diagnostics/result'
    launcher = tmp_path / 'launcher.sh'
    launcher.write_text(probe.PROJECT_LINE + '\n')
    menu = ModuleType('menu_live')
    menu.qmp_transaction = qmp
    monkeypatch.setitem(sys.modules, 'menu_live', menu)
    monkeypatch.setattr(sys, 'argv', [str(path), '--product', str(product), '--output', str(output),
                                    '--launcher', str(launcher), '--count', '1'])
    monkeypatch.setattr(probe.os, 'statvfs', lambda _: SimpleNamespace(f_bavail=100 * 1024**3, f_frsize=1))
    return probe, product, output, menu


@pytest.mark.parametrize('failure', ['hmp', 'proc', 'desynchronized'])
def test_diagnostic_failure_allows_only_synchronized_quit(tmp_path, monkeypatch, failure):
    calls = []
    process = SimpleNamespace(pid=os.getpid())

    def qmp(proc, stream, command, arguments=None, **kw):
        calls.append(command)
        if command == 'human-monitor-command' and failure != 'proc':
            if failure == 'desynchronized':
                proc._menu_qmp_desynchronized = True
            raise RuntimeError('synthetic diagnostic failure')
        return {'return': {}}

    probe, _, output, menu = setup(tmp_path, monkeypatch, qmp)
    if failure == 'proc':
        def denied(_):
            raise PermissionError('synthetic proc permission failure')
        monkeypatch.setattr(probe.os, 'readlink', denied)

    def exercise(*args, **kw):
        menu.qmp_transaction(process, None, 'quit')

    monkeypatch.setattr(probe.runpy, 'run_path', exercise)
    expected = 'synthetic diagnostic' if failure == 'desynchronized' else 'Memory measurement invalid'
    with pytest.raises(RuntimeError, match=expected):
        probe.main()
    assert ('quit' in calls) == (failure != 'desynchronized')
    receipt = json.loads((output / 'memory.json').read_text())
    assert receipt['diagnostic_errors'] and receipt['measurement_valid'] is False


@pytest.mark.parametrize('failure', ['exception', 'no-qemu-samples'])
def test_invalid_sampling_never_publishes_valid_memory_result(tmp_path, monkeypatch, failure):
    probe, product, output, _ = setup(tmp_path, monkeypatch, lambda *a, **kw: {'return': {}})
    entered = threading.Event()

    class NoGuestPopen:
        def __init__(self, *args, **kw):
            self.pid = os.getpid()

    def exercise(*args, **kw):
        probe.subprocess.Popen(['bash', str(product / 'runtime/analysis/qemu-kernel-probe.sh')])
        assert entered.wait(2)

    def tree(pid):
        entered.set()
        if failure == 'exception':
            raise PermissionError('synthetic sampler failure')
        return []

    monkeypatch.setattr(probe.subprocess, 'Popen', NoGuestPopen)
    monkeypatch.setattr(probe.runpy, 'run_path', exercise)
    monkeypatch.setattr(probe, 'process_tree', tree)
    with pytest.raises(RuntimeError, match='Memory measurement invalid'):
        probe.main()
    receipt = json.loads((output / 'memory.json').read_text())
    assert receipt['probe_completed'] is True
    assert receipt['measurement_valid'] is False and receipt['qemu_samples'] == 0
    assert receipt['sampler_stopped'] is True
    assert receipt['sampler_finished'] == (failure != 'exception')
    assert bool(receipt['sampler_error']) == (failure == 'exception')
