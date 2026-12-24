import ast
from contextlib import contextmanager
import hashlib
import inspect
import json
import os
from pathlib import Path
import stat
import subprocess

import pytest
import original_cold_boot as cold


def test_cold_audit_uses_verified_private_libc(tmp_path,monkeypatch):
    import sony_usb_device as usb
    private=tmp_path/'private';private.mkdir()
    payload=tmp_path/'payload';payload.mkdir()
    checked=[];calls=[];inputs=(private,{},[],'synthetic-receipt-sha')
    monkeypatch.setattr(usb,'verify_private_libraries',lambda value: checked.append(value))
    @contextmanager
    def sealed(value):
        assert value is inputs
        yield ['/proc/self/fd/40','/proc/self/fd/41','/proc/self/fd/42','/proc/self/fd/43'],(40,41,42,43)
    monkeypatch.setattr(usb,'sealed_link_libraries',sealed)
    def compile_audit(command,log,*,pass_fds,environment):
        calls.append((command,log,pass_fds,environment));(payload/'audit').write_bytes(b'synthetic audit')
    monkeypatch.setattr(cold,'_checked',compile_audit)
    audit=cold.build_audit(payload,tmp_path,inputs)
    assert checked==[inputs,inputs,inputs] and audit==payload/'audit'
    assert calls[0][3]['TMPDIR']=='/proc/self/fd/'+str(calls[0][2][4])
    assert '/proc/self/fd/40' in calls[0][0] and calls[0][2][:4]==(40,41,42,43) and len(calls[0][2])==5
    assert str(cold.ANALYSIS/'menu-root/lib/libc-2.25.so') not in calls[0][0]
    assert stat.S_IMODE(audit.stat().st_mode)==0o755


def test_cold_prepare_shares_one_private_input():
    tree=ast.parse(inspect.getsource(cold.prepare))
    calls=[node for node in ast.walk(tree) if isinstance(node,ast.Call)]
    selected=lambda name:[node for node in calls if isinstance(node.func,ast.Name) and node.func.id==name]
    assert len(selected('prepare_private_libraries'))==1
    audit,=selected('build_audit');observer,=selected('prepare_observer')
    assert isinstance(audit.args[2],ast.Name) and audit.args[2].id=='private_inputs'
    assert any(arg.arg=='private_inputs' and isinstance(arg.value,ast.Name) and arg.value.id=='private_inputs'
               for arg in observer.keywords)


def test_cold_audit_rejects_private_library_mutation(tmp_path,monkeypatch):
    private=tmp_path/'private';private.mkdir(mode=0o700)
    library=private/'lib';library.mkdir(mode=0o700);rows={};paths=[]
    for name in ('libc-2.25.so','libdl-2.25.so','libpthread-2.25.so','ld-2.25.so'):
        path=library/name;path.write_bytes(name.encode());path.chmod(0o600);paths.append(path)
        rows['lib/'+name]={'sha256':hashlib.sha256(name.encode()).hexdigest()}
    receipt={'schema':'a7c2-observer-private-libraries-v1','physical_compatible':False,
             'base_initramfs_sha256':'a'*64,'libraries':rows}
    proof=private/'library-inputs.json';proof.write_text(json.dumps(receipt));proof.chmod(0o600)
    inputs=(private,receipt,paths,hashlib.sha256(proof.read_bytes()).hexdigest())
    payload=tmp_path/'payload';payload.mkdir(mode=0o700)
    observed=[]
    def compile_audit(_command,_log,*,pass_fds,environment):
        assert len(pass_fds)==5 and environment['TMPDIR']=='/proc/self/fd/'+str(pass_fds[-1]);observed.extend(pass_fds)
        paths[0].write_bytes(b'changed');(payload/'audit').write_bytes(b'synthetic audit')
    monkeypatch.setattr(cold,'_checked',compile_audit)
    with pytest.raises(ValueError,match='private library changed'):
        cold.build_audit(payload,tmp_path,inputs)
    assert len(observed)==5
    for fd in observed:
        with pytest.raises(OSError):os.fstat(fd)


@pytest.mark.parametrize('damage',['none','missing-pivot','wrong-order','release-failed','marker-only'])
def test_original_handoff_chain_requires_every_ordered_stage(damage):
    rows=[b'PRODUCT_COLD_BEFORE_ORIGINAL_INIT',b'+ . /sbin/initrc/setup_rootfs',b'+ /sbin/pivot_root . /rootfs/initrd',b'+ exec busybox chroot . /bin/ash -c',b'COLD_RAM0_RELEASE original_rc=0 zero_prefix=1 bytes=512',b'PRODUCT_COLD_INIT2 parent=1',b'PRODUCT_COLD_BOOTIN pid=455']
    if damage=='missing-pivot':rows.pop(2)
    if damage=='wrong-order':rows[2],rows[3]=rows[3],rows[2]
    if damage=='release-failed':rows[4]=rows[4].replace(b'original_rc=0',b'original_rc=1')
    if damage=='marker-only':rows=rows[-1:]
    raw=b'\n'.join(rows)
    if damage=='none':assert cold.verify_chain_log(raw)['original_script_handoff_order_verified']
    else:
        with pytest.raises(ValueError):cold.verify_chain_log(raw)


def test_guest_environment_only_explicit_product_exports():
    selected=cold.guest_environment({'MENU_CRYPT_LIB':'1','MENU_KERNEL_SCRIPT':'/tmp/unreviewed','LD_PRELOAD':'/tmp/foreign.so','MENU_RM_FILE':'1'})
    assert selected['MENU_CRYPT_LIB']=='1' and selected['MENU_RM_FILE']=='1'
    assert 'MENU_KERNEL_SCRIPT' not in selected and 'LD_PRELOAD' not in selected
    with pytest.raises(ValueError):cold.guest_environment({'MENU_RM_FILE':'1;touch /bad'})


