"""Fixed guest helper -> reserved RAM -> QMP -> checked atomic SD/card.img.

The owner MUST freeze/flush original Fsys and serialize the VM/export lifecycle.
Callbacks are trusted adapters: serial_command(str)->bytes, qmp(dict)->dict.
No callback command, guest path, physical address or shell text is user supplied.
"""
from contextlib import contextmanager
import fcntl
import hashlib
import json
import os
from pathlib import Path
import re
import stat
import subprocess
import uuid

CAP = 0x400000
PHYS = 0x41E600000
RESERVE = 1024 * 1024
FREE_SPACE_FLOOR = 64 * 1024**3
MARKER = re.compile(
    rb'SD_EXPORT_READY offset=(0|[1-9][0-9]*) len=([1-9][0-9]*) total=([1-9][0-9]*) '
    rb'dev=(0|[1-9][0-9]*) inode=([1-9][0-9]*) '
    rb'mtime=(-?(?:0|[1-9][0-9]*)\.[0-9]{9}) ctime=(-?(?:0|[1-9][0-9]*)\.[0-9]{9}) '
    rb'fnv64=([0-9a-f]{16}) rc=0')


def fnv64(data):
    value = 14695981039346656037
    for byte in data:
        value = ((value ^ byte) * 1099511628211) & 0xffffffffffffffff
    return f'{value:016x}'


def identity(s):
    return s.st_dev, s.st_ino, s.st_size, s.st_mtime_ns, s.st_ctime_ns


@contextmanager
def directory(path):
    path = Path(path).absolute()
    if '..' in path.parts:
        raise ValueError('parent traversal refused')
    fd = os.open('/', os.O_RDONLY | os.O_DIRECTORY)
    try:
        for part in path.parts[1:]:
            child = os.open(part, os.O_RDONLY | os.O_DIRECTORY | os.O_NOFOLLOW, dir_fd=fd)
            os.close(fd)
            fd = child
        if os.fstat(fd).st_uid != os.geteuid():
            raise ValueError('run/SD must be owned by this user')
        if os.fstat(fd).st_mode & 0o022:
            raise ValueError('run/SD must not be writable by group/others')
        yield fd
    finally:
        os.close(fd)


def regular(parent, name, flags=os.O_RDONLY):
    fd = os.open(name, flags | os.O_NOFOLLOW | os.O_NONBLOCK | os.O_CLOEXEC, 0o600, dir_fd=parent)
    if not stat.S_ISREG(os.fstat(fd).st_mode) or os.fstat(fd).st_uid != os.geteuid():
        os.close(fd)
        raise ValueError(f'{name}: owned regular file required')
    return fd


@contextmanager
def card_source(path):
    path=Path(path).absolute()
    with directory(path.parent) as parent:
        fd=regular(parent,path.name)
        try:
            before=os.fstat(fd)
            if not 0x400000<=before.st_size<=0x100000000 or before.st_size%4096:
                raise ValueError('Virtual SD must be a 4096-byte aligned 4 MiB..4 GiB regular image')
            yield fd
            if identity(before)!=identity(os.fstat(fd)):raise ValueError('Virtual SD source changed while reading')
        finally:os.close(fd)


def write_file(parent, name, data):
    fd = regular(parent, name, os.O_WRONLY | os.O_CREAT | os.O_EXCL)
    with os.fdopen(fd, 'wb') as stream:
        stream.write(data)
        stream.flush()
        os.fsync(stream.fileno())


