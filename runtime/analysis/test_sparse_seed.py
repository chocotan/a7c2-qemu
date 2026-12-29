"""Host-only lossless sparse-seed tests; no block device or VM."""
import hashlib
import json
import os
from pathlib import Path
import struct
import subprocess

import pytest

import sparse_seed
import sd_transport as sd


@pytest.fixture(autouse=True)
def isolated_cache(tmp_path, monkeypatch):
    monkeypatch.setattr(sparse_seed, '_cache_base', lambda: tmp_path / 'cache')


def file_sha(path):
    with Path(path).open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


@pytest.mark.parametrize('size', [1024**3, 4 * 1024**3])
def test_seed_preserves_nonzero_boundaries_and_full_sha(tmp_path, size):
    source = tmp_path / f'source-{size}.img'
    with source.open('xb') as stream:
        stream.truncate(size)
    values = {0: 1, 4095: 2, 4096: 3, 4 * 1024**2: 4,
              size - 4096: 5, size - 1: 6}
    with source.open('r+b') as stream:
        for offset, value in values.items():
            stream.seek(offset)
            stream.write(bytes([value]))
    expected = file_sha(source)
    result = sparse_seed.build(source, tmp_path / f'seed-{size}')
    assert result['bytes'] == size and result['sha256'] == result['source_sha256'] == expected
    assert result['data_bytes'] <= 5 * 4096
    assert result['data_bytes'] < 1024**2
    manifest = json.loads((tmp_path / f'seed-{size}/manifest.json').read_text())
    assert manifest == result and manifest['representation_only'] is True
    for row in result['chunks']:
        raw = (tmp_path / f'seed-{size}' / row['file']).read_bytes()
        assert len(raw) == row['length'] and hashlib.sha256(raw).hexdigest() == row['sha256']
        assert row['offset'] % 4096 == row['length'] % 4096 == 0
    for offset, value in values.items():
        row = next(row for row in result['chunks'] if row['offset'] <= offset < row['offset'] + row['length'])
        raw = (tmp_path / f'seed-{size}' / row['file']).read_bytes()
        assert raw[offset - row['offset']] == value
    lines = (tmp_path / f'seed-{size}/chunks.txt').read_text().splitlines()
    assert len(lines) == len(result['chunks'])
    # Fast SEEK_DATA path (verify_sha=False) must emit the exact same nonzero boundaries.
    fast = sparse_seed.build(source, tmp_path / f'seed-fast-{size}', verify_sha=False)
    assert fast['bytes'] == size and fast['sha_verified'] is False
    assert [(r['offset'], r['length']) for r in fast['chunks']] == [
        (r['offset'], r['length']) for r in result['chunks']]


def test_seed_rejects_wrong_size_and_symlink_without_overwrite(tmp_path):
    source = tmp_path/'source.img'
    with source.open('xb') as stream:
        stream.truncate(sparse_seed.TOTAL-4096)
    with pytest.raises(ValueError, match='1 GiB or 4 GiB'):
        sparse_seed.build(source, tmp_path/'wrong-size')
    assert (tmp_path/'wrong-size').exists()  # Preserve the rejected partial output.
    with source.open('ab') as stream:
        stream.truncate(sparse_seed.TOTAL)
    link = tmp_path/'linked.img'
    link.symlink_to(source)
    with pytest.raises((ValueError, OSError)):
        sparse_seed.build(link, tmp_path/'linked')
    with pytest.raises(ValueError, match='fresh'):
        sparse_seed.build(source, tmp_path/'wrong-size')