def test_ext2_original_scripts_preserved_and_helpers_read_back(tmp_path,monkeypatch):
    image=tmp_path/'ram0.ext2'
    with image.open('wb') as stream:stream.truncate(4*1024**2)
    subprocess.run(['mke2fs','-q','-t','ext2','-F',str(image)],check=True,capture_output=True)
    original=tmp_path/'init';original.write_bytes(b'#!/bin/sh\necho original\n');original.chmod(0o755)
    for command in ('mkdir /sbin','write '+cold.quote(original)+' /sbin/init'):
        subprocess.run(['debugfs','-w','-R',command,str(image)],check=True,capture_output=True)
    digest=hashlib.sha256(original.read_bytes()).hexdigest();monkeypatch.setattr(cold,'ORIGINAL_SCRIPTS',{'/sbin/init':digest})
    helper=tmp_path/'helper';helper.write_bytes(b'owned helper\n');helper.chmod(0o700)
    result=cold._patch(image,tmp_path,{'/qemu/helper':helper},[('/simulation','/qemu')])
    assert result['original_untouched_entries_verified'] and result['original_scripts']['/sbin/init']==digest
    assert cold._patch(image,tmp_path,{},[('/simulation','/qemu')])['original_untouched_entries_verified']
    with pytest.raises(ValueError,match='conflicts'):cold._patch(image,tmp_path,{},[('/simulation','/elsewhere')])
    with pytest.raises(ValueError,match='Refuse replacing'):cold._patch(image,tmp_path,{'/sbin/init':helper})
    monkeypatch.setattr(cold,'ORIGINAL_SCRIPTS',{'/sbin/init':'0'*64})
    with pytest.raises(ValueError,match='identity differs'):cold._patch(image,tmp_path,{})


def test_bootstrap_hands_mount_and_pivot_to_original_init():
    script=(cold.SOURCE/'bootstrap.sh').read_text()
    assert script.index('insmod /qemu/sony_persistent_flash.ko')<script.index('PRODUCT_COLD_BEFORE_ORIGINAL_INIT')
    assert script.rstrip().endswith('exec /bin/busybox sh -x /sbin/init')
    assert 'mount -t ext2' not in script and 'pivot_root' not in script
    wrapper=(cold.SOURCE/'bootin.sh').read_text()
    assert wrapper.index('sh /simulation/reset-runtime.sh')<wrapper.index('/simulation/ramfb-viewer')
    reset=cold.storage.runtime_reset_commands()
    assert any('/tmp/headless-osd-frame.bin ' in command for command in reset)
    assert any('/tmp/virtual-playback-frame.bin ' in command and '/tmp/virtual-playback-bg.bin ' in command for command in reset)
    assert not any('*' in command or 'Backup' in command for command in reset)
    for source in cold.SOURCE.glob('*.sh'):subprocess.run(['sh','-n',str(source)],check=True,capture_output=True)


@pytest.mark.parametrize('damage',['none','wrong-root','writable','duplicate','old-root','not-root'])
def test_mountinfo_requires_actual_original_readonly_root_and_released_ram0(damage):
    raw=b'17 0 253:135 / / ro,noatime - ext2 /dev/nflasha7 ro,sync\n26 17 253:143 / /usr ro - ext2 /dev/nflasha15 ro,sync\nUid:\t0\t0\t0\t0\nGid:\t0\t0\t0\t0\n'
    if damage=='wrong-root':raw=raw.replace(b'/dev/nflasha7 ',b'/dev/ram0 ')
    if damage=='writable':raw=raw.replace(b'ro,noatime',b'rw,noatime')
    if damage=='duplicate':raw+=raw.splitlines()[0]+b'\n'
    if damage=='old-root':raw+=b'27 17 1:0 / /initrd rw - ext2 /dev/ram0 rw\n'
    if damage=='not-root':raw=raw.replace(b'Uid:\t0',b'Uid:\t1')
    if damage=='none':assert cold.verify_root_observation(raw)['old_root_unmounted_verified']
    else:
        with pytest.raises(ValueError):cold.verify_root_observation(raw)


TOKEN='0123456789abcdef'
TOKEN_BYTES=TOKEN.encode()
BEGIN=b'PRODUCT_COLD_PROC_BEGIN\n'
MOUNTS=(BEGIN+b'17 0 253:135 / / ro,noatime - ext2 /dev/nflasha7 ro,sync\n'
        b'26 17 253:143 / /usr ro - ext2 /dev/nflasha15 ro,sync\n')
END=b'PRODUCT_COLD_PROC_END\n'
UID0=b'Uid:\t0\t0\t0\t0\t'+TOKEN_BYTES+b'\n'
GID0=b'Gid:\t0\t0\t0\t0\t'+TOKEN_BYTES+b'\n'
ROOT_PROBE=MOUNTS+UID0+GID0+END
ROOT_PROBE_CRLF=ROOT_PROBE.replace(b'\n',b'\r\n')
PRINTK=b'[ 1633.797685] VIRTUAL_CP_SKIPPED id=0x92b4086f source=0xa1e000 bytes=1504 command=0x2300 sequence=128 released=1 CP_business_complete=0\n'
PRINTK2=b'[  971.766172] [K]**UIPC ERROR** osal_snd_msg: No snd_msg registered. Skip snd to 0x86f\n'


def _verify(raw):
    return cold.verify_root_observation(raw,identity_token=TOKEN)


def test_reported_printk_inside_uid_line_is_rejoined():
    raw=(MOUNTS+b'Uid:\t0'+PRINTK+b'\t0\t0\t0\t'+TOKEN_BYTES+b'\n'
         b'OBS GUI_MODEL_COMMITTED packets=1 types=0x3f changed=0x3f bytes=748\n'
         +GID0+END)
    observed=_verify(raw)
    assert observed['root_uid_gid_four_zero_fields'] and observed['p7_root']['source']=='/dev/nflasha7'
    assert {row['target'] for row in observed['internal_mounts']}=={'/','/usr'}


def test_legacy_untokenized_capture_keeps_strict_raw_behavior():
    raw=(MOUNTS+b'Uid:\t0'+PRINTK+b'\t0\t0\t0\n'
         b'OBS GUI_MODEL_COMMITTED packets=1 types=0x3f changed=0x3f bytes=748\n'
         b'Gid:\t0\t0\t0\t0\n'+END)
    with pytest.raises(ValueError,match='identity differs'):cold.verify_root_observation(raw)


def test_token_is_required_on_both_identity_lines():
    for raw in (ROOT_PROBE.replace(UID0,b'Uid:\t0\t0\t0\t0\n',1),
                ROOT_PROBE.replace(GID0,b'Gid:\t0\t0\t0\t0\n',1)):
        with pytest.raises(ValueError,match='identity differs'):_verify(raw)


def test_token_probe_requires_output_markers():
    for raw in (ROOT_PROBE.replace(BEGIN,b'',1),ROOT_PROBE.replace(END,b'',1)):
        with pytest.raises(ValueError,match='identity differs'):_verify(raw)


