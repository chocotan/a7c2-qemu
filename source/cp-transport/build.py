#!/usr/bin/env python3
"""Build the original 2.01 kernel ABI transport in a source-keyed private directory."""
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
NAMES = ('transport.c', 'descriptor.S', 'build.py')


def sha(path):
    with path.open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


def build():
    sources = {name: sha(HERE / name) for name in NAMES}
    key = hashlib.sha256(json.dumps(sources, sort_keys=True).encode()).hexdigest()[:20]
    parent = ROOT / 'source/build'
    base = parent / ('cp-transport-' + key)
    attempts = [base, *sorted(parent.glob(base.name + '-attempt-*'))]
    for output in attempts:
        receipt = output / 'build.json'
        if not receipt.is_file():
            continue  # Preserve incomplete attempts; never treat them as a successful cache.
        module = output / 'sony_virtual_cp_transport.ko'
        proof = json.loads(receipt.read_text())
        if output.is_symlink() or receipt.is_symlink() or module.is_symlink() or proof['sources'] != sources or proof['module_sha256'] != sha(module):
            raise ValueError('Transport source-keyed build changed')
        if any((output/name).is_symlink() or sha(output/name)!=digest for name,digest in sources.items()):
            raise ValueError('Frozen transport build sources changed')
        return module
    parent.mkdir(mode=0o700, parents=True, exist_ok=True)
    if base.exists():
        output = Path(tempfile.mkdtemp(prefix=base.name + '-attempt-', dir=parent))
    else:
        output = base
        output.mkdir(mode=0o700)
    module = output / 'sony_virtual_cp_transport.ko'
    receipt = output / 'build.json'
    temporary = output / 'tmp'
    temporary.mkdir(mode=0o700)
    environment = dict(os.environ, TMPDIR=str(temporary))
    for name, digest in sources.items():
        shutil.copyfile(HERE/name, output/name)
        if sha(output/name) != digest:
            raise ValueError('Transport source snapshot readback differs')
    flags = ['-O2', '-Wall', '-Wextra', '-Werror', '-ffreestanding', '-fno-builtin',
             '-fno-stack-protector', '-fno-pic', '-fno-pie', '-fno-asynchronous-unwind-tables',
             '-fno-unwind-tables', '-fno-ident', '-mgeneral-regs-only', '-mno-outline-atomics',
             '-mbranch-protection=none', '-mcmodel=large', '-mpc-relative-literal-loads']
    commands = [
        ['aarch64-linux-gnu-gcc', *flags, '-c', str(output / 'transport.c'), '-o', str(output / 'transport.o')],
        ['aarch64-linux-gnu-gcc', '-c', str(output / 'descriptor.S'), '-o', str(output / 'descriptor.o')],
        ['aarch64-linux-gnu-ld', '-r', '-o', str(module), str(output / 'transport.o'), str(output / 'descriptor.o')],
    ]
    results = []
    for index, command in enumerate(commands):
        try:
            completed = subprocess.run(command, env=environment, capture_output=True)
        except OSError as error:
            row=dict(command=command,returncode=None,error=repr(error))
            (output/f'{index}.json').write_text(json.dumps(row,indent=2)+'\n')
            raise
        (output / f'{index}.stdout').write_bytes(completed.stdout)
        (output / f'{index}.stderr').write_bytes(completed.stderr)
        row=dict(command=command,returncode=completed.returncode)
        row_path=output/f'{index}.json';row_path.write_text(json.dumps(row,indent=2)+'\n')
        if json.loads(row_path.read_text())!=row:
            raise ValueError('Build command return-code readback differs')
        results.append(row)
        if completed.returncode:
            raise RuntimeError(f'Transport build failed rc={completed.returncode}; preserve {output}')
    symbols = subprocess.check_output(['aarch64-linux-gnu-nm', '-u', str(module)], text=True, env=environment)
    (output / 'undefined-symbols.txt').write_text(symbols)
    expected = {'osal_reg_public', 'osal_free_msg', 'osal_get_msg_src', 'printk',
                '_raw_spin_lock_irqsave', '_raw_spin_unlock_irqrestore'}
    if {line.split()[-1] for line in symbols.splitlines()} != expected:
        raise ValueError('Unexpected kernel ABI imports')
    entities = subprocess.check_output(['aarch64-linux-gnu-nm', '-S', str(module)], text=True, env=environment)
    (output / 'module-symbols.txt').write_text(entities)
    sizes = {row[-1]: int(row[1], 16) for line in entities.splitlines()
             if len(row := line.split()) == 4 and row[-1] in ('retained', 'history')}
    if sizes.get('retained', 0) != 256 * 24 or sizes.get('history', 0) != 16 * 96:
        raise ValueError('Production ownership ledger or opaque snapshots were optimized out')
    if {name: sha(HERE / name) for name in NAMES} != sources:
        raise ValueError('Transport source changed during build')
    raw = (json.dumps(dict(sources=sources, module_sha256=sha(module), results=results,
                           kernel='4.9.337-scel+', ledger_bytes=sizes, original_CP_executed=False), indent=2) + '\n').encode()
    with receipt.open('xb') as stream:
        stream.write(raw)
        stream.flush()
        os.fsync(stream.fileno())
    if receipt.read_bytes() != raw or sha(module) != json.loads(raw)['module_sha256']:
        raise ValueError('Transport build readback differs')
    return module


if __name__ == '__main__':
    print(build())