def validate_capture_export_proof(result):
    """Reject incomplete raw-card exports without modifying any evidence."""
    if type(result) is not dict:
        raise ValueError('capture export must be an object')
    sequence = result.get('sequence')
    q, life = result.get('quiesce'), result.get('flush_lifecycle')
    if (type(sequence) is not int or not 0 < sequence < 2**64 or
            result.get('ok') is not True or result.get('card_published') is not True or
            result.get('expected_total') != 1024**3 or type(result.get('fsck_rc')) is not int or result['fsck_rc'] != 0 or
            not isinstance(result.get('sha256'), str) or not re.fullmatch('[0-9a-f]{64}', result['sha256']) or
            not isinstance(result.get('evidence'), str) or not re.fullmatch('export-[0-9a-f]{32}', result['evidence']) or
            type(q) is not dict or q.get('owner_stopped') is not True or
            type(q.get('original_Fsys_FlushVolume_rc')) is not int or q['original_Fsys_FlushVolume_rc'] != 0 or
            type(q.get('sequence')) is not int or q['sequence'] != sequence or
            type(q.get('pid')) is not int or q['pid'] <= 1 or type(q.get('drive')) is not int or
            not 65 <= q['drive'] <= 90 or type(life) is not dict or life.get('ok') is not True or
            life.get('resumed') is not True or life.get('status') != 'resumed' or
            type(life.get('sequence')) is not int or life['sequence'] != sequence or
            type(life.get('pid')) is not int or life['pid'] != q['pid']):
        raise ValueError('incomplete raw-card Fsys export proof')
    chunks = result.get('chunks')
    if type(chunks) is not list or not chunks or len(chunks) > 256:
        raise ValueError('incomplete raw-card window coverage')
    offset = 0
    for chunk in chunks:
        if (type(chunk) is not dict or type(chunk.get('offset')) is not int or chunk['offset'] != offset or
                type(chunk.get('len')) is not int or not 0 < chunk['len'] <= CAP or
                chunk.get('qmp') != {'return': {}} or
                not isinstance(chunk.get('guest_fnv64'), str) or
                not re.fullmatch('[0-9a-f]{16}', chunk['guest_fnv64']) or
                chunk.get('actual_fnv64') != chunk['guest_fnv64']):
            raise ValueError('incomplete raw-card window coverage')
        offset += chunk['len']
    if offset != 1024**3:
        raise ValueError('incomplete raw-card window coverage')


def write_capture_export_proof(parent, result):
    """Persist a raw-card capture export only after the original Fsys owner resumes."""
    validate_capture_export_proof(result)
    sequence = result['sequence']
    raw = (json.dumps(result, sort_keys=True, allow_nan=False) + '\n').encode()
    name = f'capture-export-{sequence:020d}.json'
    write_file(parent, name, raw)
    fd = regular(parent, name)
    try:
        if os.read(fd, len(raw)+1) != raw:
            raise ValueError('capture export proof readback differs')
    finally:
        os.close(fd)
    os.fsync(parent)
    return name


def report(parent, result):
    try:
        fd = regular(parent, 'export.json')
    except FileNotFoundError:
        pass
    else:
        os.close(fd)
    name = f'.export-{uuid.uuid4().hex}.tmp'
    write_file(parent, name, (json.dumps(result, sort_keys=True) + '\n').encode())
    os.replace(name, 'export.json', src_dir_fd=parent, dst_dir_fd=parent)
    os.fsync(parent)


def apply_overrides(raw, base, overrides):
    """Apply small byte overrides to a read chunk without touching the source."""
    if not overrides:
        return raw
    stop = base + len(raw)
    overlaps = [(offset, patch) for offset, patch in overrides.items()
                if offset < stop and offset + len(patch) > base]
    if not overlaps:
        return raw
    data = bytearray(raw)
    for offset, patch in overlaps:
        start, end = max(base, offset), min(stop, offset + len(patch))
        data[start - base:end - base] = patch[start - offset:end - offset]
    return bytes(data)