@pytest.mark.parametrize('message',[
    PRINTK,
    b'[    0.000000] VIRTUAL_CP_TRANSPORT_REGISTER rc=0 discard_unimplemented_async=1 sync_unavailable=1 original_CP_executed=0\n',
    b'[ 1166.321497] [K]**UIPC ERROR** osal_snd_msg: No snd_msg registered. Skip snd to 0x86f\n',
    b'[12345678901.123456] synthetic wide timestamp record\n',
    b'[18446744073709551615.123456] synthetic max-u64 timestamp record\n',
])
def test_printk_split_at_any_probe_boundary_is_rejoined(message):
    for cut in range(len(ROOT_PROBE)+1):
        assert _verify(ROOT_PROBE[:cut]+message+ROOT_PROBE[cut:])['root_uid_gid_four_zero_fields']


@pytest.mark.parametrize('message',[
    PRINTK.replace(b'\n',b'\r\n'),
    b'[    0.000000] VIRTUAL_CP_TRANSPORT_REGISTER rc=0 discard_unimplemented_async=1 sync_unavailable=1 original_CP_executed=0\r\n',
    b'[ 1166.321497] [K]**UIPC ERROR** osal_snd_msg: No snd_msg registered. Skip snd to 0x86f\r\n',
    b'[12345678901.123456] synthetic wide timestamp record\r\n',
    b'[18446744073709551615.123456] synthetic max-u64 timestamp record\r\n',
])
def test_crlf_printk_split_at_any_probe_boundary_is_rejoined(message):
    for cut in range(len(ROOT_PROBE_CRLF)+1):
        assert _verify(ROOT_PROBE_CRLF[:cut]+message+ROOT_PROBE_CRLF[cut:])['root_uid_gid_four_zero_fields']


def test_two_printk_records_split_at_any_probe_boundary_are_rejoined():
    for first in range(len(ROOT_PROBE)+1):
        for second in range(first,len(ROOT_PROBE)+1):
            raw=ROOT_PROBE[:first]+PRINTK+ROOT_PROBE[first:second]+PRINTK2+ROOT_PROBE[second:]
            assert _verify(raw)['root_uid_gid_four_zero_fields']


def test_printk_at_end_of_mountinfo_row_matches_historical_tolerance():
    raw=MOUNTS.replace(b'/dev/nflasha15 ro,sync\n',b'/dev/nflasha15 ro,sync'+PRINTK+b'\n')+UID0+GID0+END
    assert _verify(raw)['root_uid_gid_four_zero_fields']


@pytest.mark.parametrize('damage',['nonroot-uid','nonroot-gid','duplicate-uid','duplicate-gid','missing-uid','missing-gid','leading-space-uid','five-fields-uid','trailing-text-uid','trailing-text-gid'])
def test_tokenized_identity_never_accepts_invalid_shape(damage):
    if damage=='nonroot-uid':raw=ROOT_PROBE.replace(UID0,b'Uid:\t1\t0\t0\t0\t'+TOKEN_BYTES+b'\n',1)
    elif damage=='nonroot-gid':raw=ROOT_PROBE.replace(GID0,b'Gid:\t1\t0\t0\t0\t'+TOKEN_BYTES+b'\n',1)
    elif damage=='duplicate-uid':raw=ROOT_PROBE.replace(UID0,UID0+UID0,1)
    elif damage=='duplicate-gid':raw=ROOT_PROBE.replace(GID0,GID0+GID0,1)
    elif damage=='missing-uid':raw=ROOT_PROBE.replace(UID0,b'',1)
    elif damage=='missing-gid':raw=ROOT_PROBE.replace(GID0,b'',1)
    elif damage=='leading-space-uid':raw=ROOT_PROBE.replace(UID0,b' '+UID0,1)
    elif damage=='five-fields-uid':raw=ROOT_PROBE.replace(UID0,b'Uid:\t0\t0\t0\t0\t0\t'+TOKEN_BYTES+b'\n',1)
    elif damage=='trailing-text-uid':raw=ROOT_PROBE.replace(UID0,b'Uid:\t0\t0\t0\t0\t'+TOKEN_BYTES+b' extra\n',1)
    elif damage=='trailing-text-gid':raw=ROOT_PROBE.replace(GID0,b'Gid:\t0\t0\t0\t0\t'+TOKEN_BYTES+b' extra\n',1)
    with pytest.raises(ValueError,match='identity differs'):_verify(raw)


@pytest.mark.parametrize('damage',['identity-before-region','identity-outside-region','hidden-nonroot-before-region','merged-nonroot-obs','token-note-swallowed','token-note-split','token-note-short-remnant','token-note-marker-split'])
def test_out_of_region_or_extra_identity_lines_are_rejected(damage):
    rows=MOUNTS.replace(BEGIN,b'',1)
    split=(b'17 0 253:135 / [ 1633.797685] X\n/ ro,noatime - ext2 /dev/nflasha7 ro,sync\n'
           b'26 17 253:143 / /usr ro - ext2 /dev/nflasha15 ro,sync\n')
    if damage=='identity-before-region':raw=UID0+GID0+BEGIN+rows+b'note '+TOKEN_BYTES+b'\nnote '+TOKEN_BYTES+b'\n'+END
    elif damage=='identity-outside-region':raw=UID0+GID0+BEGIN+rows+END
    elif damage=='hidden-nonroot-before-region':raw=b'X[ 1633.797685] X\nUid:\t1\t0\t0\t0\t'+TOKEN_BYTES+b'\n'+BEGIN+rows+UID0+GID0+END
    elif damage=='merged-nonroot-obs':raw=b'OBS X[ 1634.000001] X\nUid:\t1\t0\t0\t0\n'+BEGIN+rows+UID0+GID0+END
    elif damage=='token-note-swallowed':raw=BEGIN+UID0+PRINTK[:-1]+b'note '+TOKEN_BYTES+b'\n'+split+GID0+END
    elif damage=='token-note-split':raw=BEGIN+UID0+b'note 0[ 1633.797685] first\ncontinuation\n123456789abcdef\n'+split+GID0+END
    elif damage=='token-note-short-remnant':raw=BEGIN+UID0+b'note 0123456[ 1634.000001] X789abcdef\ndummyline\n'+split+GID0+END
    elif damage=='token-note-marker-split':raw=b'PRODUCT_COLD_'+PRINTK+b'PROC_BEGIN\n'+UID0+PRINTK2[:-1]+b'note '+TOKEN_BYTES+b'\n'+split+GID0+END
    with pytest.raises(ValueError,match='identity differs'):_verify(raw)


