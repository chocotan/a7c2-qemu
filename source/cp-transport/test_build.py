"""Source-keyed builds retain failures, retry fresh, and check actual kernel entities."""
import importlib.util
from pathlib import Path
import subprocess

import pytest

HERE = Path(__file__).resolve().parent


def load():
    spec = importlib.util.spec_from_file_location('cp_transport_build_test', HERE / 'build.py')
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def test_failed_build_retries_without_reusing_or_erasing_failure(tmp_path, monkeypatch):
    module = load()
    monkeypatch.setattr(module, 'ROOT', tmp_path)
    actual_run = subprocess.run

    def missing_compiler(*args, **kwargs):
        raise FileNotFoundError('synthetic absent compiler')

    monkeypatch.setattr(module.subprocess, 'run', missing_compiler)
    with pytest.raises(FileNotFoundError):
        module.build()
    failed, = (tmp_path / 'source/build').iterdir()
    assert not (failed / 'build.json').exists()
    monkeypatch.setattr(module.subprocess, 'run', actual_run)
    built = module.build()
    assert built.is_file() and built.parent != failed and failed.is_dir()
    proof = module.json.loads((built.parent / 'build.json').read_text())
    assert proof['ledger_bytes'] == {'retained': 6144, 'history': 1536}
    assert module.build() == built
    built.write_bytes(b'changed module')
    with pytest.raises(ValueError, match='changed'):
        module.build()


def test_nonzero_build_status_is_preserved_and_fresh_retry_succeeds(tmp_path, monkeypatch):
    module = load()
    monkeypatch.setattr(module, 'ROOT', tmp_path)
    actual_run = subprocess.run
    def rejected(command, **unused):
        return subprocess.CompletedProcess(command, 23, b'compiler stdout', b'compiler stderr')
    monkeypatch.setattr(module.subprocess, 'run', rejected)
    with pytest.raises(RuntimeError, match='rc=23'):
        module.build()
    failed, = (tmp_path / 'source/build').iterdir()
    row = module.json.loads((failed / '0.json').read_text())
    assert row['returncode'] == 23 and row['command'][0] == 'aarch64-linux-gnu-gcc'
    assert (failed / '0.stderr').read_bytes() == b'compiler stderr'
    assert (failed / 'transport.c').read_bytes() == (HERE / 'transport.c').read_bytes()
    monkeypatch.setattr(module.subprocess, 'run', actual_run)
    assert module.build().parent != failed


def test_actual_transport_ownership_and_reserved_failure_capacity(tmp_path):
    binary = tmp_path / 'transport-test'
    subprocess.run(['cc', '-O2', '-Wall', '-Wextra', '-Werror', '-pthread',
                    '-fsanitize=address,undefined', '-fno-omit-frame-pointer',
                    str(HERE / 'test_transport.c'), '-o', str(binary)], check=True,
                   capture_output=True, text=True)
    result = subprocess.run([str(binary)], capture_output=True, text=True, timeout=10)
    assert result.returncode == 0, result.stderr
    assert 'reserved_failure_slot=1' in result.stdout