def test_fat32_fsinfo_normalized_without_modifying_source(tmp_path, monkeypatch):
    size = 64 * 1024 * 1024
    source = tmp_path / 'source.fat'
    with source.open('xb') as stream:
        stream.truncate(size)
    subprocess.run(['mkfs.fat', '-F', '32', '-s', '1', '-S', '512', str(source)],
                   check=True, capture_output=True)
    with source.open('rb') as stream:
        boot = stream.read(512)
    info = int.from_bytes(boot[48:50], 'little')
    backup = int.from_bytes(boot[50:52], 'little')
    sectors = (info, backup + info)
    with source.open('r+b') as stream:
        for sec in sectors:
            stream.seek(sec * 512 + 488)
            stream.write(struct.pack('<II', 0x1234, 2))
    original_sha = file_sha(source)
    monkeypatch.setattr(sparse_seed, 'VALID_TOTALS', (size,))
    result = sparse_seed.build(source, tmp_path / 'seed')
    assert file_sha(source) == original_sha
    assert result['fsinfo_normalization']['changed'] is True
    assert result['fsinfo_normalization']['sectors'] == list(sectors)
    assert result['fsinfo_normalization']['before'] == {
        str(sec): [0x1234, 2] for sec in sectors}
    assert result['source_sha256'] == original_sha
    assert result['sha256'] != original_sha and result['representation_only'] is False
    with source.open('rb') as stream:
        overrides, _ = sd.fat32_fsinfo_overrides(stream.fileno(), size)
        assert sd.digest_pair_fd(stream.fileno(), overrides) == (original_sha, result['sha256'])
    rebuilt = tmp_path / 'rebuilt.fat'
    with rebuilt.open('xb') as stream:
        stream.truncate(size)
    with rebuilt.open('r+b') as stream:
        for row in result['chunks']:
            stream.seek(row['offset'])
            stream.write((tmp_path / 'seed' / row['file']).read_bytes())
    assert file_sha(rebuilt) == result['sha256']
    checked = subprocess.run(['fsck.fat', '-n', str(rebuilt)], capture_output=True, text=True)
    assert checked.returncode == 0, checked.stdout + checked.stderr
    with rebuilt.open('rb') as stream:
        for sec in sectors:
            stream.seek(sec * 512 + 488)
            assert stream.read(8) == b'\xff' * 8
    fast = sparse_seed.build(source, tmp_path / 'seed-fast', verify_sha=False)
    assert fast['source_sha256'] is fast['sha256'] is None
    assert not fast['representation_only']
    assert [(row['offset'], row['length']) for row in fast['chunks']] == [
        (row['offset'], row['length']) for row in result['chunks']]
    for row in fast['chunks']:
        assert (tmp_path / 'seed-fast' / row['file']).read_bytes() == (tmp_path / 'seed' / row['file']).read_bytes()
    unchanged = sparse_seed.build(rebuilt, tmp_path / 'unchanged')
    assert unchanged['representation_only'] and not unchanged['fsinfo_normalization']['changed']
    assert unchanged['source_sha256'] == unchanged['sha256'] == result['sha256']


@pytest.mark.parametrize('gib,options', [
    (1, []), (4, []), (1, ['-g', '255/63']), (4, ['-g', '255/63']), (4, ['-a', '-s', '64'])])