@pytest.mark.parametrize('marker',[b'',b'id: '])
def test_split_token_note_with_numeric_suffix_is_rejected(marker):
    token='abcdef0123456789'; tb=token.encode()
    split=(b'17 0 253:135 / [ 1633.797685] X\n/ ro,noatime - ext2 /dev/nflasha7 ro,sync\n'
           b'26 17 253:143 / /usr ro - ext2 /dev/nflasha15 ro,sync\n')
    raw=(BEGIN+b'Uid:\t0\t0\t0\t0\t'+tb+b'\n'+marker+b'abcdef0[ 1634.000001] X123456789\ndummyline\n'+split
         +b'Gid:\t0\t0\t0\t0\t'+tb+b'\n'+END)
    with pytest.raises(ValueError,match='identity differs'):cold.verify_root_observation(raw,identity_token=token)


@pytest.mark.parametrize('token,prefix,suffix',[
    ('abc1234567890123','abc','1234567890123'),
    ('1234567890123456','1','234567890123456'),
])
def test_short_prefix_split_token_note_is_rejected(token,prefix,suffix):
    tb=token.encode()
    split=(b'17 0 253:135 / [ 1633.797685] X\n/ ro,noatime - ext2 /dev/nflasha7 ro,sync\n'
           b'26 17 253:143 / /usr ro - ext2 /dev/nflasha15 ro,sync\n')
    raw=(BEGIN+b'Uid:\t0\t0\t0\t0\t'+tb+b'\n'+b'note '+prefix.encode()+b'[ 1634.000001] X'+suffix.encode()+b'\ndummyline\n'+split
         +b'Gid:\t0\t0\t0\t0\t'+tb+b'\n'+END)
    with pytest.raises(ValueError,match='identity differs'):cold.verify_root_observation(raw,identity_token=token)


def test_all_digit_token_swallowed_by_record_is_rejected():
    token='1234567890123456'; tb=token.encode()
    raw=(b'PRODUCT_COLD_'+PRINTK+b'PROC_BEGIN\n'+b'Uid:\t0\t0\t0\t0\t'+tb+b'\n'+PRINTK2[:-1]+b'note '+tb+b'\n'
         b'17 0 253:135 / [ 1633.797685] X\n/ ro,noatime - ext2 /dev/nflasha7 ro,sync\n'
         b'26 17 253:143 / /usr ro - ext2 /dev/nflasha15 ro,sync\n'
         +b'Gid:\t0\t0\t0\t0\t'+tb+b'\n'+END)
    with pytest.raises(ValueError,match='identity differs'):cold.verify_root_observation(raw,identity_token=token)


@pytest.mark.parametrize('damage',['multiline-uid','multiline-gid','swallowed-token','swallowed-token-obs','swallowed-token-disguised','swallowed-token-suffix-text','swallowed-token-nul'])
def test_token_anchors_identity_against_interleaved_continuations(damage):
    if damage=='multiline-uid':raw=MOUNTS+b'Uid:\t[ 1633.797685] dump header\n0\t0\t0\t0\n1\t0\t0\t0\t'+TOKEN_BYTES+b'\n'+GID0+END
    elif damage=='multiline-gid':raw=MOUNTS+UID0+b'Gid:\t[ 1633.797685] dump header\n0\t0\t0\t0\n1\t0\t0\t0\t'+TOKEN_BYTES+b'\n'+END
    elif damage=='swallowed-token':raw=MOUNTS+b'Uid:\t[ 1633.797685] dump header\n0\t0\t0\t0\n[ 1634.000001] X1\t0\t0\t0\t'+TOKEN_BYTES+b'\n'+GID0+END
    elif damage=='swallowed-token-obs':raw=MOUNTS+b'Uid:\t[ 1633.797685] dump header\n0\t0\t0\t0\n[ 1634.000001] XOBS 1\t0\t0\t0\t'+TOKEN_BYTES+b'\n'+GID0+END
    elif damage=='swallowed-token-disguised':raw=MOUNTS+b'Uid:\t[ 1633.797685] dump header\n0\t0\t0\t0\n[ 1634.000001] X1\tOBS\t0\t0\t'+TOKEN_BYTES+b'\n'+GID0+END
    elif damage=='swallowed-token-suffix-text':raw=MOUNTS+b'Uid:\t[ 1633.797685] dump header\n0\t0\t0\t0\n[ 1634.000001] X1\t0\t0\t0OBS\t'+TOKEN_BYTES+b'\n'+GID0+END
    elif damage=='swallowed-token-nul':raw=MOUNTS+b'Uid:\t[ 1633.797685] dump header\n0\t0\t0\t0\n[ 1634.000001] X1\x000\t0\t0\t'+TOKEN_BYTES+b'\n'+GID0+END
    with pytest.raises(ValueError,match='identity differs'):_verify(raw)


@pytest.mark.parametrize('damage',['initrd-hidden','duplicate-root-hidden','duplicate-uid-hidden','nonroot-duplicate-hidden','leading-space-uid-hidden'])
def test_two_records_cannot_validate_mounts_and_identity_on_different_streams(damage):
    if damage=='initrd-hidden':
        raw=MOUNTS+b'27 17 1:0 / /initrd rw - ext2 /dev/ram0 rw\n'+UID0+GID0+END
        raw=raw.replace(b'27 17',b'27'+PRINTK+b' 17',1)
        raw=raw.replace(UID0,b'U'+PRINTK2+b'id:\t0\t0\t0\t0\t'+TOKEN_BYTES+b'\n',1)
    elif damage=='duplicate-root-hidden':
        raw=MOUNTS+b'17 0 253:135 / / ro,noatime - ext2 /dev/nflasha7 ro,sync\n'+UID0+GID0+END
        raw=raw.replace(b'17 0 253:135',b'17'+PRINTK+b' 0 253:135',1)
        raw=raw.replace(UID0,b'U'+PRINTK2+b'id:\t0\t0\t0\t0\t'+TOKEN_BYTES+b'\n',1)
    elif damage=='duplicate-uid-hidden':
        raw=MOUNTS+UID0+UID0+GID0+END
        raw=raw.replace(b'17 0 253:135',b'17'+PRINTK+b' 0 253:135',1)
        raw=raw.replace(UID0,b'U'+PRINTK2+b'id:\t0\t0\t0\t0\t'+TOKEN_BYTES+b'\n',1)
    elif damage=='nonroot-duplicate-hidden':
        raw=MOUNTS+b'Uid:\t1\t0\t0\t0\t'+TOKEN_BYTES+b'\n'+UID0+GID0+END
        raw=raw.replace(b'17 0 253:135',b'17'+PRINTK+b' 0 253:135',1)
        raw=raw.replace(b'Uid:\t1',b'U'+PRINTK2+b'id:\t1',1)
    elif damage=='leading-space-uid-hidden':
        raw=MOUNTS+b' '+UID0+GID0+END
        raw=raw.replace(b'17 0 253:135',b'17'+PRINTK+b' 0 253:135',1)
        raw=raw.replace(b' '+UID0,b' '+PRINTK2+UID0,1)
    with pytest.raises(ValueError):_verify(raw)