def fat32_fsinfo_overrides(fd, total):
    """Normalize valid FAT32 FSInfo hint fields to unknown in a derived copy.

    Sony's PrFILE2 Fsys_FlushVolume writes data/FAT without refreshing FSInfo,
    so a concrete initial free count fails read-only fsck after a write. The
    source descriptor is only read; overrides target the primary and backup
    FSInfo sectors of a superfloppy FAT32 volume.
    """
    if type(total) is not int or total < 512 * 512 or total % 512 or os.fstat(fd).st_size != total:
        return {}, None
    boot = os.pread(fd, 512, 0)
    if len(boot) != 512 or boot[510:512] != b'\x55\xaa':
        return {}, None
    sector = int.from_bytes(boot[11:13], 'little')
    spc = boot[13]
    reserved = int.from_bytes(boot[14:16], 'little')
    fats = boot[16]
    root_entries = int.from_bytes(boot[17:19], 'little')
    total16 = int.from_bytes(boot[19:21], 'little')
    fat16 = int.from_bytes(boot[22:24], 'little')
    hidden = int.from_bytes(boot[28:32], 'little')
    total32 = int.from_bytes(boot[32:36], 'little')
    fat32 = int.from_bytes(boot[36:40], 'little')
    root_cluster = int.from_bytes(boot[44:48], 'little')
    info_sector = int.from_bytes(boot[48:50], 'little')
    backup_sector = int.from_bytes(boot[50:52], 'little')
    # Allow mkfs.fat alignment slack without relying on legacy CHS fields.
    image_sectors = total // 512
    if not 0 <= image_sectors - total32 < 64:
        return {}, None
    if (sector != 512 or spc == 0 or spc & (spc - 1) or hidden != 0 or
            fats not in (1, 2) or root_entries != 0 or total16 != 0 or
            fat16 != 0 or boot[42:44] != b'\0\0' or not 0 < info_sector < reserved):
        return {}, None
    clusters = (total32 - reserved - fats * fat32) // spc
    if (not 65525 <= clusters <= 0x0fffffee or fat32 * sector // 4 < clusters + 2 or
            not 2 <= root_cluster < clusters + 2):
        return {}, None
    sectors = [info_sector]
    if backup_sector not in (0, 0xffff):
        if backup_sector == info_sector or backup_sector + info_sector >= reserved:
            return {}, None
        backup = os.pread(fd, sector, backup_sector * sector)
        if backup[11:52] != boot[11:52] or backup[510:512] != b'\x55\xaa':
            return {}, None
        sectors.append(backup_sector + info_sector)
    overrides, before = {}, {}
    for sec in sectors:
        offset = sec * 512
        fsi = os.pread(fd, 512, offset)
        if (len(fsi) != 512 or fsi[0:4] != b'RRaA' or fsi[484:488] != b'rrAa' or
                fsi[508:512] != b'\x00\x00\x55\xaa'):
            return {}, None
        free = int.from_bytes(fsi[488:492], 'little')
        nxt = int.from_bytes(fsi[492:496], 'little')
        before[str(sec)] = [free, nxt]
        if free != 0xffffffff or nxt != 0xffffffff:
            overrides[offset + 488] = b'\xff' * 8
    return overrides, {'sectors': sectors, 'before': before, 'volume_sectors': total32,
                       'tail_sectors': image_sectors - total32, 'changed': bool(overrides)}


def digest_fd(fd, overrides=None):
    return digest_pair_fd(fd, overrides)[1]


def digest_pair_fd(fd, overrides):
    """Return source and delivered SHA-256 from the same read pass."""
    before = os.fstat(fd)
    source = hashlib.sha256() if overrides else None
    sha = hashlib.sha256()
    os.lseek(fd, 0, os.SEEK_SET)
    offset = 0
    while True:
        block = os.read(fd, CAP)
        if not block:
            break
        if source is not None:
            source.update(block)
        block = apply_overrides(block, offset, overrides)
        sha.update(block)
        offset += len(block)
    if identity(before) != identity(os.fstat(fd)):
        raise ValueError('host image changed while hashing')
    delivered = sha.hexdigest()
    return (source.hexdigest() if source is not None else delivered), delivered


def check_space(parent, needed):
    info = os.fstatvfs(parent)
    if (type(info.f_bavail) is not int or type(info.f_frsize) is not int or
            info.f_bavail < 0 or info.f_frsize <= 0):
        raise ValueError('cannot determine free space')
    available = info.f_bavail * info.f_frsize
    if available < needed:
        raise ValueError(f'insufficient free space: available={available} required={needed}')


def required_export_space(total, offset=0):
    """Candidate plus retained QMP chunks, with the large-write safety floor."""
    floor = FREE_SPACE_FLOOR if total >= 1024**3 else 0
    return (total-offset) * 2 + CAP + RESERVE + floor