def test_mkfs_alignment_and_allocation_without_fsinfo_refresh(tmp_path, gib, options):
    size = gib * 1024**3
    source = tmp_path / 'source.img'
    with source.open('xb') as stream:
        stream.truncate(size)
    subprocess.run(['mkfs.fat', '-F', '32', *options, str(source)], check=True)
    with source.open('rb') as stream:
        boot = stream.read(512)
        original = stream.read(7 * 512)
    bps, spc, reserved, fats = struct.unpack_from('<HBHB', boot, 11)
    sectors, fat_length = struct.unpack_from('<II', boot, 32)
    tail = size // bps - sectors
    assert (tail == 0 if '-a' in options else 0 < tail < 64)
    if tail:
        with source.open('r+b') as stream:
            stream.seek(size - 4)
            stream.write(b'TAIL')
    packed = tmp_path / 'packed'
    result = sparse_seed.build(source, packed, verify_sha=False)
    assert result['fsinfo_normalization']['tail_sectors'] == tail
    assert not result['representation_only']
    rebuilt = tmp_path / 'working.img'
    with rebuilt.open('x+b') as stream:
        stream.truncate(size)
        for row in result['chunks']:
            stream.seek(row['offset'])
            stream.write((packed / row['file']).read_bytes())
        stream.seek(0)
        expected = bytearray(boot + original)
        for sector in (1, 7):
            expected[sector * bps + 488:sector * bps + 496] = b'\xff' * 8
        assert stream.read(len(expected)) == expected
        if tail:
            stream.seek(size - 4)
            assert stream.read() == b'TAIL'
        # Allocate a one-byte file in cluster 3 without updating the free count.
        assert struct.unpack_from('<I', boot, 44)[0] == 2
        for index in range(fats):
            stream.seek((reserved + index * fat_length) * bps + 3 * 4)
            stream.write(struct.pack('<I', 0x0fffffff))
        data = (reserved + fats * fat_length) * bps
        stream.seek(data)
        stream.write(struct.pack('<11sB14xHI', b'CHECK   TXT', 0x20, 3, 1))
        stream.seek(data + spc * bps)
        stream.write(b'x')
    subprocess.run(['fsck.fat', '-n', str(rebuilt)], check=True)
    with source.open('rb') as stream:
        assert stream.read(8 * 512) == boot + original


def test_fat32_bounds_and_cache_invalidation(tmp_path, monkeypatch):
    size = 64 * 1024**2
    monkeypatch.setattr(sparse_seed, 'VALID_TOTALS', (size,))
    source = tmp_path / 'source.img'
    with source.open('xb') as stream:
        stream.truncate(size)
    subprocess.run(['mkfs.fat', '-F', '32', '-s', '1', str(source)], check=True)
    with source.open('r+b', buffering=0) as stream:
        fd = stream.fileno()
        boot = stream.read(512)
        assert sd.fat32_fsinfo_overrides(fd, size + 512) == ({}, None)
        for offset, fmt, value in [(13, 'B', 3), (13, 'B', 8), (28, 'I', 1),
                                   (32, 'I', size // 512 + 1), (32, 'I', size // 512 - 64),
                                   (36, 'I', 1), (36, 'I', size // 512), (44, 'I', size // 512),
                                   (48, 'H', 0), (48, 'H', 32), (50, 'H', 1), (50, 'H', 31)]:
            bad = bytearray(boot)
            struct.pack_into('<' + fmt, bad, offset, value)
            for sector in (0, 6):
                os.pwrite(fd, bad, sector * 512)
            assert sd.fat32_fsinfo_overrides(fd, size) == ({}, None), (offset, value)
        for sector in (0, 6):
            os.pwrite(fd, boot, sector * 512)
        for sector in (1, 7):
            os.pwrite(fd, b'BAD!', sector * 512)
            assert sd.fat32_fsinfo_overrides(fd, size) == ({}, None)
            os.pwrite(fd, b'RRaA', sector * 512)
    first = sparse_seed.build(source, tmp_path / 'first', verify_sha=False)
    assert not first['representation_only']
    cache = tmp_path / 'cache/sd-seed-noshacache'
    stamp = json.loads((cache / 'stamp.json').read_text())
    stamp['fsinfo_normalization'] = 1
    (cache / 'stamp.json').write_text(json.dumps(stamp))
    (cache / 'manifest.json').write_text(json.dumps(dict(first, representation_only=True)))
    assert sparse_seed.build(source, tmp_path / 'second', verify_sha=False) == first
    before = source.stat()
    with source.open('r+b') as stream:
        for sector in (1, 7):
            stream.seek(sector * 512 + 488)
            stream.write(b'\xff' * 8)
    os.utime(source, ns=(before.st_atime_ns, before.st_mtime_ns))
    refreshed = sparse_seed.build(source, tmp_path / 'third', verify_sha=False)
    assert refreshed['representation_only'] and not refreshed['fsinfo_normalization']['changed']