@pytest.mark.parametrize('damage,error',[
    ('initrd-missing-newline','old-root mount still present'),
    ('initrd-subpath-missing-newline','old-root mount still present'),
    ('duplicate-root-missing-newline','p7 readonly root not observed'),
    ('multiline-initrd','old-root mount still present'),
    ('initrd-canonical-midline','old-root mount still present'),
    ('initrd-fragment-before-target','mountinfo row differs'),
])
def test_printk_sanitizing_never_hides_mount_checks(damage,error):
    if damage=='initrd-missing-newline':raw=ROOT_PROBE.replace(END,b'27 17 1:0 / /initrd [ 1633.797685] Xrw - ext2 /dev/ram0 rw\n'+END)
    elif damage=='initrd-subpath-missing-newline':raw=ROOT_PROBE.replace(END,b'27 17 1:0 / /initrd/foo [ 1633.797685] Xrw - ext2 /dev/ram0 rw\n'+END)
    elif damage=='duplicate-root-missing-newline':raw=ROOT_PROBE.replace(b'/dev/nflasha7 ro,sync\n',b'/dev/nflasha7 ro,sync[ 1633.797685] X\n17 0 253:135 / / ro,noatime - ext2 /dev/nflasha7 ro,sync\n',1)
    elif damage=='multiline-initrd':raw=ROOT_PROBE.replace(END,b'27 17 1:0 / /initrd rw - [ 1633.797685] first\ncontinuation\next2 /dev/ram0 rw\n'+END)
    elif damage=='initrd-canonical-midline':raw=ROOT_PROBE.replace(END,b'27 17 1:0 / /ini'+PRINTK+b'trd rw - ext2 /dev/ram0 rw\n'+END)
    elif damage=='initrd-fragment-before-target':raw=ROOT_PROBE.replace(END,b'27 17 1:0 [ 1633.797685] X/ /initrd rw - ext2 /dev/ram0 rw\n'+END)
    with pytest.raises(ValueError,match=error):_verify(raw)


@pytest.mark.parametrize('message',[
    b'[1234.123456] STRAY\n',b'[ 1.000000] STRAY\n',b'[1633.797685] STRAY\n',
    b'[ 12345.123456] STRAY\n',b'[    10.123456] STRAY\n',
    b'[   00.123456] STRAY\n',b'[  000.123456] STRAY\n',b'[ 0000.123456] STRAY\n',
    b'[00000.123456] STRAY\n',b'[00000000000000000000.123456] STRAY\n',
    b'[123456789012345678901.123456] STRAY\n',
])
def test_noncanonical_timestamp_padding_is_not_stripped(message):
    raw=MOUNTS+b'Uid:\t0'+message+b'\t0\t0\t0\t'+TOKEN_BYTES+b'\n'+GID0+END
    with pytest.raises(ValueError,match='identity differs'):_verify(raw)


def test_menu_control_rejects_blank_or_hud_like_pixels():
    from PIL import Image,ImageDraw
    for color in ('black','white','orange'):
        image=Image.new('RGB',(640,480),color)
        assert not cold.original_menu_pixels(image)
    image=Image.new('RGB',(640,480),'black');ImageDraw.Draw(image).text((160,0),'J-FINE 14M AF-S',fill='white')
    assert not cold.original_menu_pixels(image) and not cold.original_menu_pixels(image.resize((320,240)))
    assert cold.chinese_language_rows(image)=={'target':None,'selected':None}
    assert cold.chinese_language_rows(Image.new('RGB',(640,480),(180,50,0)))=={'target':None,'selected':None}


def test_guest_elf_readback_rejects_wrong_file_bytes(tmp_path):
    originals={}
    for relative in ('usr/bin/im.elf','usr/lib/appFw.so','usr/lib/libObj.so'):
        path=tmp_path/relative;path.parent.mkdir(parents=True,exist_ok=True);path.write_bytes(relative.encode());originals[relative]=cold.sha(path)
    script=cold.guest_identity_script({'guest_inputs':originals})
    for relative in sorted(originals,key=len,reverse=True):script=script.replace('/'+relative,str(tmp_path/relative))
    path=tmp_path/'verify.sh';path.write_text(script)
    assert subprocess.run(['sh',str(path)],capture_output=True).returncode==0
    (tmp_path/'usr/lib/appFw.so').write_bytes(b'wrong original identity')
    assert subprocess.run(['sh',str(path)],capture_output=True).returncode==78


def test_cold_preflight_rejects_other_import_before_creating_output(tmp_path,monkeypatch):
    import json
    (tmp_path/'native-assets.json').write_text(json.dumps({'model':'another-camera','version':'2.01'}))
    monkeypatch.setattr(cold,'ANALYSIS',tmp_path)
    with pytest.raises(ValueError,match='official2.01'):cold.prepare(tmp_path/'unused-instance',tmp_path/'not-created',{})
    assert not (tmp_path/'not-created').exists()


def test_fonts_are_reused_only_after_full_digest_readback(tmp_path):
    simulation=tmp_path/'simulation';fonts=simulation/'language-fonts';fonts.mkdir(parents=True);destination=tmp_path/'images';destination.mkdir()
    source=fonts/'font.ltt';source.write_bytes(b'original font content')
    count=tmp_path/'space-calls';audit=simulation/'audit';audit.write_text('#!/bin/sh\necho checked >> '+str(count)+'\n');audit.chmod(0o755)
    script=cold.font_install_script({'font.ltt':source}).replace('/simulation',str(simulation)).replace('/tmp/images',str(destination)).replace('/bin/busybox cp','cp');path=tmp_path/'install.sh';path.write_text(script)
    subprocess.run(['sh',str(path)],check=True,capture_output=True)
    first=(destination/'font.ltt').stat();assert (destination/'font.ltt').read_bytes()==source.read_bytes() and len(count.read_text().splitlines())==1
    subprocess.run(['sh',str(path)],check=True,capture_output=True)
    assert (destination/'font.ltt').stat().st_mtime_ns==first.st_mtime_ns and len(count.read_text().splitlines())==1
    (destination/'font.ltt').write_bytes(b'bad');source.write_bytes(b'changed after manifest')
    assert subprocess.run(['sh',str(path)],capture_output=True).returncode!=0
    shim=(cold.SOURCE/'insmod.sh').read_text()
    assert shim.index('init2-attempted')<shim.index('mount --bind /usr/bin/bootin.elf')
    assert shim.index('PRODUCT_COLD_ORIGINAL_BOOTIN_IDENTITY_FAILED')<shim.index('mount --bind /usr/bin/bootin.elf')