def export_card(run_dir, expected_total, *, serial_command, qmp, expected_old_sha256=None,quiesce=None,sparse=False):
    """Return export.json content; ok only after fsck and atomic publication.

    run_dir must already exist and be owned; SD is created mode 0700 if absent.
    All cooperating writers must honor SD/.export.lock. Failed evidence stays in
    SD/export-<id>; an unsafe report path is refused rather than followed.
    """
    result = {'ok': False, 'error': 'export interrupted', 'chunks': [], 'sha256': None,
              'expected_total': expected_total if type(expected_total) is int else None,
              'expected_old_sha256': expected_old_sha256 if isinstance(expected_old_sha256, str) else None,
              'quiesce': 'required_from_caller'}
    try:
        with directory(run_dir) as run:
            try:
                os.mkdir('SD', 0o700, dir_fd=run)
            except FileExistsError:
                pass
            # Open relative to the pinned run, without following an SD symlink.
            parent = os.open('SD', os.O_RDONLY | os.O_DIRECTORY | os.O_NOFOLLOW, dir_fd=run)
            try:
                s = os.fstat(parent)
                if s.st_uid != os.geteuid() or s.st_mode & 0o022:
                    raise ValueError('SD must be owned and not group/other writable')
                lock = regular(parent, '.export.lock', os.O_RDWR | os.O_CREAT)
                try:
                    fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
                    _export_locked(parent, expected_total, serial_command, qmp,
                                   expected_old_sha256, result,quiesce,sparse)
                finally:
                    os.close(lock)
            finally:
                os.close(parent)
    except Exception as error:
        result.update(ok=False, error=f'{type(error).__name__}: {error}')
    return result