@pytest.mark.parametrize('kind',['missing','profile','receipt','ee-header'])
def test_msc_cli_rejects_incomplete_profile_before_resources(tmp_path,monkeypatch,kind):
    import runpy,sys,sony_usb_device as usb
    api=runpy.run_path(str(cold.ANALYSIS.parents[1]/'tools/run-original-cold.py'))
    main=api['main'];scope=main.__globals__
    monkeypatch.setitem(scope,'ANALYSIS',tmp_path)
    monkeypatch.setenv('A7C2_SONY_USB_DEVICE','bad' if kind=='profile' else usb.PROFILE)
    monkeypatch.delenv('A7C2_USB_EE_NORMAL_COLD',raising=False)
    monkeypatch.delenv('A7C2_USB_EE_NORMAL_COLD_INPUT',raising=False)
    if kind=='missing':monkeypatch.delenv('A7C2_USB_DEVICE_BUILD',raising=False)
    else:monkeypatch.setenv('A7C2_USB_DEVICE_BUILD',str(tmp_path/'invalid.json'))
    if kind=='ee-header':
        monkeypatch.setattr(usb,'candidate',lambda _path:None)
        monkeypatch.setenv('A7C2_USB_EE_NORMAL_COLD','1')
        monkeypatch.setenv('A7C2_USB_EE_NORMAL_COLD_INPUT',str(tmp_path/'missing.h'))
    monkeypatch.setattr(sys,'argv',['run-original-cold','--new-instance','--usb-msc','--output',str(tmp_path/'out')])
    with pytest.raises(ValueError):main()
    assert not (tmp_path/'out').exists() and not (tmp_path/'.menu-probe.lock').exists()


def test_new_cold_cli_instance_creation_and_busy_lock_guard(tmp_path,monkeypatch):
    import runpy,sys,fcntl,os
    api=runpy.run_path(str(cold.ANALYSIS.parents[1]/'tools/run-original-cold.py'));main=api['main'];scope=main.__globals__;events=[]
    monkeypatch.setitem(scope,'ANALYSIS',tmp_path);monkeypatch.setitem(scope,'product_input_bindings',lambda:events.append('preflight'))
    monkeypatch.setattr(scope['storage'],'ensure_instance',lambda base:events.append(('new-instance',base)) or base/'default')
    def actual(instance,output,seconds):
        fd=os.open(tmp_path/'.menu-probe.lock',os.O_RDWR)
        try:
            with pytest.raises(BlockingIOError):fcntl.flock(fd,fcntl.LOCK_EX|fcntl.LOCK_NB)
        finally:os.close(fd)
        events.append(('run',instance,output,seconds));return {'verified':True}
    monkeypatch.setitem(scope,'run',actual);output=tmp_path/'fresh'
    monkeypatch.setattr(sys,'argv',['run-original-cold','--new-instance','--output',str(output)])
    assert main()==0 and events[0]=='preflight' and events[1]==('new-instance',output/'storage')
    assert events[2][1]==output/'storage/default'
    blocked=tmp_path/'busy';fd=os.open(tmp_path/'.menu-probe.lock',os.O_RDWR)
    try:
        fcntl.flock(fd,fcntl.LOCK_EX|fcntl.LOCK_NB);monkeypatch.setattr(sys,'argv',['run-original-cold','--new-instance','--output',str(blocked)])
        with pytest.raises(ValueError,match='Another product session'):main()
        assert not blocked.exists() and len(events)==3
    finally:os.close(fd)


@pytest.mark.parametrize('damage',['none','new-file','outside-usr','symlink','too-big'])
def test_cold_file_tests_stage_bytes_and_reject_unsafe_or_unrestorable_selection(tmp_path,monkeypatch,damage):
    analysis=tmp_path/'analysis';source=tmp_path/'overwrite';payload=tmp_path/'payload';payload.mkdir()
    original=analysis/'menu-root/usr/bin/tool';original.parent.mkdir(parents=True);original.write_bytes(b'original')
    selected=source/('etc/profile' if damage=='outside-usr' else 'usr/bin/new' if damage=='new-file' else 'usr/bin/tool')
    selected.parent.mkdir(parents=True);selected.write_bytes(b'candidate')
    if damage=='symlink':selected.unlink();selected.symlink_to(original)
    if damage=='too-big':monkeypatch.setattr(__import__('firmware_development'),'MAX_FILE_BYTES',2)
    monkeypatch.setattr(cold,'ANALYSIS',analysis);monkeypatch.setattr(cold.storage,'ANALYSIS',analysis)
    if damage!='none':
        with pytest.raises((ValueError,OSError)):cold.stage_file_selection(payload,{'A7C2_OVERWRITE_DIR':str(source)})
        return
    staged=cold.stage_file_selection(payload,{'A7C2_OVERWRITE_DIR':str(source)})
    entries=cold.storage.stage_file_tests(payload,staged)
    assert (payload/'persistent-test-0').read_bytes()==b'candidate' and original.read_bytes()==b'original'
    assert entries[0]['new_sha256']==hashlib.sha256(b'candidate').hexdigest()
    script=(payload/'persistent-apply-test').read_text()
    assert script.index('/before')<script.index('remount,rw /usr')<script.index('cp /simulation/persistent-test-0')
    second=tmp_path/'second-payload';second.mkdir()
    cold.storage.stage_file_tests(second,cold.stage_file_selection(second,{'A7C2_OVERWRITE_DIR':str(source)}))
    import re
    marker=r'/log/qemu/filetest-[a-f0-9]+\.applied'
    assert re.findall(marker,script)==re.findall(marker,(second/'persistent-apply-test').read_text())


@pytest.mark.parametrize('damage',['none','no-freeze','stale-freeze','failed-later-save','unrecovered-owner','changed-export'])
def test_cold_live_eof_requires_current_save_and_actual_full_freeze(tmp_path,damage):
    import json
    from original_cold_live import saved_for_close
    (tmp_path/'SD').mkdir();raw=b'PERSISTENT_STORAGE_FREEZE_BEGIN\\n1 19\\nPERSISTENT_STORAGE_FREEZE_END\\n'
    (tmp_path/'persistent-shutdown.raw').write_bytes(raw)
    internal=dict(frozen_verified=True,frozen_partitions=19,original_freeze_bdev_used=True,raw_sha256=hashlib.sha256(raw).hexdigest())
    exported=dict(ok=True,flush_lifecycle=dict(ok=True));state=dict(save_verified=True)
    if damage=='no-freeze':internal['frozen_partitions']=18
    if damage=='stale-freeze':(tmp_path/'persistent-shutdown.raw').write_bytes(b'different')
    if damage=='failed-later-save':state['save_verified']=False
    if damage=='unrecovered-owner':exported['flush_lifecycle']['ok']=False
    (tmp_path/'persistent-shutdown.json').write_text(json.dumps(internal))
    path=tmp_path/'SD/export.json';path.write_text(json.dumps(exported));state['sd_export_sha256']=cold.sha(path)
    if damage=='changed-export':path.write_text(json.dumps(dict(exported,changed=True)))
    (tmp_path/'cold-live-session.json').write_text(json.dumps(state))
    assert saved_for_close(tmp_path) is (damage=='none')


def test_cold_live_current_failed_shutdown_invalidates_previous_success(tmp_path,monkeypatch):
    import json,menu_live,sd_export_lifecycle
    import original_cold_live as live
    (tmp_path/'build').mkdir();(tmp_path/'build/result.json').write_text('{}')
    built=dict(helper_sources={'media-camera.fat':{'bytes':4096}},sd_card={'bytes':4096},ram0_sha256='a'*64,kernel_sha256='b'*64,overwrite={'entries':[]})
    def exported(export_once,serial,sequence,publish):
        row=dict(ok=True,card_published=True,sha256='c'*64,flush_lifecycle=dict(ok=True));(tmp_path/'SD').mkdir(exist_ok=True);publish(row);return row
    monkeypatch.setattr(sd_export_lifecycle,'export_with_flush_lifecycle',exported)
    def frozen(serial,run):
        (run/'persistent-shutdown.raw').write_bytes(b'freeze')
        row=dict(frozen_verified=True,frozen_partitions=19,original_freeze_bdev_used=True,raw_sha256=hashlib.sha256(b'freeze').hexdigest())
        (run/'persistent-shutdown.json').write_text(json.dumps(row));return row
    monkeypatch.setattr(live.storage,'prepare_shutdown',frozen)
    def protocol(proc,run,fd,**callbacks):
        callbacks['sd_export']();callbacks['storage_shutdown'](lambda command:b'',run)
        assert live.saved_for_close(run)
        callbacks['sd_export']()
        def failed(*args):raise OSError('current freeze command lost before raw readback')
        monkeypatch.setattr(live.storage,'prepare_shutdown',failed)
        with pytest.raises(OSError):callbacks['storage_shutdown'](lambda command:b'',run)
        raise RuntimeError('VM 控制通道已关闭')
    monkeypatch.setattr(menu_live,'run_live',protocol);monkeypatch.setenv('MENU_CONTROL_FD','99');monkeypatch.delenv('A7C2_SETTINGS_PERSIST',raising=False)
    with pytest.raises(ValueError,match='retain owner'):live.live_session(None,tmp_path,None,built)
    assert not live.saved_for_close(tmp_path)


def test_cold_control_requires_real_owner_socket_and_current_lock(tmp_path,monkeypatch):
    import os,socket
    import original_cold_live as live
    monkeypatch.setattr(live,'ANALYSIS',tmp_path)
    path=tmp_path/'.menu-probe.lock';path.touch();fd=os.open(path,os.O_RDWR)
    try:
        parent,child=socket.socketpair()
        with parent,child:
            env=dict(A7C2_BOOT_PROFILE='original-init-cold',A7C2_USE_PERSISTENT_STORAGE='1',MENU_CONTROL_FD=str(child.fileno()),MENU_CONTROL_OWNER_PID=str(os.getpid()),MENU_PROBE_LOCK_FD=str(fd))
            assert live.validate_control(env)==child.fileno()
            for wrong in (dict(MENU_CONTROL_OWNER_PID=str(os.getpid()+1)),dict(A7C2_USE_PERSISTENT_STORAGE='0'),dict(A7C2_DIRECTORY_SD='/foreign')):
                with pytest.raises(ValueError):live.validate_control(dict(env,**wrong))
    finally:os.close(fd)


def test_cold_controller_cannot_drop_disk_or_reset_unbound_instance():
    from menu_control import VM
    vm=VM(natural_boot=True,boot_profile='original-init-cold')
    assert vm.status()['boot_profile']=='original-init-cold' and vm.persistent_storage
    with pytest.raises(ValueError,match='持久'):vm.configure_storage(False)
    with pytest.raises(ValueError,match='未绑定'):vm.reset_configuration(confirmed=True)
    for args in (dict(natural_boot=False),dict(natural_boot=True,usb_net=True),dict(natural_boot=True,command=['unused'])):
        with pytest.raises(ValueError):VM(boot_profile='original-init-cold',**args)


def test_cold_settings_import_never_copies_over_subsequent_disk_settings(tmp_path):
    helpers=cold.settings_import(tmp_path,{})
    script=helpers['install-settings.sh'].read_text()
    assert 'if [ ! -f /log/qemu/original-cold-settings-imported ]; then' in script
    assert 'no-legacy-snapshot' in script and 'cp ' not in script
    with pytest.raises(ValueError,match='size'):cold.settings_import(tmp_path,dict(A7C2_SETTINGS_RESTORE=str(helpers['install-settings.sh']),A7C2_SETTINGS_RESTORE_SHA='0'*64))


def test_settings_storage_domain_is_explicit_and_space_arithmetic_checked(tmp_path):
    source=cold.ANALYSIS/'user-settings-checkpoint.c';test=tmp_path/'storage-guard.c'
    test.write_text('#define HOST_PURE\n#include "'+str(source)+'"\n#include <assert.h>\nint main(void){unsigned char out=0,values[2]={2,2}; char reservation[]="memrsv=0x00400000@0x41e600000:uc"; assert(storage_type_ok(0x01021994,0)); assert(!storage_type_ok(0x4d44,0)); assert(storage_type_ok(0x4d44,1)); assert(!storage_type_ok(0x01021994,1)); assert(!storage_type_ok(0xef53,1)); assert(!storage_type_ok(0x4d44,2)); assert(space_ok(210,16384)); assert(!space_ok(209,16384)); assert(!space_ok(UINT64_MAX,4096)); assert(!space_ok(1,0)); assert(number("25",255,&out)&&out==25); assert(!number("256",255,&out)); assert(changed(values)); assert(reserved(reservation)); assert(!reserved("none")); assert(fnv((const unsigned char *)"a",1)); assert(!parse((const unsigned char *)"",0,values)); return 0;}\n')
    for flags,name in ((['-O2'],'strict'),(['-O1','-fsanitize=address,undefined','-fno-omit-frame-pointer'],'sanitized')):
        binary=tmp_path/name
        subprocess.run(['cc','-std=c11','-Wall','-Wextra','-Werror','-pedantic',*flags,str(test),'-o',str(binary)],check=True,capture_output=True)
        subprocess.run([str(binary)],check=True,capture_output=True)