def _export_locked(parent, total, serial_command, qmp, expected_old, result,quiesce=None,sparse=False):
    # Invalidate old success before checking inputs or calling guest/QMP.
    report(parent, result)
    evidence = candidate = old = None
    try:
        if type(total) is not int or total < 512 or total > (1 << 63)-1 or total % 512:
            raise ValueError('expected_total must be a positive sector-aligned int64')
        if expected_old is not None and not re.fullmatch('[0-9a-f]{64}', expected_old):
            raise ValueError('expected_old_sha256 must be lowercase SHA256')
        try:
            old = regular(parent, 'card.img')
        except FileNotFoundError:
            if expected_old is not None:
                raise ValueError('expected old card missing')
        else:
            if expected_old is None or digest_fd(old) != expected_old:
                raise ValueError('unknown old card: refusing overwrite')
            old_identity = identity(os.fstat(old))
        check_space(parent, required_export_space(total))
        if quiesce is not None:result['quiesce']=quiesce()
        name = 'export-' + uuid.uuid4().hex
        os.mkdir(name, 0o700, dir_fd=parent)
        result['evidence'] = name
        evidence = os.open(name, os.O_RDONLY | os.O_DIRECTORY | os.O_NOFOLLOW, dir_fd=parent)
        candidate = regular(evidence, 'candidate.img', os.O_RDWR | os.O_CREAT | os.O_EXCL)
        os.ftruncate(candidate,total)
        stamp = None
        first_hash = None
        sequence = 0

        def guest(offset, length):
            nonlocal stamp, sequence
            command = f'/simulation/sd-window-export {offset} {length} {total}'
            raw = serial_command(command)
            if not isinstance(raw, bytes) or len(raw) > RESERVE:
                raise ValueError('serial callback must return bounded bytes')
            sequence += 1
            write_file(evidence, f'serial-{sequence:04d}.txt', raw)
            lines = raw.replace(b'\r\n', b'\n').split(b'\n')
            matches = [MARKER.fullmatch(line) for line in lines if line.startswith(b'SD_EXPORT_READY')]
            if len(matches) != 1 or matches[0] is None or any(b'SD_EXPORT_ERROR' in line for line in lines):
                raise ValueError('missing/invalid/duplicate guest READY')
            values = matches[0].groups()
            if tuple(map(int, values[:3])) != (offset, length, total):
                raise ValueError('guest offset/length/total mismatch')
            current = [v.decode('ascii') for v in values[2:7]]
            if stamp is not None and current != stamp:
                raise ValueError('guest identity changed: still writing or replaced')
            stamp = current
            result['guest_identity'] = current
            return values[7].decode('ascii')

        def extent_map(name):
            from sd_sparse import parse_map
            raw=serial_command('/simulation/sd-sparse map')
            if type(raw) is not bytes or len(raw)>RESERVE:
                raise ValueError('Sparse map callback must return bounded bytes')
            write_file(evidence,name,raw)
            return parse_map(raw,total)

        mapped=None
        if sparse:
            if sparse is not True:
                raise ValueError('Sparse export flag must be bool')
            mapped=extent_map('sparse-before.txt')
            result['sparse_map']=mapped
            expected=guest(0,min(CAP,total))
            if result['guest_identity']!=mapped['identity']:
                raise ValueError('Sparse map and window identity differ')
            first_hash=expected
            windows=mapped['ranges']
        else:
            windows=((offset,min(CAP,total-offset)) for offset in range(0,total,CAP))
        for offset,length in windows:
            check_space(parent, required_export_space(total, offset))
            expected_fnv = guest(offset, length)
            if first_hash is None:
                first_hash = expected_fnv
            chunk_name = f'chunk-{offset:016x}.bin'
            chunk = regular(evidence, chunk_name, os.O_RDWR | os.O_CREAT | os.O_EXCL)
            try:
                args = {'execute': 'pmemsave', 'arguments': {'val': PHYS, 'size': length,
                        'filename': f'/proc/{os.getpid()}/fd/{chunk}'}}
                response = qmp(args)
                result['chunks'].append({'offset': offset, 'len': length, 'guest_fnv64': expected_fnv,
                                         'qmp': response, 'file': chunk_name})
                if not isinstance(response, dict) or response != {'return': {}}:
                    raise ValueError('QMP pmemsave failed')
                os.fsync(chunk)
                before = os.fstat(chunk)
                if before.st_size != length:
                    raise ValueError('QMP chunk length mismatch')
                raw = os.pread(chunk, length+1, 0)
                actual = fnv64(raw)
                result['chunks'][-1]['actual_fnv64'] = actual
                if len(raw) != length or actual != expected_fnv:
                    raise ValueError('QMP chunk FNV mismatch')
                if guest(offset, length) != expected_fnv:
                    raise ValueError('guest bytes changed after QMP read')
                if identity(before) != identity(os.fstat(chunk)):
                    raise ValueError('QMP chunk changed during read')
                # Sparse holes are zero only because the guest kernel attested them.
                if os.pwrite(candidate,raw,offset)!=len(raw):
                    raise ValueError('Short candidate write')
            finally:
                os.close(chunk)
        os.fsync(candidate)
        if os.fstat(candidate).st_size != total:
            raise ValueError('assembled image size mismatch')
        result['sha256'] = digest_fd(candidate)
        # fsck receives a pinned read-only descriptor and has no repair option.
        readonly = regular(evidence, 'candidate.img')
        try:
            try:
                checked = subprocess.run(['fsck.fat', '-n', f'/proc/self/fd/{readonly}'],
                                         pass_fds=(readonly,), capture_output=True, timeout=60)
            except subprocess.TimeoutExpired as error:
                write_file(evidence, 'fsck.txt', (error.stdout or b'') + (error.stderr or b''))
                result['fsck_rc'] = None
                raise
        finally:
            os.close(readonly)
        write_file(evidence, 'fsck.txt', checked.stdout + checked.stderr)
        result['fsck_rc'] = checked.returncode
        if checked.returncode:
            raise ValueError('fsck.fat -n failed')
        if guest(0, min(CAP, total)) != first_hash:
            raise ValueError('guest bytes changed before publication')
        if mapped is not None and extent_map('sparse-after.txt')!=mapped:
            raise ValueError('Sparse map/identity changed before publication')
        if digest_fd(candidate) != result['sha256']:
            raise ValueError('candidate changed during fsck')
        if old is None:
            os.link('candidate.img', 'card.img', src_dir_fd=evidence, dst_dir_fd=parent,
                    follow_symlinks=False)
        else:
            named = os.stat('card.img', dir_fd=parent, follow_symlinks=False)
            if identity(named) != old_identity or identity(os.fstat(old)) != old_identity or digest_fd(old) != expected_old:
                raise ValueError('old card changed before publication')
            os.link('card.img', 'previous-card.img', src_dir_fd=parent, dst_dir_fd=evidence,
                    follow_symlinks=False)
            os.replace('candidate.img', 'card.img', src_dir_fd=evidence, dst_dir_fd=parent)
        result['card_published']=True
        os.fsync(parent)
        result.update(ok=True)
        del result['error']
    except Exception as error:
        result.update(ok=False, error=f'{type(error).__name__}: {error}')
    finally:
        if evidence is not None:
            try:
                os.fsync(evidence)
            except OSError as error:
                result.update(ok=False, error=f'evidence fsync: {error}')
        for fd in (candidate, old, evidence):
            if fd is not None:
                os.close(fd)
        pending=dict(result)
        if quiesce is not None and pending.get('ok'):
            pending.update(ok=False,export_data_ok=True,error='owner recovery pending')
        report(parent,pending)