def test_actual_audit_copy_hash_and_unsafe_release_argument(tmp_path):
    binary=tmp_path/'audit'
    subprocess.run(['cc','-DCOLD_AUDIT_HOST','-O2',str(cold.SOURCE/'cold-start-audit.c'),'-o',str(binary)],check=True,capture_output=True)
    source=tmp_path/'source';source.write_bytes(bytes(range(256))*17);target=tmp_path/'target'
    result=subprocess.run([str(binary),'copy',str(source),str(target),str(source.stat().st_size),cold.sha(source),'600'],capture_output=True,text=True)
    assert result.returncode==0 and target.read_bytes()==source.read_bytes() and stat.S_IMODE(target.stat().st_mode)==0o600
    rejected=subprocess.run([str(binary),'copy',str(source),str(tmp_path/'wrong'),str(source.stat().st_size),'0'*64,'600'],capture_output=True)
    assert rejected.returncode==7
    assert subprocess.run([str(binary),'release','/dev/sda'],capture_output=True).returncode==2


def test_cp_transport_payload_copy_is_always_read_back(tmp_path, monkeypatch):
    source=tmp_path/'transport.ko';source.write_bytes(b'synthetic built module identity')
    payload=tmp_path/'payload';payload.mkdir()
    monkeypatch.setattr(cold.runpy,'run_path',lambda _path:{'build':lambda:source})
    staged=cold.stage_cp_transport(payload)['sony_virtual_cp_transport.ko']
    assert staged.read_bytes()==source.read_bytes() and stat.S_IMODE(staged.stat().st_mode)==0o600
    actual_copy=cold.shutil.copyfile
    def corrupt_copy(origin,target):
        actual_copy(origin,target);Path(target).write_bytes(b'corrupt copy')
    monkeypatch.setattr(cold.shutil,'copyfile',corrupt_copy)
    with pytest.raises(ValueError,match='readback differs'):cold.stage_cp_transport(payload)


def test_final_bootin_gate_refuses_ignored_transport_load_failure(tmp_path):
    guard=(cold.SOURCE/'bootin.sh').read_text().split('export PATH=',1)[0]
    guest=tmp_path/'guest';guest.mkdir();modules=tmp_path/'modules';modules.write_text('')
    (guest/'init2-observed').write_text('observed')
    script=tmp_path/'gate.sh'
    script.write_text(guard.replace('/dev/qemu-simulation',str(guest)).replace('/proc/modules',str(modules))
                      .replace('/bin/busybox grep','grep')+'printf "AP_ADMITTED\\n"\n')
    marker=guest/'cp-transport-ready';backup=guest/'backup-profile'
    cases=((None,'',None,78),('virtual-cp-notifications-v1','',None,78),
           ('wrong-profile','','sony_virtual_cp_transport',78),
           ('virtual-cp-notifications-v1','','sony_virtual_cp_transport',0),
           ('virtual-cp-notifications-v1','','sony_udate_distribution',78),
           ('virtual-cp-notifications-v1','virtual-primary-v1','sony_udate_distribution',0),
           ('virtual-cp-notifications-v1','virtual-primary-v1','sony_virtual_cp_transport',78),
           ('virtual-cp-notifications-v1','virtual-primary-v1',None,78))
    for value,backup_profile,loaded,expected in cases:
        if value is not None:marker.write_text(value+'\n')
        backup.write_text(backup_profile+'\n')
        modules.write_text('' if loaded is None else loaded+' 20480 0 [permanent], Live 0x1000 (O)\n')
        result=subprocess.run(['sh',str(script)],capture_output=True,text=True)
        assert result.returncode==expected,result.stderr
        assert ('AP_ADMITTED' in result.stdout)==(expected==0)
    shim=(cold.SOURCE/'insmod.sh').read_text()
    block=shim.split('    osal_uipc)',1)[1].split(';;',1)[0]
    assert 'transport_module=sony_virtual_cp_transport' in block
    assert 'transport_module=sony_udate_distribution' in block
    assert block.index('insmod "$module"')<block.index('insmod "/simulation/$transport_module.ko"')
    assert block.index('insmod "/simulation/$transport_module.ko"')<block.index('cp-transport-ready')


def test_lens_position_profile_is_explicit_and_validated():
    enabled=cold.guest_environment({'MENU_LENS_POSITION':'virtual-unavailable-v1'})
    assert enabled['MENU_LENS_POSITION']=='virtual-unavailable-v1'
    assert 'MENU_LENS_POSITION' not in cold.guest_environment({})
    with pytest.raises(ValueError,match='lens-position'):
        cold.guest_environment({'MENU_LENS_POSITION':'invalid'})


def test_adf_public_seed_is_staged_only_for_the_explicit_profile(tmp_path,monkeypatch):
    analysis=tmp_path/'analysis';source=analysis/'menu-root/seed-backup.bin'
    source.parent.mkdir(parents=True);source.write_bytes(b'synthetic pinned Backup seed')
    monkeypatch.setattr(cold,'ANALYSIS',analysis)
    import backup_profile
    monkeypatch.setattr(backup_profile,'SEED_SHA',hashlib.sha256(source.read_bytes()).hexdigest())
    assert cold.stage_adf_public_config(tmp_path,{})=={}
    staged=cold.stage_adf_public_config(tmp_path,{'MENU_ADF_PROC_PATH':'virtual-source7-idle-v1'})
    target=staged['seed-backup.bin']
    assert target.read_bytes()==source.read_bytes()
    assert hashlib.sha256(target.read_bytes()).hexdigest()==backup_profile.SEED_SHA
    assert "p7_files['/seed-backup.bin']" in inspect.getsource(cold.prepare)
    assert 'ln -s /simulation/seed-backup.bin /seed-backup.bin' not in (cold.SOURCE/'bootin.sh').read_text()
