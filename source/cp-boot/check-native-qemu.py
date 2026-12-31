#!/usr/bin/env python3
"""One paired device regression: real QEMU transactions, no original AP/CP software."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import runpy
import struct
import time
import traceback

HERE=Path(__file__).resolve().parent
QtestTransportError=runpy.run_path(str(HERE/'check-notify-qemu.py'))['QtestTransportError']
AP_DDR=0x400000000
CP_GIC=0xf13a1000
AP_GIC=0x08000000
KEY_LAYOUT=((6,3),(6,4),(7,18),(7,19),(7,20),(11,20),(17,9),(17,12),(17,18),
            (7,17),(11,9),(11,18),(11,27))


def need(value,message):
    if not value:raise ValueError(message)


def blob(machine,address,data):
    need(0<len(data)<=256,'Bounded component write')
    machine.qtest(f'write {address:#x} {len(data):#x} 0x{data.hex()}')


def bytes_at(machine,address,length):
    need(0<length<=256,'Bounded component read')
    response=machine.qtest(f'read {address:#x} {length:#x}')
    if (not isinstance(response,list) or len(response)!=1 or not isinstance(response[0],str) or
            not re.fullmatch(r'0x[0-9a-fA-F]{'+str(2*length)+'}',response[0])):
        raise QtestTransportError('Malformed qtest byte response: '+repr(response))
    return bytes.fromhex(response[0][2:])


def word64(machine,address,value):
    machine.write(address,value&0xffffffff);machine.write(address+4,value>>32)


def irq(machine,number):
    base=AP_GIC if machine.side=='ap' else CP_GIC
    return bool(machine.read(base+0x200+4*(number//32))&(1<<(number%32)))


def clear_irq(machine,number):
    base=AP_GIC if machine.side=='ap' else CP_GIC
    machine.write(base+0x280+4*(number//32),1<<(number%32))


def setup_irq(machine,number,edge=False):
    base=AP_GIC if machine.side=='ap' else CP_GIC
    machine.write(base,1)
    machine.qtest(f'writeb {base+0x800+number:#x} 0x1')
    address=base+0xc00+(number//16)*4;shift=2*(number%16)
    value=machine.read(address)&~(3<<shift)
    machine.write(address,value|((2 if edge else 0)<<shift))
    machine.write(base+0x100+4*(number//32),1<<(number%32))
    clear_irq(machine,number)


def wait_value(machine,address,expected,mask=0xffffffff):
    deadline=time.monotonic()+5
    while True:
        if machine.read(address)&mask==expected&mask:return
        need(time.monotonic()<deadline,'Peer output was not consumed')
        time.sleep(.01)


def rejected(machine,address,marker):
    logfile=machine.out/(machine.side+'.stderr');offset=logfile.stat().st_size
    machine.read(address)
    text=logfile.read_bytes()[offset:].decode(errors='replace')
    need(marker in text and re.search(r'result=[1-9][0-9]*|result=-[1-9][0-9]*',text),
         'No actual rejected MMIO evidence: '+text[-2000:])
    return dict(address=hex(address),raw_log=text)


def rejected_write(machine,address,value,marker):
    logfile=machine.out/(machine.side+'.stderr');offset=logfile.stat().st_size
    machine.write(address,value)
    text=logfile.read_bytes()[offset:].decode(errors='replace')
    need(marker in text and re.search(r'result=[1-9][0-9]*|result=-[1-9][0-9]*',text),
         'No actual rejected MMIO write evidence: '+text[-2000:])
    return dict(address=hex(address),value=hex(value),raw_log=text)


def connected(ap,cp):
    deadline=time.monotonic()+5
    while True:
        if all('op=receive ' in (m.out/(m.side+'.stderr')).read_text(errors='replace') for m in (ap,cp)):return
        need(time.monotonic()<deadline,'Both valid peer snapshots were not received')
        ap.command('query-status');cp.command('query-status');time.sleep(.01)


def gpio(ap,cp):
    output_pins=(1<<9)|(1<<8)
    initial_out=ap.read(0xf102f010);initial_wdata=ap.read(0xf102f040)
    need(initial_out&output_pins==initial_wdata&output_pins,'Native AP output RDATA must follow its own local WDATA latch')
    rows=[]
    for m,n in ((ap,92),(ap,91),(cp,290),(cp,289)):
        setup_irq(m,n,True);need(not irq(m,n),'Initial snapshot manufactured a doorbell')
    cases=((ap,cp,9,0xf102e010,4,290),(ap,cp,8,0xf102d010,4,289),
           (cp,ap,3,0xf102e010,16,92),(cp,ap,2,0xf102e010,8,91))
    for sender,receiver,pin,address,value,number in cases:
        for high in (True,False):
            clear_irq(receiver,number)
            sender.write(0xf102f044 if high else 0xf102f048,1<<pin)
            wait_value(receiver,address,value if high else 0,mask=value)
            deadline=time.monotonic()+5
            while not irq(receiver,number):
                need(time.monotonic()<deadline,'Real GPIO transition did not reach GIC pending')
                receiver.command('query-status');time.sleep(.01)
            if sender.side=='ap':
                rdata=sender.read(0xf102f010);wdata=sender.read(0xf102f040)
                need(rdata&output_pins==wdata&output_pins,'AP native output readback diverged from its own latch')
            rows.append(dict(source=sender.side,pin=pin,high=high,intid=number,input_value=value if high else 0,
                             input_mask=value,input_word=receiver.read(address)))
            clear_irq(receiver,number)
    cp.write(0xf102e028,4)
    denial=rejected(cp,0xf102e010,'AP_CP_GPIO')
    ap.write(0xf102f044,1<<9);time.sleep(.02)
    need(not irq(cp,290),'Input-disabled wire manufactured IRQ')
    cp.write(0xf102e024,4);wait_value(cp,0xf102e010,4,mask=4)
    need(not irq(cp,290),'Input re-enable manufactured a retrospective edge')
    ap.write(0xf102f048,1<<9);wait_value(cp,0xf102e010,0,mask=4);clear_irq(cp,290)
    cp.write(0xf102e004,4);direction=rejected(cp,0xf102e010,'AP_CP_GPIO');cp.write(0xf102e008,4)
    ap.write(0xf102f008,1<<9);output_readback_denial=rejected(ap,0xf102f010,'AP_CP_GPIO');ap.write(0xf102f004,1<<9)
    return dict(edges=rows,input_gating_rejected=denial,output_direction_rejected=direction,
                ap_output_readback=dict(initial_rdata=initial_out,initial_wdata=initial_wdata,
                                        gated_input_denied=output_readback_denial,known_output_mask=output_pins),
                initial_snapshot_not_edge=True,reenable_not_edge=True,physical_edge_encoding_verified=False)


def keyboard(cp):
    bases={port:0xf101d000+port*0x1000 for port in (6,7,11,17)}
    masks={port:sum(1<<pin for p,pin in KEY_LAYOUT if p==port) for port in bases}
    baseline={port:cp.read(base+0x10) for port,base in bases.items()}
    need(all(baseline[p]&masks[p]==masks[p] for p in bases),'Virtual key producer did not drive released-high snapshot')
    rows=[]
    cp.command('cont')
    try:
        need(cp.command('query-status').get('running') is True,'Qtest run state did not allow real key events')
        for index,(port,pin) in enumerate(KEY_LAYOUT,1):
            qcode='f'+str(index);base=bases[port];bit=1<<pin
            for down in (True,False):
                cp.command('input-send-event',{'events':[{'type':'key','data':{'down':down,'key':{'type':'qcode','data':qcode}}}]})
                expected=baseline[port]&~bit if down else baseline[port]
                wait_value(cp,base+0x10,expected)
                actual=cp.read(base+0x10)
                need(actual==expected,'Virtual key changed unrelated GPIO input bits')
                need(not irq(cp,290) and not irq(cp,289),'Key input manufactured an AP/CP doorbell')
                rows.append(dict(qcode=qcode,port=port,pin=pin,down=down,input_word=actual))
    finally:
        cp.command('stop')
    need(cp.command('query-status').get('running') is False,'Qtest key fixture did not stop')
    base=bases[6];bit=1<<3
    need(not cp.read(base+0x40)&bit and cp.read(base+0x10)&bit,'RDATA was aliased to WDATA')
    denials={}
    for name,off in (('input_disabled',0x20),('peripheral_selected',0x30)):
        cp.write(base+off+8,bit);denials[name]=rejected(cp,base+0x10,'CP_KEY_GPIO');cp.write(base+off+4,bit)
    cp.write(base+4,bit);denials['output_direction']=rejected(cp,base+0x10,'CP_KEY_GPIO');cp.write(base+8,bit)
    # Pin6 has no input producer; enabling it cannot invent a level.
    cp.write(base+0x24,1<<6);cp.write(base+0x34,1<<6)
    denials['unconnected_pin']=rejected(cp,base+0x10,'CP_KEY_GPIO')
    cp.write(base+0x28,1<<6);cp.write(base+0x38,1<<6)
    denials['unknown_register']=rejected(cp,base+0x0c,'CP_KEY_GPIO')
    need(cp.read(base+0x10)==baseline[6],'GPIO key configuration did not restore')
    return dict(profile='virtual-cp-key-gpio-v1',transitions=rows,denials=denials,
                auxiliary_virtual_switches=4,physical_key_names_verified=False,physical_polarity_verified=False,
                rdata_not_wdata=True,irq_generated=False)


def keyboard_reset(cp):
    address=0xf102e010;bit=1<<9
    before=cp.read(address)
    need(before&bit,'Virtual F7 source must be released before reset regression')
    cp.command('cont')
    try:
        cp.command('input-send-event',{'events':[{'type':'key','data':{'down':True,'key':{'type':'qcode','data':'f7'}}}]})
        wait_value(cp,address,before&~bit)
        pressed=cp.read(address)
    finally:
        cp.command('stop')
    cp.command('system_reset')
    words={}
    for port in (6,7,11,17):
        mask=sum(1<<pin for p,pin in KEY_LAYOUT if p==port)
        target=0xf101d010+port*0x1000
        wait_value(cp,target,mask,mask=mask)
        words[str(port)]=cp.read(target)
    return dict(pressed_before_reset=pressed,reset_key_input_words=words,
                source_reset_policy='virtual panel resets to released; receiver alone does not clear external drive',
                cold_reset_order_independent=True,physical_reset_verified=False)


def direct(machine,direction,channel,source,target,length,*,llp=None):
    base=0xf7380000 if machine.side=='ap' else 0xf6780000
    status=0x4c if direction==0 else 0xa0
    cfg=0x200+channel*0x200+direction*0x100
    machine.write(base+status+12,0x10001<<channel)
    machine.write(base+(0xc if direction==0 else 0x2c),1)
    machine.write(base+(0x128 if direction==0 else 0x168)+channel*4,1)
    machine.write(base+status+8,0)
    machine.write(base+cfg,0x300 if llp is not None else 8)
    if llp is None:
        machine.write(base+cfg+8,length);word64(machine,base+cfg+0xc,source);word64(machine,base+cfg+0x14,target)
    else:word64(machine,base+cfg+0x1c,llp)
    machine.write(base+(0x10 if direction==0 else 0x30),channel)
    return base,status,cfg


def dma(ap,cp):
    rows=[];cp.write(0xf11e0274,0xffff)
    setup_irq(ap,198);setup_irq(cp,403)
    for group in range(4):
        offset=0x03f80000+group*0x20000
        own_ap=b'A'*32;own_cp=b'C'*32
        blob(ap,AP_DDR+offset,own_ap);blob(cp,offset,own_cp)
        need(bytes_at(ap,AP_DDR+offset,32)==own_ap and bytes_at(cp,offset,32)==own_cp,'Local rings share backing')
        for sender,receiver,source,target,source_address,target_address in (
            (ap,cp,AP_DDR+offset,AP_DDR+offset+0x2000,AP_DDR+offset,offset+0x2000),
            (cp,ap,offset,0x800000000+offset+0x2000,offset,AP_DDR+offset+0x2000)):
            payload=bytes((group*47+i*29+(sender.side=='ap'))&255 for i in range(32))
            blob(sender,source_address,payload);blob(receiver,target_address-16,b'\xa5'*64)
            base,status,cfg=direct(sender,0,group,source,target,32)
            need(sender.read(base+status)&(1<<group),'No real eDMA completion')
            need(irq(sender,198 if sender.side=='ap' else 403),'eDMA completion did not reach IRQ')
            need(bytes_at(receiver,target_address-16,64)==b'\xa5'*16+payload+b'\xa5'*16,'eDMA ring bytes/guards differ')
            need(bytes_at(sender,source_address,32)==payload,'eDMA modified source')
            sender.write(base+status+12,1<<group)
            need(not irq(sender,198 if sender.side=='ap' else 403),'eDMA IRQ did not clear with actual status')
            rows.append(dict(sender=sender.side,group=group,bytes=32,sha256=hashlib.sha256(payload).hexdigest(),guards=True))
    # Read-direction body aliases differ from the outgoing ring aliases.
    for sender,peer,remote,peer_address,local in (
        (ap,cp,0x24000,0x24000,AP_DDR+0x25000),
        (cp,ap,AP_DDR+0x26000,AP_DDR+0x26000,0x27000)):
        payload=bytes(range(64));blob(peer,peer_address,payload);blob(sender,local-16,b'\x6a'*96)
        base,status,_=direct(sender,1,7,remote,local,64)
        need(sender.read(base+status)&128,'Read-direction completion absent')
        need(bytes_at(sender,local-16,96)==b'\x6a'*16+payload+b'\x6a'*16,'Body pull/guards differ')
        sender.write(base+status+12,128)
    # Actual native-style linked-list consumer: data node then phase-changing link.
    payload=bytes(range(32))
    blob(ap,AP_DDR+0x28000,payload);blob(cp,0x29000-16,b'\x55'*64)
    descriptor=AP_DDR+0x2a000
    nodes=struct.pack('<IIQQ',9,32,AP_DDR+0x28000,AP_DDR+0x29000)+struct.pack('<IIQQ',6,0,descriptor,0)
    blob(ap,descriptor,nodes)
    base,status,_=direct(ap,0,0,0,0,0,llp=descriptor)
    need(ap.read(base+status)==1 and bytes_at(cp,0x29000,32)==payload,'LLP did not copy actual data')
    ap.write(base+status+12,1)
    # A 64-bit unassigned target must abort rather than truncate to the valid low address.
    blob(cp,0x29000,b'\x33'*32)
    base,status,_=direct(ap,0,0,AP_DDR+0x28000,0x1000400029000,32)
    need(ap.read(base+status)==0x10000,'Unassigned 64-bit target did not produce abort-only status')
    need(bytes_at(cp,0x29000,32)==b'\x33'*32,'Bad high address was truncated or modified sentinel')
    ap.write(base+status+12,0x10000)
    return dict(rings=rows,independent_local_backing=True,body_pull_both_directions=True,llp_actual_bytes=True,
                upper_address_abort_not_truncated=True,original_uipc_ack_generated=False)


def p1_spi_component(ap,cp):
    base=0xf1017000
    expected=(0x22,0x10,0x04,0x00,0x0d,0xf0,0x05,0xb1)
    ids=tuple(ap.read(base+0xfe0+4*i) for i in range(8))
    need(ids==expected, 'Pinned upstream PL022 peripheral ID differs')
    ap.write(base,0x0f);ap.write(base+4,2);ap.write(base+8,0x1234)
    need(ap.read(base+0x0c)&4, 'PL022 did not deliver receive FIFO data')
    observed=ap.read(base+8)
    need(observed==0, 'No-peer PL022 unexpectedly returned nonzero data')
    offset=0x01000000;length=24*1024*1024
    ap.qtest(f'memset {AP_DDR+offset:#x} {length:#x} 0x5a')
    cp.qtest(f'memset {offset-16:#x} {length+32:#x} 0x33')
    dma_base,status,_=direct(ap,0,0,AP_DDR+offset,AP_DDR+offset,length)
    need(ap.read(dma_base+status)&1,'P1 24MiB DMA did not complete')
    need(bytes_at(cp,offset-16,16)==b'\x33'*16 and
         bytes_at(cp,offset+length,16)==b'\x33'*16,'P1 24MiB DMA changed guard bytes')
    source_hash=hashlib.sha256();target_hash=hashlib.sha256()
    for name,position,digest in (('ap-ram.bin',15*1024**3+offset,source_hash),
                                 ('cp-ram.bin',offset,target_hash)):
        fd=os.open(ap.pair/name,os.O_RDONLY|os.O_NOFOLLOW|os.O_CLOEXEC)
        try:
            before=os.fstat(fd)
            for at in range(0,length,1024*1024):
                block=os.pread(fd,min(1024*1024,length-at),position+at)
                need(len(block)==min(1024*1024,length-at),'P1 DMA backing read was short')
                digest.update(block)
            after=os.fstat(fd)
            need((before.st_dev,before.st_ino,before.st_size,before.st_mtime_ns,before.st_ctime_ns)==
                 (after.st_dev,after.st_ino,after.st_size,after.st_mtime_ns,after.st_ctime_ns),
                 'P1 DMA backing changed during readback')
        finally:os.close(fd)
    expected_hash=hashlib.sha256()
    for _ in range(24):expected_hash.update(b'\x5a'*(1024*1024))
    need(source_hash.digest()==target_hash.digest()==expected_hash.digest(),
         'P1 24MiB DMA full readback differs from the intended source')
    dma_base,status,_=direct(ap,0,0,AP_DDR+offset,AP_DDR+offset,length+1)
    need(ap.read(dma_base+status)&0x10000,'P1 DMA above 24MiB did not abort')
    need(bytes_at(cp,offset-16,16)==b'\x33'*16 and
         bytes_at(cp,offset+length,16)==b'\x33'*16,'Rejected P1 DMA changed guards')
    rejected_hash=hashlib.sha256()
    fd=os.open(ap.pair/'cp-ram.bin',os.O_RDONLY|os.O_NOFOLLOW|os.O_CLOEXEC)
    try:
        before=os.fstat(fd)
        for at in range(0,length,1024*1024):
            block=os.pread(fd,min(1024*1024,length-at),offset+at)
            need(len(block)==min(1024*1024,length-at),'Rejected P1 DMA readback was short')
            rejected_hash.update(block)
        after=os.fstat(fd)
        need((before.st_dev,before.st_ino,before.st_size,before.st_mtime_ns,before.st_ctime_ns)==
             (after.st_dev,after.st_ino,after.st_size,after.st_mtime_ns,after.st_ctime_ns),
             'P1 DMA target changed during rejected-transfer readback')
    finally:os.close(fd)
    need(rejected_hash.digest()==target_hash.digest(),'Rejected P1 DMA changed target bytes')
    ap.write(dma_base+status+12,0x10001)
    return dict(profile='virtual-p1-pl022-component-v1',base=hex(base),peripheral_id=list(ids),
                no_peer_receive=observed,dma_bytes=length,dma_full_sha256=target_hash.hexdigest(),
                over_budget_aborted=True,bootrom_protocol_verified=False,
                original_driver_binding_verified=False,physical_compatible=False)


def aif_clock(ap,cp):
    """r121: write intent plus last-written-intent test-shim readback; no hw reset/clock/IRQ claim."""
    need(ap.side=='ap' and cp.side=='cp','AIF clock component requires the native AP endpoint')
    base=0xf3402020;window=base-7;accepted=[];reads=[];denials=[]
    suffix={1:'b',2:'w',4:'l',8:'q'}
    for offset in range(11):
        for size in (1,2,4,8):
            address=window+offset
            if offset==7 and size==4:
                for value in (1,0,0xa55a31c7):
                    ap.qtest(f'writel {address:#x} {value:#x}')
                    accepted.append(dict(address=hex(address),value=hex(value)))
                    before=(ap.out/'ap.stderr').stat().st_size
                    got=ap.read(address)
                    text=(ap.out/'ap.stderr').read_bytes()[before:].decode(errors='replace')
                    need(got==value and 'op=intent-read' in text and 'result=0' in text and 'read_response_known=0' in text,
                         f'AIF test-shim readback differs: got {got:#x} expected {value:#x} log={text[-1000:]}')
                    reads.append(dict(address=hex(address),value=hex(got),expected=hex(value)))
                continue
            for operation in ('read','write'):
                command=f'{operation}{suffix[size]} {address:#x}'
                if operation=='write':command+=f' {0x5a000000+offset*16+size:#x}'
                before=(ap.out/'ap.stderr').stat().st_size
                ap.qtest(command)
                text=(ap.out/'ap.stderr').read_bytes()[before:].decode(errors='replace')
                need('CP_AIF_CLOCK' in text and re.search(r'result=[1-9][0-9]*',text),
                     'AIF invalid access did not leave an actual rejection: '+command+' '+text[-1000:])
                denials.append(dict(command=command,raw_log=text))
    return dict(profile='aif-clock-intent-v2',native_ap_only=True,
                window=hex(base),reject_prefix=[hex(window),7],aligned_bytes=4,
                accepted_writes=accepted,accepted_reads=reads,
                rejected_accesses=len(denials),readback_model='last-written-intent-test-shim',
                read_response_known=False,readback_hardware_verified=False,
                clock_started_verified=False,irq_generated=False,ready_or_ack=False,
                original_ap_consumption_verified=False,physical_compatible=False)


def dfs_transactions(cp):
    dfs=0xf1388f48
    cp.write(dfs+4,0x101)
    if cp.command('query-status').get('running') is not False:
        raise QtestTransportError('CP DFS fixture must start paused')
    running=False
    try:
        cp.command('cont');running=True
        if cp.command('query-status').get('running') is not True:
            raise QtestTransportError('CP DFS virtual clock did not start')
        for target in (0x102,3):
            cp.write(dfs,0x101)
            need(not (cp.read(dfs+16)&0x100),'CP DFS set busy before trigger')
            cp.write(dfs+12,target);cp.write(dfs+8,1)
            need(cp.read(dfs+16)&0x100,'CP DFS did not enter virtual busy')
            cp.qtest('clock_step 1000000')
            need(cp.read(dfs)==1 and cp.read(dfs+16)==(target&0xff),
                 'CP DFS virtual completion/readback differs')
    finally:
        if running:
            cp.command('stop')
            if cp.command('query-status').get('running') is not False:
                raise QtestTransportError('CP DFS fixture did not restore paused state')


def pll_transactions(cp):
    base=0xf1388100;lock=1<<24;on=1<<27;prepare=1<<28;delay=1000
    config=0x16b00;pending=config|prepare|on;locked=pending|lock
    if cp.command('query-status').get('running') is not False:
        raise QtestTransportError('CP PLL fixture must start paused')
    running=False
    try:
        cp.command('cont');running=True
        cp.write(base,lock);cp.qtest(f'clock_step {delay}')
        need(cp.read(base)==0,'Guest directly wrote PLL lock/ready')
        cp.write(base,on);cp.qtest(f'clock_step {delay}')
        need(cp.read(base)==on,'PLL completed without PREPARE')
        cp.write(base,on|prepare);cp.qtest(f'clock_step {delay}')
        need(cp.read(base)==on|prepare,'PLL completed without the original on sequence')
        cp.write(base,0)
        cp.write(base,config);cp.write(base,config|prepare);cp.write(base,pending)
        need(cp.read(base)==pending,'PLL did not enter pending with configuration intact')
        cp.qtest(f'clock_step {delay}')
        need(cp.read(base)==locked,'PLL virtual lock did not publish 0x19016b00')
        cp.write(base,locked)
        need(cp.read(base)==locked,'RMW did not preserve an already-published lock')
        cp.write(base,config|prepare);cp.qtest(f'clock_step {delay}')
        need(cp.read(base)==config|prepare,'PLL off did not clear completed lock')
        cp.write(base,pending)
        need(cp.read(base)==pending,'PLL did not restart after off')
        cp.write(base,config|prepare);cp.qtest(f'clock_step {delay}')
        need(cp.read(base)==config|prepare,'Off did not cancel pending lock')
        cp.write(base,pending);cp.write(base,pending^0x100);cp.qtest(f'clock_step {delay}')
        need(cp.read(base)==(pending^0x100),'Reconfigure did not cancel pending lock')
        for index in range(5):cp.write(base+4*index,0)
        configs=[0x2000+4*index for index in range(5)]
        for index,value in enumerate(configs):
            address=base+4*index
            cp.write(address,value);cp.write(address,value|prepare)
            cp.write(address,value|prepare|on)
        cp.qtest(f'clock_step {delay}')
        family=[cp.read(base+4*index) for index in range(5)]
        need(family==[value|prepare|on|lock for value in configs],
             'Five PLL words did not complete independently')
        cp.write(base+4,configs[1]|prepare)
        need(cp.read(base+4)==configs[1]|prepare and cp.read(base+8)==family[2],
             'PLL1 off polluted independent PLL2 state')
        for index in range(5):cp.write(base+4*index,0)
    finally:
        if running:
            cp.command('stop')
            if cp.command('query-status').get('running') is not False:
                raise QtestTransportError('CP PLL fixture did not restore paused state')
    return dict(direct_lock_write_ignored=True,on_prerequisite_required=True,
                pending_off_cancelled=True,pending_reconfigure_cancelled=True,
                completed_off_clears_lock=True,five_words_independent=True,
                pending_value=pending,locked_value=locked,family_locked_values=family,
                virtual_delay_ns=delay,physical_timing_calibrated=False,irq_generated=False)


def htp_reg5d4_transactions(cp):
    base=0xf54005d4
    before_write=rejected(cp,base,'CP_HTP')
    values=(1,4,0x10,0x100,0x400,0x1000,0x4000)
    for value in values:
        cp.write(base,value)
        need(cp.read(base)==value,'HTP +0x5d4 original write/read sequence differs')
    upper=rejected(cp,base+4,'CP_HTP')
    need(cp.read(base)==values[-1],'HTP unknown-neighbor read changed +0x5d4')
    cp.write(base,0xdeadbeef)
    need(cp.read(base)==0xdeadbeef,'HTP +0x5d4 is not a full 32-bit latch')

    second=0xf54005e4
    second_before_write=rejected(cp,second,'CP_HTP')
    second_values=(1,4,0x10,0x40)
    for value in second_values:
        cp.write(second,value)
        need(cp.read(second)==value,'HTP +0x5e4 original write/read sequence differs')
    second_upper=rejected(cp,second+4,'CP_HTP')
    need(cp.read(second)==second_values[-1],'HTP unknown-neighbor read changed +0x5e4')
    cp.write(second,0x90abcdef)
    need(cp.read(second)==0x90abcdef,'HTP +0x5e4 is not a full 32-bit latch')
    need(cp.read(base)==0xdeadbeef,'HTP +0x5e4 polluted +0x5d4')

    third=0xf5400dd4
    third_before_write=rejected(cp,third,'CP_HTP')
    third_values=(1,0x10)
    for value in third_values:
        cp.write(third,value)
        need(cp.read(third)==value,'HTP +0xdd4 original write/read sequence differs')
    third_upper=rejected(cp,third+4,'CP_HTP')
    need(cp.read(third)==third_values[-1],'HTP unknown-neighbor read changed +0xdd4')
    cp.write(third,0x13579bdf)
    need(cp.read(third)==0x13579bdf,'HTP +0xdd4 is not a full 32-bit latch')
    need(cp.read(base)==0xdeadbeef and cp.read(second)==0x90abcdef,
         'HTP +0xdd4 polluted an earlier observed word')

    fourth=0xf5400dd0
    fourth_before_write=rejected(cp,fourth,'CP_HTP')
    cp.write(fourth,1)
    need(cp.read(fourth)==1,'HTP +0xdd0 original write/read sequence differs')
    fourth_lower=rejected(cp,fourth-4,'CP_HTP')
    need(cp.read(fourth)==1,'HTP unknown-neighbor read changed +0xdd0')
    need(cp.read(third)==0x13579bdf,'HTP +0xdd0 polluted its upper neighbor +0xdd4')
    cp.write(fourth,0x2468ace0)
    need(cp.read(fourth)==0x2468ace0,'HTP +0xdd0 is not a full 32-bit latch')
    need(cp.read(base)==0xdeadbeef and cp.read(second)==0x90abcdef and
         cp.read(third)==0x13579bdf,'HTP +0xdd0 polluted an earlier observed word')

    fifth=0xf54005d0
    fifth_before_write=rejected(cp,fifth,'CP_HTP')
    cp.write(fifth,1)
    need(cp.read(fifth)==1,'HTP +0x5d0 original write/read sequence differs')
    fifth_lower=rejected(cp,fifth-4,'CP_HTP')
    need(cp.read(fifth)==1,'HTP unknown-neighbor read changed +0x5d0')
    need(cp.read(base)==0xdeadbeef,'HTP +0x5d0 polluted its upper neighbor +0x5d4')
    cp.write(fifth,0x0f0f0f0f)
    need(cp.read(fifth)==0x0f0f0f0f,'HTP +0x5d0 is not a full 32-bit latch')
    need(cp.read(base)==0xdeadbeef and cp.read(second)==0x90abcdef and
         cp.read(third)==0x13579bdf and cp.read(fourth)==0x2468ace0,
         'HTP +0x5d0 polluted an earlier observed word')

    sixth=0xf54005e0
    sixth_before_write=rejected(cp,sixth,'CP_HTP')
    cp.write(sixth,1)
    need(cp.read(sixth)==1,'HTP +0x5e0 original write/read sequence differs')
    sixth_lower=rejected(cp,sixth-4,'CP_HTP')
    need(cp.read(sixth)==1,'HTP unknown-neighbor read changed +0x5e0')
    need(cp.read(second)==0x90abcdef,'HTP +0x5e0 polluted its upper neighbor +0x5e4')
    cp.write(sixth,0x33cc55aa)
    need(cp.read(sixth)==0x33cc55aa,'HTP +0x5e0 is not a full 32-bit latch')
    need(cp.read(base)==0xdeadbeef and cp.read(second)==0x90abcdef and
         cp.read(third)==0x13579bdf and cp.read(fourth)==0x2468ace0 and
         cp.read(fifth)==0x0f0f0f0f,'HTP +0x5e0 polluted an earlier observed word')

    seventh=0xf5408038
    initial=cp.read(seventh)
    need(initial==0,'FRC RTG2 functional initial value differs')
    cp.write(seventh,initial|0x4000)
    need(cp.read(seventh)==0x4000,'FRC RTG2 bit14 set path differs')
    # r66: 0x8034 is an accepted opaque configuration word, not a rejected neighbour.
    seventh_lower=cp.read(seventh-4)
    need(seventh_lower==0,'0x8034 initial value differs')
    seventh_upper=rejected(cp,seventh+4,'CP_HTP')
    unsupported_write=rejected_write(cp,seventh,0x4001,'CP_HTP')
    need(cp.read(seventh)==0x4000,'FRC RTG2 unsupported write changed bit14')
    current=cp.read(seventh)
    cp.write(seventh,current&~0x4000)
    need(cp.read(seventh)==0,'FRC RTG2 bit14 clear path differs')
    need(cp.read(base)==0xdeadbeef and cp.read(second)==0x90abcdef and
         cp.read(third)==0x13579bdf and cp.read(fourth)==0x2468ace0 and
         cp.read(fifth)==0x0f0f0f0f and cp.read(sixth)==0x33cc55aa,
         'FRC RTG2 polluted an earlier observed word')

    # r66: opaque 0x8030/0x8034 configuration words and the expanded 0x8038 mask.
    r8030=seventh-8
    r8034=seventh-4
    logfile=cp.out/(cp.side+'.stderr');before=logfile.stat().st_size
    reg803x_lower=cp.read(r8030-4)
    # 0x803c is inside the window but rejected by the core; only the lower and
    # unaligned addresses must produce no core log at all.
    reg803x_upper=rejected(cp,seventh+4,'CP_HTP')
    reg803x_unaligned=cp.read(r8030+1)
    segment=logfile.read_bytes()[before:].decode(errors='replace')
    need('offset=0x7a6c ' not in segment and 'offset=0x7a71 ' not in segment,
         'The 0x803x configuration window leaked onto a lower or unaligned word')
    # b746e0: bit22 clear, then bit25 set; prove a set bit22 can be cleared too.
    need(cp.read(r8030)==0,'0x8030 initial value differs')
    cp.write(r8030,0)
    need(cp.read(r8030)==0,'0x8030 bit22 clear differs')
    cp.write(r8030,0x02000000)
    need(cp.read(r8030)==0x02000000,'0x8030 bit25 set differs')
    cp.write(r8030,0x02000000)
    need(cp.read(r8030)==0x02000000,'0x8030 bit22 second clear differs')
    reg8030_bad_writes=[rejected_write(cp,r8030,1,'CP_HTP'),
                        rejected_write(cp,r8030,0x00800000,'CP_HTP'),
                        rejected_write(cp,r8030,0x80000000,'CP_HTP')]
    need(cp.read(r8030)==0x02000000,'0x8030 rejected write changed configuration')
    # b74708: bit21 then bit24.
    need(cp.read(r8034)==0,'0x8034 initial value differs')
    cp.write(r8034,0x00200000)
    need(cp.read(r8034)==0x00200000,'0x8034 bit21 set differs')
    cp.write(r8034,0x01200000)
    need(cp.read(r8034)==0x01200000,'0x8034 bit24 set differs')
    reg8034_bad_writes=[rejected_write(cp,r8034,1,'CP_HTP'),
                        rejected_write(cp,r8034,0x00400000,'CP_HTP'),
                        rejected_write(cp,r8034,0x80000000,'CP_HTP')]
    need(cp.read(r8034)==0x01200000,'0x8034 rejected write changed configuration')
    # b74730: old bit14 base, then bit15 and bit16.
    need(cp.read(seventh)==0,'0x8038 initial value differs')
    cp.write(seventh,0x00004000)
    need(cp.read(seventh)==0x00004000,'0x8038 bit14 base differs')
    cp.write(seventh,0x0000c000)
    need(cp.read(seventh)==0x0000c000,'0x8038 bit15 set differs')
    cp.write(seventh,0x0001c000)
    need(cp.read(seventh)==0x0001c000,'0x8038 bit16 set differs')
    reg8038_bad_writes=[rejected_write(cp,seventh,1,'CP_HTP'),
                        rejected_write(cp,seventh,0x00020000,'CP_HTP'),
                        rejected_write(cp,seventh,0x80000000,'CP_HTP')]
    need(cp.read(seventh)==0x0001c000,'0x8038 rejected write changed configuration')
    cp.write(seventh,0)
    need(cp.read(seventh)==0,'0x8038 clear after r66 checks differs')
    reg8030_result=dict(mask=0x02400000,value=0x02000000,bit22_clear=True,bit25_set=True,
                        unsupported_writes_rejected=reg8030_bad_writes,
                        physical_reset_known=False,ready_or_ack=False)
    reg8034_result=dict(mask=0x01200000,value=0x01200000,bit21_set=True,bit24_set=True,
                        unsupported_writes_rejected=reg8034_bad_writes,
                        physical_reset_known=False,ready_or_ack=False)
    reg8038_result=dict(mask=0x0001c000,value=0x0001c000,bit14_base=True,bit15_16_set=True,
                        unsupported_writes_rejected=reg8038_bad_writes,
                        physical_reset_known=False,ready_or_ack=False)
    reg803x_neighbors=dict(lower=reg803x_lower,upper=reg803x_upper,unaligned=reg803x_unaligned,
                           physical_reset_known=False,ready_or_ack=False)

    eighth=0xf5411000
    need(cp.read(eighth)==0,'MTG_SEL functional initial value differs')
    for mode in (0,1,2,3):
        cp.write(eighth,mode)
        need(cp.read(eighth)==mode,'MTG_SEL mode readback differs')
    eighth_lower=rejected(cp,eighth-4,'CP_HTP')
    eighth_upper=rejected(cp,eighth+4,'CP_HTP')
    mtg_sel_bad_write=rejected_write(cp,eighth,4,'CP_HTP')
    need(cp.read(eighth)==3,'MTG_SEL unsupported write changed mode3')
    need(cp.read(seventh)==0 and cp.read(base)==0xdeadbeef and
         cp.read(second)==0x90abcdef and cp.read(third)==0x13579bdf and
         cp.read(fourth)==0x2468ace0 and cp.read(fifth)==0x0f0f0f0f and
         cp.read(sixth)==0x33cc55aa,'MTG_SEL polluted an earlier observed word')

    ninth=0xf5411010
    ninth_before=rejected(cp,ninth,'CP_HTP')
    cp.write(ninth,0x1b7e47)
    need(cp.read(ninth)==0x1b7e47,'MTG_SEL_HD_PERIOD original write/readback differs')
    ninth_lower=rejected(cp,ninth-4,'CP_HTP')
    period24=ninth+4
    period24_before=rejected(cp,period24,'CP_HTP')
    cp.write(period24,0x225dd9)
    need(cp.read(period24)==0x225dd9,'MTG_SEL_24_PERIOD original write/readback differs')
    period24_upper=rejected(cp,period24+4,'CP_HTP')
    period24_upper_write=rejected_write(cp,period24+4,0,'CP_HTP')
    need(cp.read(ninth)==0x1b7e47,'MTG_SEL_HD_PERIOD neighbor access changed its value')
    cp.write(ninth,0xa5c35a7e)
    need(cp.read(ninth)==0xa5c35a7e,'MTG_SEL_HD_PERIOD is not a full 32-bit latch')
    cp.write(period24,0x5aa5c33c)
    need(cp.read(period24)==0x5aa5c33c,'MTG_SEL_24_PERIOD is not a full 32-bit latch')
    need(cp.read(ninth)==0xa5c35a7e and cp.read(period24)==0x5aa5c33c and
         cp.read(eighth)==3 and cp.read(seventh)==0 and
         cp.read(base)==0xdeadbeef and cp.read(second)==0x90abcdef and
         cp.read(third)==0x13579bdf and cp.read(fourth)==0x2468ace0 and
         cp.read(fifth)==0x0f0f0f0f and cp.read(sixth)==0x33cc55aa,
         'MTG_SEL_HD_PERIOD polluted an earlier observed word')

    refdet=0xf5410004
    need(cp.read(refdet)==0,'MTG_REF_DET functional initial value differs')
    current=cp.read(refdet)
    cp.write(refdet,(current&~0x3)|1)
    need(cp.read(refdet)==1,'MTG_REF_DET selector0 RMW differs')
    current=cp.read(refdet)
    cp.write(refdet,(current&~(0x3<<8))|(2<<8))
    need(cp.read(refdet)==0x201,'MTG_REF_DET selector1 RMW differs')
    current=cp.read(refdet)
    cp.write(refdet,(current&~(0x3<<16))|(1<<16))
    need(cp.read(refdet)==0x10201,'MTG_REF_DET selector2 RMW differs')
    # r69: refdet-4 is the 0xf5410000 strobe word (core 0xfa40, mask bit0): reads are legal now,
    # so the lower-word guard keeps a real core rejection of an illegal bit instead.
    refdet_lower=rejected_write(cp,refdet-4,0x2,'CP_HTP')
    refhd=refdet+4
    refhd_before=rejected(cp,refhd,'CP_HTP')
    cp.write(refhd,0x1b7e47)
    need(cp.read(refhd)==0x1b7e47,'MTG_REF_HD original write/readback differs')
    ref24=refhd+4
    ref24_before=rejected(cp,ref24,'CP_HTP')
    cp.write(ref24,0x225dd9)
    need(cp.read(ref24)==0x225dd9,'MTG_REF_24 original write/readback differs')
    ref24_upper=rejected(cp,ref24+4,'CP_HTP')
    ref24_upper_write=rejected_write(cp,ref24+4,0,'CP_HTP')
    refdet_bad_write=rejected_write(cp,refdet,0x10211,'CP_HTP')
    need(cp.read(refdet)==0x10201 and cp.read(refhd)==0x1b7e47 and
         cp.read(ref24)==0x225dd9,
         'MTG_REF_DET/HD/24 rejected access changed configuration')
    cp.write(refhd,0xc35aa55c)
    need(cp.read(refhd)==0xc35aa55c,'MTG_REF_HD is not a full 32-bit latch')
    cp.write(ref24,0x3cc55aa3)
    need(cp.read(ref24)==0x3cc55aa3,'MTG_REF_24 is not a full 32-bit latch')
    need(cp.read(ninth)==0xa5c35a7e and cp.read(period24)==0x5aa5c33c and
         cp.read(refdet)==0x10201 and cp.read(refhd)==0xc35aa55c and
         cp.read(ref24)==0x3cc55aa3 and cp.read(eighth)==3 and cp.read(seventh)==0 and
         cp.read(base)==0xdeadbeef and cp.read(second)==0x90abcdef and
         cp.read(third)==0x13579bdf and cp.read(fourth)==0x2468ace0 and
         cp.read(fifth)==0x0f0f0f0f and cp.read(sixth)==0x33cc55aa,
         'MTG_REF_HD polluted an earlier observed word')

    recvsel=0xf5410210
    need(cp.read(recvsel)==0,'MTG_CDC_RECV_SEL functional initial value differs')
    current=cp.read(recvsel)
    cp.write(recvsel,(current&~0xf)|1)
    need(cp.read(recvsel)==1,'MTG_CDC_RECV_SEL normal RMW value differs')
    cp.write(recvsel,0xf)
    need(cp.read(recvsel)==0xf,'MTG_CDC_RECV_SEL low-four-bit readback differs')
    need(cp.read(recvsel-4)==0,'MTG_CDC_AUD_OFST below RECV_SEL differs before its own block')
    recvofst=recvsel+4
    need(cp.read(recvofst)==0,'MTG_CDC_RECV_OFST functional initial value differs')
    cp.write(recvofst,0)
    need(cp.read(recvofst)==0,'MTG_CDC_RECV_OFST normal zero write/readback differs')
    cp.write(recvofst,0x003fffff)
    need(cp.read(recvofst)==0x003fffff,'MTG_CDC_RECV_OFST low-22-bit readback differs')
    cp.write(recvofst,0x803fffff)
    need(cp.read(recvofst)==0x803fffff,'MTG_CDC_RECV_OFST bit31 readback differs')
    recvofst_upper=rejected(cp,recvofst+4,'CP_HTP')
    recvofst_upper_write=rejected_write(cp,recvofst+4,0,'CP_HTP')
    recvofst_bad_write=rejected_write(cp,recvofst,0x80400000,'CP_HTP')
    recvsel_bad_write=rejected_write(cp,recvsel,0x11,'CP_HTP')
    need(cp.read(recvsel)==0xf and cp.read(recvofst)==0x803fffff,
         'MTG_CDC_RECV_SEL/OFST rejected write changed configuration')
    need(cp.read(ninth)==0xa5c35a7e and cp.read(period24)==0x5aa5c33c and
         cp.read(refdet)==0x10201 and cp.read(refhd)==0xc35aa55c and
         cp.read(ref24)==0x3cc55aa3 and cp.read(eighth)==3 and cp.read(seventh)==0 and
         cp.read(base)==0xdeadbeef and cp.read(second)==0x90abcdef and
         cp.read(third)==0x13579bdf and cp.read(fourth)==0x2468ace0 and
         cp.read(fifth)==0x0f0f0f0f and cp.read(sixth)==0x33cc55aa,
         'MTG_CDC_RECV_SEL polluted an earlier observed word')

    recvperiod=0xf5410a30
    need(cp.read(recvperiod)==0,'MTG_SYN_RECV_PERIOD functional initial value differs')
    current=cp.read(recvperiod)
    cp.write(recvperiod,(current&~0x003fffff)|0x000dbf23)
    need(cp.read(recvperiod)==0x000dbf23,'MTG_SYN_RECV_PERIOD normal RMW value differs')
    cp.write(recvperiod,0x003fffff)
    need(cp.read(recvperiod)==0x003fffff,'MTG_SYN_RECV_PERIOD low-22-bit readback differs')
    cp.write(recvperiod,0x803fffff)
    need(cp.read(recvperiod)==0x803fffff,'MTG_SYN_RECV_PERIOD bit31 set/readback differs')
    cp.write(recvperiod,0x003fffff)
    need(cp.read(recvperiod)==0x003fffff,'MTG_SYN_RECV_PERIOD bit31 clear/readback differs')
    need(cp.read(recvperiod-4)==0,'MTG_SYN_AUD_HALFPERIOD below RECV_PERIOD differs before its own block')
    recvwindow=recvperiod+4
    need(cp.read(recvwindow)==0,'MTG_SYN_RECV_WINDOW functional initial value differs')
    current=cp.read(recvwindow)
    cp.write(recvwindow,(current&~0x003fffff)|2)
    need(cp.read(recvwindow)==2,'MTG_SYN_RECV_WINDOW normal RMW value differs')
    cp.write(recvwindow,0x003fffff)
    need(cp.read(recvwindow)==0x003fffff,'MTG_SYN_RECV_WINDOW low-22-bit readback differs')
    recvhsmode=recvwindow+4
    need(cp.read(recvhsmode)==0,'MTG_SYN_RECV_HSMODE functional initial value differs')
    current=cp.read(recvhsmode)
    cp.write(recvhsmode,current&~0x003f003f)
    need(cp.read(recvhsmode)==0,'MTG_SYN_RECV_HSMODE normal zero RMW differs')
    cp.write(recvhsmode,0x3f)
    need(cp.read(recvhsmode)==0x3f,'MTG_SYN_RECV_HSMODE low-six-bit readback differs')
    cp.write(recvhsmode,0x003f003f)
    need(cp.read(recvhsmode)==0x003f003f,'MTG_SYN_RECV_HSMODE high-field readback differs')
    recvhsperiod=recvhsmode+4
    need(cp.read(recvhsperiod)==0,'MTG_SYN_RECV_HSPERIOD functional initial value differs')
    current=cp.read(recvhsperiod)
    cp.write(recvhsperiod,(current&~0x003fffff)|0x000dbf23)
    need(cp.read(recvhsperiod)==0x000dbf23,'MTG_SYN_RECV_HSPERIOD normal RMW value differs')
    cp.write(recvhsperiod,0x003fffff)
    need(cp.read(recvhsperiod)==0x003fffff,'MTG_SYN_RECV_HSPERIOD low-22-bit readback differs')
    recvhsperiod_upper=rejected(cp,recvhsperiod+4,'CP_HTP')
    recvhsperiod_upper_write=rejected_write(cp,recvhsperiod+4,0,'CP_HTP')
    recvhsperiod_bad_write=rejected_write(cp,recvhsperiod,0x00400000,'CP_HTP')
    recvhsmode_bad_write=rejected_write(cp,recvhsmode,0x40,'CP_HTP')
    recvwindow_bad_write=rejected_write(cp,recvwindow,0x00400000,'CP_HTP')
    recvperiod_bad_write=rejected_write(cp,recvperiod,0x00400000,'CP_HTP')
    need(cp.read(recvperiod)==0x003fffff and cp.read(recvwindow)==0x003fffff and
         cp.read(recvhsmode)==0x003f003f and cp.read(recvhsperiod)==0x003fffff,
         'MTG_SYN_RECV_PERIOD/WINDOW/HSMODE/HSPERIOD rejected write changed configuration')
    need(cp.read(ninth)==0xa5c35a7e and cp.read(period24)==0x5aa5c33c and
         cp.read(refdet)==0x10201 and cp.read(refhd)==0xc35aa55c and
         cp.read(ref24)==0x3cc55aa3 and cp.read(recvsel)==0xf and
         cp.read(recvofst)==0x803fffff and cp.read(eighth)==3 and cp.read(seventh)==0 and
         cp.read(base)==0xdeadbeef and cp.read(second)==0x90abcdef and
         cp.read(third)==0x13579bdf and cp.read(fourth)==0x2468ace0 and
         cp.read(fifth)==0x0f0f0f0f and cp.read(sixth)==0x33cc55aa,
         'MTG_SYN_RECV_PERIOD polluted an earlier observed word')

    finv1=0xf5410808
    need(cp.read(finv1)==0,'MTG_SYN_FINV_1 functional initial value differs')
    current=cp.read(finv1)
    cp.write(finv1,current&~0x00100000)
    need(cp.read(finv1)==0,'MTG_SYN_FINV_1 normal finv-zero RMW differs')
    cp.write(finv1,0x00100000)
    need(cp.read(finv1)==0x00100000,'MTG_SYN_FINV_1 bit20 set/readback differs')
    cp.write(finv1,0)
    need(cp.read(finv1)==0,'MTG_SYN_FINV_1 bit20 clear/readback differs')
    # r63: bit0 is a group bit (IIF0); bit2 stays outside the mask.
    finv1_bad_write=rejected_write(cp,finv1,4,'CP_HTP')
    need(cp.read(finv1)==0,'MTG_SYN_FINV_1 rejected write changed configuration')

    async0=finv1+4
    need(cp.read(async0)==0,'MTG_SYN_ASYNC_0 functional initial value differs')
    current=cp.read(async0)
    cp.write(async0,current&~0x01000000)
    need(cp.read(async0)==0,'MTG_SYN_ASYNC_0 normal async-zero RMW differs')
    cp.write(async0,0x01000000)
    need(cp.read(async0)==0x01000000,'MTG_SYN_ASYNC_0 bit24 set/readback differs')
    cp.write(async0,0)
    need(cp.read(async0)==0,'MTG_SYN_ASYNC_0 bit24 clear/readback differs')
    async0_bad_write=rejected_write(cp,async0,0x00100000,'CP_HTP')
    need(cp.read(async0)==0,'MTG_SYN_ASYNC_0 bit20 was incorrectly accepted')

    async1=async0+4
    need(cp.read(async1)==0,'MTG_SYN_ASYNC_1 functional initial value differs')
    current=cp.read(async1)
    cp.write(async1,current&~0x00100000)
    need(cp.read(async1)==0,'MTG_SYN_ASYNC_1 normal async-zero RMW differs')
    cp.write(async1,0x00100000)
    need(cp.read(async1)==0x00100000,'MTG_SYN_ASYNC_1 bit20 set/readback differs')
    cp.write(async1,0)
    need(cp.read(async1)==0,'MTG_SYN_ASYNC_1 bit20 clear/readback differs')
    async1_bad_write=rejected_write(cp,async1,4,'CP_HTP')

    async2=async1+4
    need(cp.read(async2)==0,'MTG_SYN_ASYNC_2 functional initial value differs')
    current=cp.read(async2)
    cp.write(async2,current&~0x01000000)
    need(cp.read(async2)==0,'MTG_SYN_ASYNC_2 normal async-zero RMW differs')
    cp.write(async2,0x01000000)
    need(cp.read(async2)==0x01000000,'MTG_SYN_ASYNC_2 bit24 set/readback differs')
    cp.write(async2,0)
    need(cp.read(async2)==0,'MTG_SYN_ASYNC_2 bit24 clear/readback differs')
    # r67: 0x818 is a real zero-valued VPH_PNL configuration word, not an unknown neighbour.
    async2_upper=cp.read(async2+4)
    need(async2_upper==0,'0x818 initial value differs')
    cp.write(async2+4,0)
    async2_upper_write=True
    async2_bad_write=rejected_write(cp,async2,0x00100000,'CP_HTP')
    need(cp.read(finv1)==0 and cp.read(async0)==0 and cp.read(async1)==0 and
         cp.read(async2)==0,
         'MTG_SYN_FINV_1/ASYNC_0/ASYNC_1/ASYNC_2 rejected write changed configuration')

    dmyvbb0period=0xf5410900
    need(cp.read(dmyvbb0period)==0,'MTG_SYN_DMYVBB0_PERIOD functional initial value differs')
    current=cp.read(dmyvbb0period)
    cp.write(dmyvbb0period,(current&~0x03ffffff)|0x000dbf23)
    need(cp.read(dmyvbb0period)==0x000dbf23,'MTG_SYN_DMYVBB0_PERIOD normal RMW value differs')
    cp.write(dmyvbb0period,0x800dbf23)
    need(cp.read(dmyvbb0period)==0x800dbf23,'MTG_SYN_DMYVBB0_PERIOD normal bit31 readback differs')
    cp.write(dmyvbb0period,0x83ffffff)
    need(cp.read(dmyvbb0period)==0x83ffffff,'MTG_SYN_DMYVBB0_PERIOD bit31 and low-26-bit readback differs')
    cp.write(dmyvbb0period,0x03ffffff)
    need(cp.read(dmyvbb0period)==0x03ffffff,'MTG_SYN_DMYVBB0_PERIOD bit31 clear readback differs')
    dmyvbb0period_lower=rejected(cp,dmyvbb0period-4,'CP_HTP')
    dmyvbb0period_lower_write=rejected_write(cp,dmyvbb0period-4,0,'CP_HTP')
    dmyvbb0period_bad_write=rejected_write(cp,dmyvbb0period,0x04000000,'CP_HTP')

    dmyvbb0window=dmyvbb0period+4
    need(cp.read(dmyvbb0window)==0,'MTG_SYN_DMYVBB0_WINDOW functional initial value differs')
    current=cp.read(dmyvbb0window)
    cp.write(dmyvbb0window,(current&~0x03ffffff)|2)
    need(cp.read(dmyvbb0window)==2,'MTG_SYN_DMYVBB0_WINDOW normal RMW value differs')
    cp.write(dmyvbb0window,0x03ffffff)
    need(cp.read(dmyvbb0window)==0x03ffffff,'MTG_SYN_DMYVBB0_WINDOW low-26-bit readback differs')
    dmyvbb0window_bad_write=rejected_write(cp,dmyvbb0window,0x04000000,'CP_HTP')

    dmyvbb0hsmode=dmyvbb0window+4
    need(cp.read(dmyvbb0hsmode)==0,'MTG_SYN_DMYVBB0_HSMODE functional initial value differs')
    current=cp.read(dmyvbb0hsmode)
    cp.write(dmyvbb0hsmode,current&~0x003f003f)
    need(cp.read(dmyvbb0hsmode)==0,'MTG_SYN_DMYVBB0_HSMODE normal zero RMW differs')
    cp.write(dmyvbb0hsmode,0x3f)
    need(cp.read(dmyvbb0hsmode)==0x3f,'MTG_SYN_DMYVBB0_HSMODE low-six-bit readback differs')
    cp.write(dmyvbb0hsmode,0x003f003f)
    need(cp.read(dmyvbb0hsmode)==0x003f003f,'MTG_SYN_DMYVBB0_HSMODE high-field readback differs')
    dmyvbb0hsmode_bad_write=rejected_write(cp,dmyvbb0hsmode,0x00400040,'CP_HTP')

    dmyvbb0hsperiod=dmyvbb0hsmode+4
    need(cp.read(dmyvbb0hsperiod)==0,'MTG_SYN_DMYVBB0_HSPERIOD functional initial value differs')
    current=cp.read(dmyvbb0hsperiod)
    cp.write(dmyvbb0hsperiod,(current&~0x03ffffff)|0x000dbf23)
    need(cp.read(dmyvbb0hsperiod)==0x000dbf23,'MTG_SYN_DMYVBB0_HSPERIOD normal RMW value differs')
    cp.write(dmyvbb0hsperiod,0x03ffffff)
    need(cp.read(dmyvbb0hsperiod)==0x03ffffff,'MTG_SYN_DMYVBB0_HSPERIOD low-26-bit readback differs')
    # r67: 0x910 is DMYVBB1_PERIOD, an accepted configuration word.
    dmyvbb0hsperiod_upper=cp.read(dmyvbb0hsperiod+4)
    need(dmyvbb0hsperiod_upper==0,'DMYVBB1_PERIOD initial value differs')
    cp.write(dmyvbb0hsperiod+4,0)
    dmyvbb0hsperiod_upper_write=True
    dmyvbb0hsperiod_bad_write=rejected_write(cp,dmyvbb0hsperiod,0x04000000,'CP_HTP')
    need(cp.read(dmyvbb0period)==0x03ffffff and cp.read(dmyvbb0window)==0x03ffffff and
         cp.read(dmyvbb0hsmode)==0x003f003f and cp.read(dmyvbb0hsperiod)==0x03ffffff and
         cp.read(finv1)==0 and cp.read(async0)==0 and cp.read(async1)==0 and
         cp.read(async2)==0,
         'MTG_SYN_DMYVBB0_PERIOD/WINDOW/HSMODE/HSPERIOD rejected access changed configuration')
    need(cp.read(ninth)==0xa5c35a7e and cp.read(period24)==0x5aa5c33c and
         cp.read(refdet)==0x10201 and cp.read(refhd)==0xc35aa55c and
         cp.read(ref24)==0x3cc55aa3 and cp.read(recvsel)==0xf and
         cp.read(recvofst)==0x803fffff and cp.read(recvperiod)==0x003fffff and
         cp.read(recvwindow)==0x003fffff and cp.read(recvhsmode)==0x003f003f and
         cp.read(recvhsperiod)==0x003fffff and cp.read(eighth)==3 and cp.read(seventh)==0 and
         cp.read(base)==0xdeadbeef and cp.read(second)==0x90abcdef and
         cp.read(third)==0x13579bdf and cp.read(fourth)==0x2468ace0 and
         cp.read(fifth)==0x0f0f0f0f and cp.read(sixth)==0x33cc55aa,
         'MTG_SYN_FINV_1/ASYNC_0/ASYNC_1/DMYVBB0_PERIOD/WINDOW/HSMODE/HSPERIOD polluted an earlier observed word')

    abbsel=0xf5410200
    need(cp.read(abbsel)==0,'MTG_CDC_ABB_SEL functional initial value differs')
    current=cp.read(abbsel)
    cp.write(abbsel,(current&~0xf)|1)
    need(cp.read(abbsel)==1,'MTG_CDC_ABB_SEL normal RMW value differs')
    cp.write(abbsel,0xf)
    need(cp.read(abbsel)==0xf,'MTG_CDC_ABB_SEL low-four-bit readback differs')
    abbsel_lower=rejected(cp,abbsel-4,'CP_HTP')
    abbofst=abbsel+4
    need(cp.read(abbofst)==0,'MTG_CDC_ABB_OFST functional initial value differs')
    cp.write(abbofst,0)
    need(cp.read(abbofst)==0,'MTG_CDC_ABB_OFST normal zero write/readback differs')
    cp.write(abbofst,0x003fffff)
    need(cp.read(abbofst)==0x003fffff,'MTG_CDC_ABB_OFST low-22-bit readback differs')
    cp.write(abbofst,0x803fffff)
    need(cp.read(abbofst)==0x803fffff,'MTG_CDC_ABB_OFST bit31 readback differs')
    abbofst_bad_write=rejected_write(cp,abbofst,0x80400000,'CP_HTP')
    abbsel_bad_write=rejected_write(cp,abbsel,0x11,'CP_HTP')
    audsel=abbofst+4
    need(cp.read(audsel)==0,'MTG_CDC_AUD_SEL functional initial value differs')
    current=cp.read(audsel)
    cp.write(audsel,(current&~0xf)|0)
    need(cp.read(audsel)==0,'MTG_CDC_AUD_SEL normal RMW value differs')
    cp.write(audsel,0xf)
    need(cp.read(audsel)==0xf,'MTG_CDC_AUD_SEL low-four-bit readback differs')
    audofst=audsel+4
    need(cp.read(audofst)==0,'MTG_CDC_AUD_OFST functional initial value differs')
    cp.write(audofst,0)
    need(cp.read(audofst)==0,'MTG_CDC_AUD_OFST normal zero write/readback differs')
    cp.write(audofst,0x003fffff)
    need(cp.read(audofst)==0x003fffff,'MTG_CDC_AUD_OFST low-22-bit readback differs')
    cp.write(audofst,0x803fffff)
    need(cp.read(audofst)==0x803fffff,'MTG_CDC_AUD_OFST bit31 set/readback differs')
    cp.write(audofst,0x003fffff)
    need(cp.read(audofst)==0x003fffff,'MTG_CDC_AUD_OFST bit31 clear/readback differs')
    audofst_bad_write=rejected_write(cp,audofst,0x80400000,'CP_HTP')
    audofst_gap_write=rejected_write(cp,audofst,0x00400000,'CP_HTP')
    audsel_bad_write=rejected_write(cp,audsel,0x11,'CP_HTP')
    audsel_high_field_write=rejected_write(cp,audsel,0x00010000,'CP_HTP')
    need(cp.read(abbsel)==0xf and cp.read(abbofst)==0x803fffff and cp.read(audsel)==0xf and
         cp.read(audofst)==0x003fffff and cp.read(recvsel)==0xf,
         'MTG_CDC_ABB_SEL/OFST/AUD_SEL/AUD_OFST rejected write changed configuration')
    need(cp.read(ninth)==0xa5c35a7e and cp.read(period24)==0x5aa5c33c and
         cp.read(refdet)==0x10201 and cp.read(refhd)==0xc35aa55c and
         cp.read(ref24)==0x3cc55aa3 and cp.read(recvsel)==0xf and
         cp.read(recvofst)==0x803fffff and cp.read(recvperiod)==0x003fffff and
         cp.read(recvwindow)==0x003fffff and cp.read(recvhsmode)==0x003f003f and
         cp.read(recvhsperiod)==0x003fffff and cp.read(async0)==0 and
         cp.read(abbofst)==0x803fffff and cp.read(eighth)==3 and cp.read(seventh)==0 and
         cp.read(base)==0xdeadbeef and cp.read(second)==0x90abcdef and
         cp.read(third)==0x13579bdf and cp.read(fourth)==0x2468ace0 and
         cp.read(fifth)==0x0f0f0f0f and cp.read(sixth)==0x33cc55aa,
         'MTG_CDC_ABB_SEL polluted an earlier observed word')

    abbperiod=0xf5410a18
    need(cp.read(abbperiod)==0,'MTG_SYN_ABB_PERIOD functional initial value differs')
    current=cp.read(abbperiod)
    cp.write(abbperiod,(current&~0x003fffff)|0x000dbf23)
    need(cp.read(abbperiod)==0x000dbf23,'MTG_SYN_ABB_PERIOD normal RMW value differs')
    cp.write(abbperiod,0x003fffff)
    need(cp.read(abbperiod)==0x003fffff,'MTG_SYN_ABB_PERIOD low-22-bit readback differs')
    cp.write(abbperiod,0x803fffff)
    need(cp.read(abbperiod)==0x803fffff,'MTG_SYN_ABB_PERIOD bit31 set/readback differs')
    cp.write(abbperiod,0x003fffff)
    need(cp.read(abbperiod)==0x003fffff,'MTG_SYN_ABB_PERIOD bit31 clear/readback differs')
    abbperiod_lower=rejected(cp,abbperiod-4,'CP_HTP')
    abbwindow=abbperiod+4
    need(cp.read(abbwindow)==0,'MTG_SYN_ABB_WINDOW functional initial value differs')
    current=cp.read(abbwindow)
    cp.write(abbwindow,(current&~0x003fffff)|2)
    need(cp.read(abbwindow)==2,'MTG_SYN_ABB_WINDOW normal RMW value differs')
    cp.write(abbwindow,0x003fffff)
    need(cp.read(abbwindow)==0x003fffff,'MTG_SYN_ABB_WINDOW low-22-bit readback differs')
    need(cp.read(abbwindow+4)==0,'MTG_SYN_AUD_PERIOD above ABB_WINDOW differs before its own block')
    abbwindow_bad_write=rejected_write(cp,abbwindow,0x00400000,'CP_HTP')
    abbperiod_bad_write=rejected_write(cp,abbperiod,0x00400000,'CP_HTP')
    need(cp.read(abbperiod)==0x003fffff and cp.read(abbwindow)==0x003fffff,
         'MTG_SYN_ABB_PERIOD/WINDOW rejected write changed configuration')
    need(cp.read(ninth)==0xa5c35a7e and cp.read(period24)==0x5aa5c33c and
         cp.read(refdet)==0x10201 and cp.read(refhd)==0xc35aa55c and
         cp.read(ref24)==0x3cc55aa3 and cp.read(recvsel)==0xf and
         cp.read(recvofst)==0x803fffff and cp.read(recvperiod)==0x003fffff and
         cp.read(recvwindow)==0x003fffff and cp.read(recvhsmode)==0x003f003f and
         cp.read(recvhsperiod)==0x003fffff and cp.read(async0)==0 and
         cp.read(abbsel)==0xf and cp.read(abbofst)==0x803fffff and
         cp.read(abbwindow)==0x003fffff and cp.read(eighth)==3 and cp.read(seventh)==0 and
         cp.read(base)==0xdeadbeef and cp.read(second)==0x90abcdef and
         cp.read(third)==0x13579bdf and cp.read(fourth)==0x2468ace0 and
         cp.read(fifth)==0x0f0f0f0f and cp.read(sixth)==0x33cc55aa,
         'MTG_SYN_ABB_PERIOD polluted an earlier observed word')

    dmyvbb0sel=0xf5410168
    need(cp.read(dmyvbb0sel)==0,'MTG_CDC_DMYVBB0_SEL functional initial value differs')
    current=cp.read(dmyvbb0sel)
    cp.write(dmyvbb0sel,(current&~0xf)|1)
    need(cp.read(dmyvbb0sel)==1,'MTG_CDC_DMYVBB0_SEL normal RMW value differs')
    cp.write(dmyvbb0sel,0xf)
    need(cp.read(dmyvbb0sel)==0xf,'MTG_CDC_DMYVBB0_SEL low-four-bit readback differs')
    dmyvbb0ofst=dmyvbb0sel+4
    need(cp.read(dmyvbb0ofst)==0,'MTG_CDC_DMYVBB0_OFST functional initial value differs')
    current=cp.read(dmyvbb0ofst)
    cp.write(dmyvbb0ofst,(current&~0x03ffffff)|0x36)
    need(cp.read(dmyvbb0ofst)==0x36,'MTG_CDC_DMYVBB0_OFST normal RMW value differs')
    cp.write(dmyvbb0ofst,0x03ffffff)
    need(cp.read(dmyvbb0ofst)==0x03ffffff,'MTG_CDC_DMYVBB0_OFST low-26-bit readback differs')
    cp.write(dmyvbb0ofst,0x83ffffff)
    need(cp.read(dmyvbb0ofst)==0x83ffffff,'MTG_CDC_DMYVBB0_OFST bit31 readback differs')
    # r67: 0x170 is DMYVBB1_SEL, an accepted configuration word.
    dmyvbb0ofst_upper=cp.read(dmyvbb0ofst+4)
    need(dmyvbb0ofst_upper==0,'DMYVBB1_SEL initial value differs')
    cp.write(dmyvbb0ofst+4,0)
    dmyvbb0ofst_upper_write=True
    dmyvbb0ofst_bad_write=rejected_write(cp,dmyvbb0ofst,0x84000000,'CP_HTP')
    dmyvbb0sel_bad_write=rejected_write(cp,dmyvbb0sel,0x11,'CP_HTP')
    need(cp.read(dmyvbb0sel)==0xf and cp.read(dmyvbb0ofst)==0x83ffffff,
         'MTG_CDC_DMYVBB0_SEL/OFST rejected write changed configuration')

    reglt1sel=0xf5410250
    need(cp.read(reglt1sel)==0,'MTG_CDC_REGLT1_SEL functional initial value differs')
    current=cp.read(reglt1sel)
    cp.write(reglt1sel,(current&~0xf)|1)
    need(cp.read(reglt1sel)==1,'MTG_CDC_REGLT1_SEL normal RMW value differs')
    cp.write(reglt1sel,0xf)
    need(cp.read(reglt1sel)==0xf,'MTG_CDC_REGLT1_SEL low-four-bit readback differs')
    reglt1ofst=reglt1sel+4
    need(cp.read(reglt1ofst)==0,'MTG_CDC_REGLT1_OFST functional initial value differs')
    current=cp.read(reglt1ofst)
    cp.write(reglt1ofst,(current&~0x03ffffff)|0)
    need(cp.read(reglt1ofst)==0,'MTG_CDC_REGLT1_OFST normal RMW value differs')
    cp.write(reglt1ofst,0x03ffffff)
    need(cp.read(reglt1ofst)==0x03ffffff,'MTG_CDC_REGLT1_OFST low-26-bit readback differs')
    cp.write(reglt1ofst,0x83ffffff)
    need(cp.read(reglt1ofst)==0x83ffffff,'MTG_CDC_REGLT1_OFST bit31 readback differs')
    # r64: the word below REGLT1_SEL is ZPD OFST, now a real configuration word.
    reglt1sel_lower=cp.read(reglt1sel-4)
    need(reglt1sel_lower==0,'ZPD OFST initial value differs')
    cp.write(reglt1sel-4,0)
    reglt1sel_lower_write=True
    reglt1ofst_upper=rejected(cp,reglt1ofst+4,'CP_HTP')
    reglt1ofst_upper_write=rejected_write(cp,reglt1ofst+4,0,'CP_HTP')
    reglt1sel_bad_write=rejected_write(cp,reglt1sel,0x11,'CP_HTP')
    reglt1sel_high_field_write=rejected_write(cp,reglt1sel,0x00010000,'CP_HTP')
    reglt1ofst_bad_write=rejected_write(cp,reglt1ofst,0x04000000,'CP_HTP')
    need(cp.read(reglt1sel)==0xf and cp.read(reglt1ofst)==0x83ffffff and
         cp.read(dmyvbb0sel)==0xf and cp.read(dmyvbb0ofst)==0x83ffffff,
         'MTG_CDC_REGLT1_SEL/OFST rejected access changed configuration')

    reglt1period=0xf5410a98
    need(cp.read(reglt1period)==0,'MTG_SYN_REGLT1_PERIOD functional initial value differs')
    current=cp.read(reglt1period)
    cp.write(reglt1period,(current&~0x03ffffff)|0x000dbf23)
    need(cp.read(reglt1period)==0x000dbf23,'MTG_SYN_REGLT1_PERIOD normal RMW value differs')
    cp.write(reglt1period,0x03ffffff)
    need(cp.read(reglt1period)==0x03ffffff,'MTG_SYN_REGLT1_PERIOD low-26-bit readback differs')
    cp.write(reglt1period,0x83ffffff)
    need(cp.read(reglt1period)==0x83ffffff,'MTG_SYN_REGLT1_PERIOD bit31 and low-26-bit readback differs')
    cp.write(reglt1period,0x03ffffff)
    need(cp.read(reglt1period)==0x03ffffff,'MTG_SYN_REGLT1_PERIOD bit31 clear readback differs')
    # r64: the word below REGLT1_PERIOD is ZPD HSPERIOD.
    reglt1period_lower=cp.read(reglt1period-4)
    need(reglt1period_lower==0,'ZPD HSPERIOD initial value differs')
    cp.write(reglt1period-4,0)
    reglt1period_lower_write=True
    reglt1period_bad_write=rejected_write(cp,reglt1period,0x04000000,'CP_HTP')
    reglt1window=reglt1period+4
    need(cp.read(reglt1window)==0,'MTG_SYN_REGLT1_WINDOW functional initial value differs')
    current=cp.read(reglt1window)
    cp.write(reglt1window,(current&~0x03ffffff)|2)
    need(cp.read(reglt1window)==2,'MTG_SYN_REGLT1_WINDOW normal RMW value differs')
    cp.write(reglt1window,0x03ffffff)
    need(cp.read(reglt1window)==0x03ffffff,'MTG_SYN_REGLT1_WINDOW low-26-bit readback differs')
    reglt1window_upper=rejected(cp,reglt1window+4,'CP_HTP')
    reglt1window_upper_write=rejected_write(cp,reglt1window+4,0,'CP_HTP')
    reglt1window_bad_write=rejected_write(cp,reglt1window,0x04000000,'CP_HTP')
    need(cp.read(reglt1period)==0x03ffffff and cp.read(reglt1window)==0x03ffffff,
         'MTG_SYN_REGLT1_PERIOD/WINDOW rejected access changed configuration')
    need(cp.read(ninth)==0xa5c35a7e and cp.read(period24)==0x5aa5c33c and
         cp.read(refdet)==0x10201 and cp.read(refhd)==0xc35aa55c and
         cp.read(ref24)==0x3cc55aa3 and cp.read(recvsel)==0xf and
         cp.read(recvofst)==0x803fffff and cp.read(recvperiod)==0x003fffff and
         cp.read(recvwindow)==0x003fffff and cp.read(recvhsmode)==0x003f003f and
         cp.read(recvhsperiod)==0x003fffff and cp.read(async0)==0 and
         cp.read(abbsel)==0xf and cp.read(abbofst)==0x803fffff and
         cp.read(abbperiod)==0x003fffff and cp.read(abbwindow)==0x003fffff and
         cp.read(finv1)==0 and cp.read(async1)==0 and cp.read(async2)==0 and
         cp.read(dmyvbb0period)==0x03ffffff and
         cp.read(dmyvbb0ofst)==0x83ffffff and cp.read(reglt1period)==0x03ffffff and
         cp.read(reglt1window)==0x03ffffff and cp.read(eighth)==3 and cp.read(seventh)==0 and cp.read(base)==0xdeadbeef and cp.read(second)==0x90abcdef and
         cp.read(third)==0x13579bdf and cp.read(fourth)==0x2468ace0 and
         cp.read(fifth)==0x0f0f0f0f and cp.read(sixth)==0x33cc55aa,
         'MTG_SYN_REGLT1_PERIOD/WINDOW polluted an earlier observed word')

    # b9e62e/b9e6ba group: FINV_0 bit28 and AUD_PERIOD/WINDOW/HALFPERIOD low 22 bits.
    finv0=0xf5410804
    need(cp.read(finv0)==0,'MTG_SYN_FINV_0 functional initial value differs')
    current=cp.read(finv0)
    cp.write(finv0,current&~0x10000000)
    need(cp.read(finv0)==0,'MTG_SYN_FINV_0 normal finv-zero RMW differs')
    cp.write(finv0,0x10000000)
    need(cp.read(finv0)==0x10000000,'MTG_SYN_FINV_0 bit28 set/readback differs')
    finv0_bit0_write=rejected_write(cp,finv0,0x1,'CP_HTP')
    # r67b: VPH_PNL writes FINV_0 bit8 as zero (raw #621-622), so a set stays rejected.
    finv0_bit8_write=rejected_write(cp,finv0,0x00000100,'CP_HTP')
    cp.write(finv0,0)
    finv0_bit31_write=rejected_write(cp,finv0,0x80000000,'CP_HTP')
    need(cp.read(finv0)==0,'MTG_SYN_FINV_0 rejected write changed configuration')
    need(cp.read(finv1)==0,'MTG_SYN_FINV_1 changed next to FINV_0')
    logfile=cp.out/(cp.side+'.stderr');before=logfile.stat().st_size
    finv0_lower_neighbor=cp.read(finv0-4)
    need('CP_HTP' not in logfile.read_bytes()[before:].decode(errors='replace'),
         'The 4-byte FINV_0 window leaked onto 0xf5410800')
    audperiod=0xf5410a20
    need(cp.read(audperiod)==0,'MTG_SYN_AUD_PERIOD functional initial value differs')
    current=cp.read(audperiod)
    cp.write(audperiod,(current&~0x003fffff)|0x1b7e47)
    need(cp.read(audperiod)==0x1b7e47,'MTG_SYN_AUD_PERIOD normal table RMW value differs')
    cp.write(audperiod,0x225dd9)
    need(cp.read(audperiod)==0x225dd9,'MTG_SYN_AUD_PERIOD second table value readback differs')
    cp.write(audperiod,0x003fffff)
    need(cp.read(audperiod)==0x003fffff,'MTG_SYN_AUD_PERIOD low-22-bit readback differs')
    audperiod_bit22_write=rejected_write(cp,audperiod,0x00400000,'CP_HTP')
    audperiod_bit31_write=rejected_write(cp,audperiod,0x80000000,'CP_HTP')
    need(cp.read(audperiod)==0x003fffff,'MTG_SYN_AUD_PERIOD rejected write changed configuration')
    audwindow=audperiod+4
    need(cp.read(audwindow)==0,'MTG_SYN_AUD_WINDOW functional initial value differs')
    current=cp.read(audwindow)
    cp.write(audwindow,(current&~0x003fffff)|2)
    need(cp.read(audwindow)==2,'MTG_SYN_AUD_WINDOW normal table RMW value differs')
    cp.write(audwindow,0x003fffff)
    need(cp.read(audwindow)==0x003fffff,'MTG_SYN_AUD_WINDOW low-22-bit readback differs')
    audwindow_bit22_write=rejected_write(cp,audwindow,0x00400000,'CP_HTP')
    audhalfperiod=audwindow+4
    need(cp.read(audhalfperiod)==0,'MTG_SYN_AUD_HALFPERIOD functional initial value differs')
    current=cp.read(audhalfperiod)
    cp.write(audhalfperiod,current&~0x003fffff)
    need(cp.read(audhalfperiod)==0,'MTG_SYN_AUD_HALFPERIOD normal table RMW value differs')
    cp.write(audhalfperiod,0x003fffff)
    need(cp.read(audhalfperiod)==0x003fffff,'MTG_SYN_AUD_HALFPERIOD low-22-bit readback differs')
    audhalfperiod_bit31_write=rejected_write(cp,audhalfperiod,0x80000000,'CP_HTP')
    need(cp.read(audwindow)==0x003fffff and cp.read(audhalfperiod)==0x003fffff and
         cp.read(audperiod)==0x003fffff,
         'MTG_SYN_AUD_WINDOW/HALFPERIOD rejected write changed configuration')
    need(cp.read(recvperiod)==0x003fffff,
         'The 8-byte AUD_WINDOW/HALFPERIOD window leaked onto RECV_PERIOD')

    # b98ed2/b9cfaa/b9d04e/b9cf4a group: DMYVBB3 SEL/OFST and PERIOD/WINDOW/HSMODE/HSPERIOD.
    dmyvbb3sel=0xf5410180
    need(cp.read(dmyvbb3sel)==0,'MTG_CDC_DMYVBB3_SEL functional initial value differs')
    current=cp.read(dmyvbb3sel)
    cp.write(dmyvbb3sel,(current&~0xf)|1)
    need(cp.read(dmyvbb3sel)==1,'MTG_CDC_DMYVBB3_SEL normal table RMW value differs')
    cp.write(dmyvbb3sel,0xf)
    need(cp.read(dmyvbb3sel)==0xf,'MTG_CDC_DMYVBB3_SEL low-four-bit readback differs')
    dmyvbb3sel_bad_write=rejected_write(cp,dmyvbb3sel,0x11,'CP_HTP')
    dmyvbb3sel_high_field_write=rejected_write(cp,dmyvbb3sel,0x00010000,'CP_HTP')
    # r68b: 0xf541017c below DMYVBB3_SEL is DMYVBB2_OFST and is tested by the r68 block;
    # only the upper neighbour 0xf5410188 stays an unmapped-leak check (below).
    dmyvbb3ofst=dmyvbb3sel+4
    need(cp.read(dmyvbb3ofst)==0,'MTG_CDC_DMYVBB3_OFST functional initial value differs')
    cp.write(dmyvbb3ofst,0)
    need(cp.read(dmyvbb3ofst)==0,'MTG_CDC_DMYVBB3_OFST normal zero write/readback differs')
    cp.write(dmyvbb3ofst,0x03ffffff)
    need(cp.read(dmyvbb3ofst)==0x03ffffff,'MTG_CDC_DMYVBB3_OFST low-26-bit readback differs')
    cp.write(dmyvbb3ofst,0x83ffffff)
    need(cp.read(dmyvbb3ofst)==0x83ffffff,'MTG_CDC_DMYVBB3_OFST bit31 readback differs')
    dmyvbb3ofst_bad_write=rejected_write(cp,dmyvbb3ofst,0x84000000,'CP_HTP')
    logfile=cp.out/(cp.side+'.stderr');before=logfile.stat().st_size
    dmyvbb3ofst_upper_neighbor=cp.read(dmyvbb3ofst+4)
    need('CP_HTP' not in logfile.read_bytes()[before:].decode(errors='replace'),
         'The 8-byte DMYVBB3 SEL/OFST window leaked onto 0xf5410188')
    need(cp.read(dmyvbb3sel)==0xf and cp.read(dmyvbb3ofst)==0x83ffffff,
         'MTG_CDC_DMYVBB3_SEL/OFST rejected write changed configuration')
    dmyvbb3period=0xf5410930
    need(cp.read(dmyvbb3period)==0,'MTG_SYN_DMYVBB3_PERIOD functional initial value differs')
    current=cp.read(dmyvbb3period)
    cp.write(dmyvbb3period,(current&~0x03ffffff)|0x000dbf23)
    need(cp.read(dmyvbb3period)==0x000dbf23,'MTG_SYN_DMYVBB3_PERIOD normal table RMW value differs')
    cp.write(dmyvbb3period,0x03ffffff)
    need(cp.read(dmyvbb3period)==0x03ffffff,'MTG_SYN_DMYVBB3_PERIOD low-26-bit readback differs')
    cp.write(dmyvbb3period,0x83ffffff)
    need(cp.read(dmyvbb3period)==0x83ffffff,'MTG_SYN_DMYVBB3_PERIOD bit31 set/readback differs')
    cp.write(dmyvbb3period,0x03ffffff)
    need(cp.read(dmyvbb3period)==0x03ffffff,'MTG_SYN_DMYVBB3_PERIOD bit31 clear/readback differs')
    dmyvbb3period_bad_write=rejected_write(cp,dmyvbb3period,0x04000000,'CP_HTP')
    # r68b: 0xf541092c below the DMYVBB3 period window is DMYVBB2_HSPERIOD (r68 block);
    # only the upper neighbour 0xf5410940 stays an unmapped-leak check (below).
    dmyvbb3window=dmyvbb3period+4
    need(cp.read(dmyvbb3window)==0,'MTG_SYN_DMYVBB3_WINDOW functional initial value differs')
    current=cp.read(dmyvbb3window)
    cp.write(dmyvbb3window,(current&~0x03ffffff)|2)
    need(cp.read(dmyvbb3window)==2,'MTG_SYN_DMYVBB3_WINDOW normal table RMW value differs')
    cp.write(dmyvbb3window,0x03ffffff)
    need(cp.read(dmyvbb3window)==0x03ffffff,'MTG_SYN_DMYVBB3_WINDOW low-26-bit readback differs')
    dmyvbb3window_bad_write=rejected_write(cp,dmyvbb3window,0x04000000,'CP_HTP')
    dmyvbb3hsmode=dmyvbb3window+4
    need(cp.read(dmyvbb3hsmode)==0,'MTG_SYN_DMYVBB3_HSMODE functional initial value differs')
    current=cp.read(dmyvbb3hsmode)
    cp.write(dmyvbb3hsmode,(current&~0x3f)|0)
    need(cp.read(dmyvbb3hsmode)==0,'MTG_SYN_DMYVBB3_HSMODE normal table low-six-bit RMW differs')
    current=cp.read(dmyvbb3hsmode)
    cp.write(dmyvbb3hsmode,(current&~0x003f0000)|0)
    need(cp.read(dmyvbb3hsmode)==0,'MTG_SYN_DMYVBB3_HSMODE normal table bits16..21 RMW differs')
    cp.write(dmyvbb3hsmode,0x003f003f)
    need(cp.read(dmyvbb3hsmode)==0x003f003f,'MTG_SYN_DMYVBB3_HSMODE bits 5..0 and 16..21 readback differs')
    dmyvbb3hsmode_bad_write=rejected_write(cp,dmyvbb3hsmode,0x00400040,'CP_HTP')
    dmyvbb3hsperiod=dmyvbb3hsmode+4
    need(cp.read(dmyvbb3hsperiod)==0,'MTG_SYN_DMYVBB3_HSPERIOD functional initial value differs')
    current=cp.read(dmyvbb3hsperiod)
    cp.write(dmyvbb3hsperiod,(current&~0x03ffffff)|0x000dbf23)
    need(cp.read(dmyvbb3hsperiod)==0x000dbf23,'MTG_SYN_DMYVBB3_HSPERIOD normal table RMW value differs')
    cp.write(dmyvbb3hsperiod,0x03ffffff)
    need(cp.read(dmyvbb3hsperiod)==0x03ffffff,'MTG_SYN_DMYVBB3_HSPERIOD low-26-bit readback differs')
    dmyvbb3hsperiod_bad_write=rejected_write(cp,dmyvbb3hsperiod,0x80000000,'CP_HTP')
    logfile=cp.out/(cp.side+'.stderr');before=logfile.stat().st_size
    dmyvbb3hsperiod_upper_neighbor=cp.read(dmyvbb3hsperiod+4)
    need('CP_HTP' not in logfile.read_bytes()[before:].decode(errors='replace'),
         'The 16-byte DMYVBB3 period window leaked onto 0xf5410940')
    need(cp.read(dmyvbb3period)==0x03ffffff and cp.read(dmyvbb3window)==0x03ffffff and
         cp.read(dmyvbb3hsmode)==0x003f003f and cp.read(dmyvbb3hsperiod)==0x03ffffff,
         'MTG_SYN_DMYVBB3 rejected write changed configuration')
    need(cp.read(finv1)==0 and cp.read(async1)==0,
         'MTG_SYN_FINV_1/ASYNC_1 changed next to the DMYVBB3 path')

    # r63: the ten MTG groups IIF0..DMYCAM1 (scu-ahead-r62.md section 5; names from the b83e08
    # binding sites of mtg-special-ahead-r63.md) follow the actual wrapper arguments.
    # FINV_1 is zero for every group; only ASYNC_1 bits 5/12/13 are set (g7/g8/g9).
    names=('IIF0','IIF1','CAMLV','CAM0_1','CAM0_2','CAM1_1','CAM1_2','DMYCAMLV','DMYCAM0','DMYCAM1')
    finv_bits=(None,None,None,None,None,None,None,None,None,None)
    async_bits=(None,None,None,None,None,None,None,5,12,13)
    logfile=cp.out/(cp.side+'.stderr');before=logfile.stat().st_size
    group_sel_lower_neighbor=cp.read(0xf5410114)
    group_sel_upper_neighbor=cp.read(0xf5410174)
    group_period_lower_neighbor=cp.read(0xf5410854)
    group_period_upper_neighbor=cp.read(0xf54108f8)
    # r67: 0xf5410174 is DMYVBB1_OFST and is intentionally accepted; the other
    # three addresses still must not reach the HTP core.
    need(group_sel_upper_neighbor==0,'DMYVBB1_OFST initial value differs')
    segment=logfile.read_bytes()[before:].decode(errors='replace')
    need('offset=0xfb54 ' not in segment and 'offset=0x10294 ' not in segment and
         'offset=0x10338 ' not in segment,
         'An MTG group window leaked onto 0xf5410114/0xf5410854/0xf54108f8')
    finv=0
    async1_value=0
    groups=[]
    for g in range(10):
        sel=0xf5410118+8*g
        ofst=sel+4
        period=0xf5410858+16*g
        low=0x0fffffff if g<2 else 0x03ffffff
        bad=0x10000000 if g<2 else 0x04000000
        period_value=0x12542f if g<2 else 0xdbf23
        ofst_value=0 if g<7 else 0xfd20
        window_value=4 if g<2 else (3 if g<7 else 0x93ab)
        need(cp.read(sel)==0,'MTG %s SEL functional initial value differs'%names[g])
        cp.write(sel,cp.read(sel)&~0x30000)
        need(cp.read(sel)==0,'MTG %s SEL bits 17:16 clear differs'%names[g])
        cp.write(sel,cp.read(sel)|1)
        need(cp.read(sel)==1,'MTG %s SEL low nibble value differs'%names[g])
        need(cp.read(ofst)==0,'MTG %s OFST functional initial value differs'%names[g])
        cp.write(ofst,cp.read(ofst)|ofst_value)
        need(cp.read(ofst)==ofst_value,'MTG %s OFST value differs'%names[g])
        cp.write(ofst,cp.read(ofst)|ofst_value)
        need(cp.read(ofst)==ofst_value,'MTG %s OFST second write value differs'%names[g])
        if g != 7:
            cp.write(finv1,cp.read(finv1))
            need(cp.read(finv1)==finv,'MTG %s FINV_1 zero value differs'%names[g])
        need(cp.read(period)==0,'MTG %s PERIOD functional initial value differs'%names[g])
        cp.write(period,cp.read(period)|period_value)
        need(cp.read(period)==period_value,'MTG %s PERIOD value differs'%names[g])
        if async_bits[g] is not None:
            cp.write(async1,cp.read(async1)|(1<<async_bits[g]))
            async1_value|=1<<async_bits[g]
        else:
            cp.write(async1,cp.read(async1))
        need(cp.read(async1)==async1_value,'MTG %s ASYNC_1 value differs'%names[g])
        need(cp.read(period+4)==0,'MTG %s WINDOW functional initial value differs'%names[g])
        cp.write(period+4,window_value)
        need(cp.read(period+4)==window_value,'MTG %s WINDOW value differs'%names[g])
        need(cp.read(period+8)==0 and cp.read(period+12)==0,
             'MTG %s HSMODE/HSPERIOD functional initial value differs'%names[g])
        cp.write(period+8,cp.read(period+8)&~0x3f)
        cp.write(period+12,cp.read(period+12)|period_value)
        cp.write(period+8,cp.read(period+8)&~0x3f0000)
        need(cp.read(period+8)==0,'MTG %s HSMODE value differs'%names[g])
        need(cp.read(period+12)==period_value,'MTG %s HSPERIOD value differs'%names[g])
        cp.write(period,(cp.read(period)&~0x80000000)|(0 if g==1 else 0x80000000))
        need(cp.read(period)==(period_value if g==1 else period_value|0x80000000),
             'MTG %s PERIOD bit31 differs'%names[g])
        bad_writes=[]
        for address,value in ((sel,0x10),(sel,0x40000),(ofst,bad),(ofst,0x40000000),(period,bad),
                             (period+4,bad),(period+8,0x40),(period+8,0x400000),(period+12,bad),
                             (period+12,0x80000000)):
            bad_writes.append(rejected_write(cp,address,value,'CP_HTP'))
        need(cp.read(sel)==1 and cp.read(ofst)==ofst_value and cp.read(period+4)==window_value and
             cp.read(period+8)==0 and cp.read(period+12)==period_value,
             'MTG %s rejected write changed configuration'%names[g])
        groups.append(dict(name=names[g],sel_base=hex(sel),period_base=hex(period),sel_value=1,
                           ofst_value=ofst_value,
                           period_value=period_value if g==1 else period_value|0x80000000,
                           window_value=window_value,hsmode_value=0,hsperiod_value=period_value,
                           finv_1_bit=None,async_1_bit=async_bits[g],
                           unsupported_writes_rejected=bad_writes,
                           physical_reset_known=False,ready_or_ack=False))
    need(cp.read(dmyvbb0sel)==0xf and cp.read(dmyvbb3sel)==0xf,
         'The MTG groups leaked onto the DMYVBB0 or DMYVBB3 SEL words')
    for value in (0x1,0x10,0x2000):
        rejected_write(cp,finv1,value,'CP_HTP')
    for value in (0x1,0x2,0x10,0x800000):
        rejected_write(cp,async1,value,'CP_HTP')
    need(cp.read(finv1)==0 and cp.read(async1)==0x3020,
         'MTG_SYN_FINV_1/ASYNC_1 group bits differ')
    cp.write(finv1,0x00100000)
    cp.write(async1,0x00103020)
    need(cp.read(finv1)==0x00100000 and cp.read(async1)==0x00103020,
         'MTG_SYN_FINV_1/ASYNC_1 bit20 plus group bits differ')
    cp.write(finv1,0)
    cp.write(async1,0)
    need(cp.read(finv1)==0 and cp.read(async1)==0,'MTG_SYN_FINV_1/ASYNC_1 clear differs')

    # r64: independently re-decoded MTG_LNZCV and ZPD wrapper arguments (b0acac/b0ad5e).
    # LNZCV OFST is 22 bits and has no HSMODE/HSPERIOD; ZPD OFST/HSPERIOD use the
    # existing REGLT1 windows. The following is the actual idx0 sequence, not a ready poll.
    lsel=0xf5410228
    lofst=0xf541022c
    lperiod=0xf5410a58
    lwindow=0xf5410a5c
    zsel=0xf5410248
    zofst=0xf541024c
    zperiod=0xf5410a88
    zwindow=0xf5410a8c
    zhsmode=0xf5410a90
    zhsperiod=0xf5410a94
    logfile=cp.out/(cp.side+'.stderr');before=logfile.stat().st_size
    lsel_lower=cp.read(lsel-4)
    lsel_upper=cp.read(lsel+8)
    lperiod_lower=cp.read(lperiod-4)
    lperiod_upper=cp.read(lwindow+4)
    # r67: FCS SEL and WINDOW are accepted at the two former ZPD neighbour words.
    zsel_lower=cp.read(zsel-4)
    need(zsel_lower==0,'FCS SEL initial value differs')
    zperiod_lower=cp.read(zperiod-4)
    need(zperiod_lower==0,'FCS WINDOW initial value differs')
    lsel_unaligned=cp.read(lsel+1)
    segment=logfile.read_bytes()[before:].decode(errors='replace')
    need('offset=0xfc64 ' not in segment and 'offset=0xfc70 ' not in segment and
         'offset=0x10494 ' not in segment and 'offset=0x104a0 ' not in segment and
         'offset=0xfc69 ' not in segment,
         'An r64 special-group window leaked onto a neighbour or unaligned word')
    # C_10/A_10/B_10: SEL[17:16]<-0, SEL[3:0]<-1, OFST=0, PERIOD=0x1ace,
    # ASYNC_2 bit8, WINDOW=3, PERIOD bit31 -> 0x80001ace (the report's 0x801ace is a typo).
    need(cp.read(lsel)==0,'MTG_LNZCV SEL initial value differs')
    cp.write(lsel,0)
    need(cp.read(lsel)==0,'MTG_LNZCV SEL high-field clear differs')
    cp.write(lsel,1)
    need(cp.read(lsel)==1,'MTG_LNZCV SEL low-nibble value differs')
    need(cp.read(lofst)==0,'MTG_LNZCV OFST initial value differs')
    cp.write(lofst,0)
    need(cp.read(lofst)==0,'MTG_LNZCV OFST zero write differs')
    cp.write(lofst,0)
    need(cp.read(lofst)==0,'MTG_LNZCV OFST second zero write differs')
    need(cp.read(lperiod)==0,'MTG_LNZCV PERIOD initial value differs')
    cp.write(lperiod,0x1ace)
    need(cp.read(lperiod)==0x1ace,'MTG_LNZCV PERIOD immediate value differs')
    need(cp.read(async2)==0,'MTG_SYN_ASYNC_2 initial value differs before LNZCV')
    cp.write(async2,0x100)
    need(cp.read(async2)==0x100,'MTG_LNZCV ASYNC_2 bit8 differs')
    need(cp.read(lwindow)==0,'MTG_LNZCV WINDOW initial value differs')
    cp.write(lwindow,3)
    need(cp.read(lwindow)==3,'MTG_LNZCV WINDOW value differs')
    current=cp.read(lperiod)
    cp.write(lperiod,0x80001ace)
    need(cp.read(lperiod)==0x80001ace,'MTG_LNZCV PERIOD bit31 value differs')
    lnzcv_bad_writes=[rejected_write(cp,lsel,0x10,'CP_HTP'),
                      rejected_write(cp,lsel,0x40000,'CP_HTP'),
                      rejected_write(cp,lofst,0x00400000,'CP_HTP'),
                      rejected_write(cp,lofst,0x40000000,'CP_HTP'),
                      rejected_write(cp,lperiod,0x00400000,'CP_HTP'),
                      rejected_write(cp,lwindow,0x00400000,'CP_HTP')]
    need(cp.read(lsel)==1 and cp.read(lperiod)==0x80001ace and cp.read(lwindow)==3,
         'MTG_LNZCV rejected write changed configuration')
    # C_11/A_11/B_11: ZPD OFST=0, PERIOD/WINDOW/HSPERIOD=T1, ASYNC_2 bit16,
    # HSMODE[5:0]/[21:16]=0, then PERIOD bit31 -> 0x800dbf23.
    need(cp.read(zsel)==0,'ZPD SEL initial value differs')
    cp.write(zsel,0)
    need(cp.read(zsel)==0,'ZPD SEL high-field clear differs')
    cp.write(zsel,1)
    need(cp.read(zsel)==1,'ZPD SEL low-nibble value differs')
    need(cp.read(zofst)==0,'ZPD OFST initial value differs')
    cp.write(zofst,0)
    need(cp.read(zofst)==0,'ZPD OFST zero write differs')
    cp.write(zofst,0)
    need(cp.read(zofst)==0,'ZPD OFST second zero write differs')
    need(cp.read(zperiod)==0,'ZPD PERIOD initial value differs')
    cp.write(zperiod,0x000dbf23)
    need(cp.read(zperiod)==0x000dbf23,'ZPD PERIOD T1 value differs')
    cp.write(async2,0x10100)
    need(cp.read(async2)==0x10100,'ZPD ASYNC_2 bit16 differs')
    need(cp.read(zwindow)==0,'ZPD WINDOW initial value differs')
    cp.write(zwindow,0x000dbf23)
    need(cp.read(zwindow)==0x000dbf23,'ZPD WINDOW T1 value differs')
    need(cp.read(zhsmode)==0,'ZPD HSMODE initial value differs')
    cp.write(zhsmode,0)
    need(cp.read(zhsperiod)==0,'ZPD HSPERIOD initial value differs')
    cp.write(zhsperiod,0x000dbf23)
    need(cp.read(zhsmode)==0,'ZPD HSMODE low field differs')
    cp.write(zhsmode,0)
    need(cp.read(zhsmode)==0,'ZPD HSMODE high field differs')
    current=cp.read(zperiod)
    cp.write(zperiod,0x800dbf23)
    need(cp.read(zperiod)==0x800dbf23,'ZPD PERIOD bit31 value differs')
    zpd_bad_writes=[rejected_write(cp,zsel,0x10,'CP_HTP'),
                    rejected_write(cp,zsel,0x40000,'CP_HTP'),
                    rejected_write(cp,zofst,0x04000000,'CP_HTP'),
                    rejected_write(cp,zperiod,0x04000000,'CP_HTP'),
                    rejected_write(cp,zwindow,0x04000000,'CP_HTP'),
                    rejected_write(cp,zhsmode,0x40,'CP_HTP'),
                    rejected_write(cp,zhsmode,0x400000,'CP_HTP'),
                    rejected_write(cp,zhsperiod,0x04000000,'CP_HTP'),
                    rejected_write(cp,zhsperiod,0x80000000,'CP_HTP')]
    async2_bad_writes=[rejected_write(cp,async2,1,'CP_HTP'),
                       rejected_write(cp,async2,2,'CP_HTP'),
                       rejected_write(cp,async2,0x00800000,'CP_HTP')]
    need(cp.read(zsel)==1 and cp.read(zperiod)==0x800dbf23 and
         cp.read(zwindow)==0x000dbf23 and cp.read(zhsmode)==0 and
         cp.read(zhsperiod)==0x000dbf23,
         'ZPD rejected write changed configuration')
    cp.write(async2,0x01010100)
    need(cp.read(async2)==0x01010100,'ASYNC_2 bit24 plus bit8/bit16 differs')
    cp.write(async2,0)
    need(cp.read(async2)==0,'ASYNC_2 clear differs')
    special_groups=[dict(name='MTG_LNZCV',sel_base=hex(lsel),ofst_base=hex(lofst),
                         period_base=hex(lperiod),window_base=hex(lwindow),
                         sel_value=1,ofst_value=0,period_value=0x80001ace,window_value=3,
                         async_2_bit=8,unsupported_writes_rejected=lnzcv_bad_writes,
                         has_hsmode=False,physical_reset_known=False,ready_or_ack=False),
                    dict(name='ZPD',sel_base=hex(zsel),ofst_base=hex(zofst),
                         period_base=hex(zperiod),window_base=hex(zwindow),
                         hsmode_base=hex(zhsmode),hsperiod_base=hex(zhsperiod),
                         sel_value=1,ofst_value=0,period_value=0x800dbf23,
                         window_value=0x000dbf23,hsmode_value=0,hsperiod_value=0x000dbf23,
                         async_2_bit=16,unsupported_writes_rejected=zpd_bad_writes,
                         has_hsmode=True,physical_reset_known=False,ready_or_ack=False)]
    special_async_2=dict(mask=0x01010100,bit8_set=True,bit16_set=True,
                         bit24_plus_new_bits=True,unsupported_writes_rejected=async2_bad_writes,
                         physical_reset_known=False,ready_or_ack=False)

    # r65: the unnamed 0x5384a0 bit-table words. Only the observed init bits are modeled;
    # this is configuration RMW, never a ready/status substitute.
    b828=0xf5410828
    b82c=0xf541082c
    b830=0xf5410830
    b834=0xf5410834
    logfile=cp.out/(cp.side+'.stderr');before=logfile.stat().st_size
    bit_table_lower=cp.read(b828-4)
    bit_table_upper=cp.read(b834+4)
    bit_table_unaligned=cp.read(b828+1)
    need('CP_HTP' not in logfile.read_bytes()[before:].decode(errors='replace'),
         'The 0x828 bit-table window leaked onto a neighbour or unaligned word')
    # k0/k1: 0x82c bits0/1; k41: 0x834 bit0.
    need(cp.read(b82c)==0,'0x82c initial value differs')
    cp.write(b82c,1)
    need(cp.read(b82c)==1,'0x82c bit0 write/read differs')
    current=cp.read(b82c)
    cp.write(b82c,current|2)
    need(cp.read(b82c)==3,'0x82c bit1 cumulative value differs')
    need(cp.read(b834)==0,'0x834 initial value differs')
    cp.write(b834,1)
    need(cp.read(b834)==1,'0x834 bit0 write/read differs')
    # k10..k17: 0x828 bits0..7, each original read/modify/write/read.
    for bit in range(8):
        current=cp.read(b828)
        cp.write(b828,current|(1<<bit))
        need(cp.read(b828)==(1<<(bit+1))-1,'0x828 bit %d cumulative value differs'%bit)
    # k48,k46,k49,k50,k51: 0x830 bits4,0,3,1,2.
    for want in (0x10,0x11,0x19,0x1b,0x1f):
        current=cp.read(b830)
        cp.write(b830,want)
        need(cp.read(b830)==want,'0x830 cumulative value 0x%x differs'%want)
    bit_table_bad_writes=[rejected_write(cp,b828,0x100,'CP_HTP'),
                          rejected_write(cp,b828,0x80000000,'CP_HTP'),
                          rejected_write(cp,b82c,0x4,'CP_HTP'),
                          rejected_write(cp,b82c,0x80000000,'CP_HTP'),
                          rejected_write(cp,b830,0x20,'CP_HTP'),
                          rejected_write(cp,b830,0x80000000,'CP_HTP'),
                          rejected_write(cp,b834,0x2,'CP_HTP'),
                          rejected_write(cp,b834,0x80000000,'CP_HTP')]
    need(cp.read(b828)==0xff and cp.read(b82c)==3 and cp.read(b830)==0x1f and cp.read(b834)==1,
         '0x828-family rejected write changed configuration')
    bit_table_results=[dict(name='0x828',base=hex(b828),mask=0xff,actual_value=0xff),
                       dict(name='0x82c',base=hex(b82c),mask=0x3,actual_value=3),
                       dict(name='0x830',base=hex(b830),mask=0x1f00001f,actual_value=0x1f),
                       dict(name='0x834',base=hex(b834),mask=0x1,actual_value=1)]
    bit_table_neighbors=dict(lower=bit_table_lower,upper=bit_table_upper,unaligned=bit_table_unaligned,
                             physical_reset_known=False,ready_or_ack=False)

    # r67b: VPH_PNL, DMYVBB1 and FCS replay, in order, the 72 CP_HTP transactions
    # that the fresh r67 pair actually issued (cp-r67/cp.stderr.raw #610-681,
    # bound by r67b-raw-replay-expected.txt). The shared FINV_0/ASYNC_0/ASYNC_1 words
    # are written with 0/0/0x3020 only: bits 8/21/28 stay closed because the wrapper
    # arguments are 0 (r67-groups-evidence-correction.md #589). No case-3 access.
    vsel=0xf54101b8
    vofst=0xf54101bc
    vperiod=0xf54109a0
    vwindow=0xf54109a4
    v818=0xf5410818
    dsel=0xf5410170
    dofst=0xf5410174
    dperiod=0xf5410910
    dwindow=0xf5410914
    dhsmode=0xf5410918
    dhsperiod=0xf541091c
    fsel=0xf5410240
    fofst=0xf5410244
    fperiod=0xf5410a80
    fwindow=0xf5410a84
    fstore=0xf5405000
    logfile=cp.out/(cp.side+'.stderr');before=logfile.stat().st_size
    # r68: 0x1c0/0x9a8 (VPH_LINE) and 0x178/0x17c/0x920/0x924 (DMYVBB2) are mapped now and
    # are tested by the r68 block; the remaining neighbours stay unmapped.
    r67_neighbors=[cp.read(vsel-4),cp.read(vperiod-4),cp.read(fsel-4),cp.read(fperiod-4),
                   cp.read(fstore-4),cp.read(fstore+4),cp.read(vsel+1),cp.read(dsel+1),cp.read(fstore+1)]
    need('CP_HTP' not in logfile.read_bytes()[before:].decode(errors='replace'),
         'An r67 window leaked onto a neighbour or unaligned word')
    # VPH_PNL, raw 610-634: OFST read first, SEL second; SEL=1, OFST=0x3f48 (twice),
    # 0x818=0, FINV_0 0->0, PERIOD 0xdbf23, ASYNC_0 0->0, WINDOW=1, PERIOD bit31.
    need(cp.read(vofst)==0,'VPH_PNL OFST initial value differs')                     # 610
    need(cp.read(vsel)==0,'VPH_PNL SEL initial value differs')                       # 611
    need(cp.read(vsel)==0,'VPH_PNL SEL second read differs')                         # 612
    cp.write(vsel,1)                                                                  # 613
    need(cp.read(vofst)==0,'VPH_PNL OFST read after SEL write differs')              # 614
    cp.write(vofst,0x3f48)                                                            # 615
    need(cp.read(vofst)==0x3f48,'VPH_PNL OFST 0x3f48 readback differs')              # 616
    cp.write(vofst,0x3f48)                                                            # 617
    need(cp.read(vofst)==0x3f48,'VPH_PNL OFST second 0x3f48 write differs')          # 618
    need(cp.read(v818)==0,'0x818 initial value differs')                             # 619
    cp.write(v818,0)                                                                  # 620
    need(cp.read(finv0)==0,'VPH_PNL FINV_0 initial value differs')                   # 621
    cp.write(finv0,0)                                                                 # 622
    need(cp.read(vperiod)==0,'VPH_PNL PERIOD initial value differs')                 # 623
    cp.write(vperiod,0x000dbf23)                                                      # 624
    need(cp.read(async0)==0,'VPH_PNL ASYNC_0 initial value differs')                 # 625
    cp.write(async0,0)                                                                # 626
    need(cp.read(vwindow)==0,'VPH_PNL WINDOW initial value differs')                 # 627
    cp.write(vwindow,1)                                                               # 628
    need(cp.read(vwindow)==1,'VPH_PNL WINDOW 1 readback differs')                    # 629
    need(cp.read(vperiod)==0x000dbf23,'VPH_PNL PERIOD 0xdbf23 readback differs')     # 630
    cp.write(vperiod,0x800dbf23)                                                      # 631
    need(cp.read(vperiod)==0x800dbf23,'VPH_PNL PERIOD bit31 differs')                # 632
    need(cp.read(vofst)==0x3f48,'VPH_PNL OFST post-setter read differs')             # 633
    need(cp.read(vsel)==1,'VPH_PNL SEL post-setter read differs')                    # 634
    # The fresh pair reached DMYVBB1 with ASYNC_1=0x3020, the r63b DMYCAMLV/DMYCAM0/
    # DMYCAM1 bits 5/12/13 left by the earlier groups. Restore that proven state.
    cp.write(async1,0x3020)
    # DMYVBB1, raw 635-660: SEL=1, OFST=0x3f48 (twice), FINV_1 0->0, PERIOD 0xdbf23,
    # ASYNC_1 0x3020->0x3020, WINDOW=1, HSMODE=3 (twice), HSPERIOD=0x36fc8, PERIOD bit31.
    need(cp.read(dsel)==0,'DMYVBB1 SEL initial value differs')                       # 635
    cp.write(dsel,1)                                                                  # 636
    need(cp.read(dofst)==0,'DMYVBB1 OFST initial value differs')                     # 637
    cp.write(dofst,0x3f48)                                                            # 638
    need(cp.read(dofst)==0x3f48,'DMYVBB1 OFST 0x3f48 readback differs')              # 639
    cp.write(dofst,0x3f48)                                                            # 640
    need(cp.read(dofst)==0x3f48,'DMYVBB1 OFST second 0x3f48 write differs')          # 641
    need(cp.read(finv1)==0,'DMYVBB1 FINV_1 initial value differs')                   # 642
    cp.write(finv1,0)                                                                 # 643
    need(cp.read(dperiod)==0,'DMYVBB1 PERIOD initial value differs')                 # 644
    cp.write(dperiod,0x000dbf23)                                                      # 645
    need(cp.read(async1)==0x3020,'DMYVBB1 ASYNC_1 read differs')                     # 646
    cp.write(async1,0x3020)                                                           # 647
    need(cp.read(dwindow)==0,'DMYVBB1 WINDOW initial value differs')                 # 648
    cp.write(dwindow,1)                                                               # 649
    need(cp.read(dwindow)==1,'DMYVBB1 WINDOW 1 readback differs')                    # 650
    need(cp.read(dhsmode)==0,'DMYVBB1 HSMODE initial value differs')                 # 651
    cp.write(dhsmode,3)                                                               # 652
    need(cp.read(dhsperiod)==0,'DMYVBB1 HSPERIOD initial value differs')             # 653
    cp.write(dhsperiod,0x36fc8)                                                       # 654
    need(cp.read(dhsmode)==3,'DMYVBB1 HSMODE 3 readback differs')                    # 655
    cp.write(dhsmode,3)                                                               # 656
    need(cp.read(dhsmode)==3,'DMYVBB1 HSMODE second write differs')                  # 657
    need(cp.read(dperiod)==0x000dbf23,'DMYVBB1 PERIOD 0xdbf23 readback differs')     # 658
    cp.write(dperiod,0x800dbf23)                                                      # 659
    need(cp.read(dperiod)==0x800dbf23,'DMYVBB1 PERIOD bit31 differs')                # 660
    # FCS, raw 661-681: SEL=1, OFST=0x5460 (twice), FINV_1 0->0, PERIOD 0xdbf23,
    # ASYNC_1 0x3020->0x3020, WINDOW=1, PERIOD bit31, then the plain 0x5000 store of 3.
    need(cp.read(fsel)==0,'FCS SEL initial value differs')                           # 661
    cp.write(fsel,1)                                                                  # 662
    need(cp.read(fofst)==0,'FCS OFST initial value differs')                         # 663
    cp.write(fofst,0x5460)                                                            # 664
    need(cp.read(fofst)==0x5460,'FCS OFST 0x5460 readback differs')                  # 665
    cp.write(fofst,0x5460)                                                            # 666
    need(cp.read(fofst)==0x5460,'FCS OFST second 0x5460 write differs')              # 667
    need(cp.read(finv1)==0,'FCS FINV_1 initial value differs')                       # 668
    cp.write(finv1,0)                                                                 # 669
    need(cp.read(fperiod)==0,'FCS PERIOD initial value differs')                     # 670
    cp.write(fperiod,0x000dbf23)                                                      # 671
    need(cp.read(async1)==0x3020,'FCS ASYNC_1 read differs')                         # 672
    cp.write(async1,0x3020)                                                           # 673
    need(cp.read(fwindow)==0,'FCS WINDOW initial value differs')                     # 674
    cp.write(fwindow,1)                                                               # 675
    need(cp.read(fwindow)==1,'FCS WINDOW 1 readback differs')                        # 676
    need(cp.read(fperiod)==0x000dbf23,'FCS PERIOD 0xdbf23 readback differs')         # 677
    cp.write(fperiod,0x800dbf23)                                                      # 678
    need(cp.read(fperiod)==0x800dbf23,'FCS PERIOD bit31 differs')                    # 679
    cp.write(fstore,3)                                                                # 680
    need(cp.read(fstore)==3,'FCS 0x5000 plain store/readback differs')               # 681
    r67_bad_writes=[
        rejected_write(cp,vsel,0x10,'CP_HTP'),rejected_write(cp,vsel,0x40000,'CP_HTP'),
        rejected_write(cp,vofst,0x00400000,'CP_HTP'),rejected_write(cp,vofst,0x40000000,'CP_HTP'),
        rejected_write(cp,vperiod,0x04000000,'CP_HTP'),rejected_write(cp,vwindow,0x04000000,'CP_HTP'),
        rejected_write(cp,v818,2,'CP_HTP'),rejected_write(cp,v818,0x10,'CP_HTP'),
        rejected_write(cp,finv0,0x00000200,'CP_HTP'),rejected_write(cp,async0,0x00000200,'CP_HTP'),
        # r67b: the unproven shared bits stay closed, including the old "full mask" value.
        rejected_write(cp,finv0,0x00000100,'CP_HTP'),rejected_write(cp,async0,0x00000100,'CP_HTP'),
        rejected_write(cp,async1,0x00200000,'CP_HTP'),rejected_write(cp,async1,0x10000000,'CP_HTP'),
        rejected_write(cp,async1,0x10303020,'CP_HTP'),
        rejected_write(cp,dsel,0x10,'CP_HTP'),rejected_write(cp,dsel,0x40000,'CP_HTP'),
        rejected_write(cp,dofst,0x04000000,'CP_HTP'),rejected_write(cp,dofst,0x40000000,'CP_HTP'),
        rejected_write(cp,dperiod,0x04000000,'CP_HTP'),rejected_write(cp,dwindow,0x04000000,'CP_HTP'),
        rejected_write(cp,dhsmode,0x40,'CP_HTP'),rejected_write(cp,dhsmode,0x400000,'CP_HTP'),
        rejected_write(cp,dhsperiod,0x04000000,'CP_HTP'),rejected_write(cp,dhsperiod,0x80000000,'CP_HTP'),
        rejected_write(cp,finv1,0x00200000,'CP_HTP'),rejected_write(cp,async1,0x00400000,'CP_HTP'),
        rejected_write(cp,fsel,0x10,'CP_HTP'),rejected_write(cp,fsel,0x40000,'CP_HTP'),
        rejected_write(cp,fofst,0x04000000,'CP_HTP'),rejected_write(cp,fofst,0x40000000,'CP_HTP'),
        rejected_write(cp,fperiod,0x04000000,'CP_HTP'),rejected_write(cp,fwindow,0x04000000,'CP_HTP'),
        rejected_write(cp,fstore,0,'CP_HTP'),rejected_write(cp,fstore,0x80000000,'CP_HTP')]
    need(cp.read(vsel)==1 and cp.read(vofst)==0x3f48 and cp.read(vperiod)==0x800dbf23 and
         cp.read(vwindow)==1 and cp.read(v818)==0 and cp.read(finv0)==0 and cp.read(async0)==0,
         'VPH_PNL rejected write changed configuration')
    need(cp.read(dsel)==1 and cp.read(dofst)==0x3f48 and cp.read(dperiod)==0x800dbf23 and
         cp.read(dwindow)==1 and cp.read(dhsmode)==3 and cp.read(dhsperiod)==0x36fc8 and
         cp.read(async1)==0x3020,
         'DMYVBB1/FCS rejected write changed configuration')
    need(cp.read(fsel)==1 and cp.read(fofst)==0x5460 and cp.read(fperiod)==0x800dbf23 and
         cp.read(fwindow)==1 and cp.read(fstore)==3,
         'FCS rejected write changed configuration')
    cp.write(async1,0x00103020)
    need(cp.read(async1)==0x00103020,'ASYNC_1 narrowed allowed mask differs')
    cp.write(async1,0)
    need(cp.read(async1)==0,'ASYNC_1 clear differs')
    cp.write(finv0,0)
    need(cp.read(finv0)==0,'FINV_0 clear differs')
    cp.write(async0,0)
    need(cp.read(async0)==0,'ASYNC_0 clear differs')
    r67_groups=[dict(name='VPH_PNL',sel_base=hex(vsel),ofst_base=hex(vofst),
                     period_base=hex(vperiod),window_base=hex(vwindow),
                     sel_value=1,ofst_value=0x3f48,period_value=0x800dbf23,window_value=1,
                     reg818_value=0,finv_0_bit=None,async_0_bit=None,async_1_bit=None,
                     finv_0_value=0,async_0_value=0,async_1_value=None,
                     raw_replay='cp-r67/cp.stderr.raw #610-634',
                     physical_reset_known=False,ready_or_ack=False),
                dict(name='DMYVBB1',sel_base=hex(dsel),ofst_base=hex(dofst),
                     period_base=hex(dperiod),window_base=hex(dwindow),
                     hsmode_base=hex(dhsmode),hsperiod_base=hex(dhsperiod),
                     sel_value=1,ofst_value=0x3f48,period_value=0x800dbf23,window_value=1,
                     hsmode_value=3,hsperiod_value=0x36fc8,
                     finv_1_bit=None,async_1_bit=None,
                     finv_1_value=0,async_1_value=0x3020,
                     raw_replay='cp-r67/cp.stderr.raw #635-660',
                     physical_reset_known=False,ready_or_ack=False),
                dict(name='FCS',sel_base=hex(fsel),ofst_base=hex(fofst),
                     period_base=hex(fperiod),window_base=hex(fwindow),
                     sel_value=1,ofst_value=0x5460,period_value=0x800dbf23,window_value=1,
                     finv_1_bit=None,async_1_bit=None,
                     finv_1_value=0,async_1_value=0x3020,store_5000_value=3,
                     raw_replay='cp-r67/cp.stderr.raw #661-681',
                     physical_reset_known=False,ready_or_ack=False)]
    r67_neighbors_result=dict(values=r67_neighbors,physical_reset_known=False,ready_or_ack=False)

    # r68: VPH_LINE and DMYVBB2. Two kinds of check are kept apart on purpose (#588):
    #  (1) candidate replays: the op/value sequences the original setters issue for the
    #      static table entries. They are CANDIDATES read from the bin (fresh_actual=False),
    #      never fresh-pair actuals; the r68 pair raw is compared with them afterwards.
    #  (2) generic field RMW tests: boundary values chosen to exercise the masks; they
    #      claim nothing about what the original CP writes.
    lsel=0xf54101c0; lofst=0xf54101c4; lperiod=0xf54109a8; lwindow=0xf54109ac
    d2sel=0xf5410178; d2ofst=0xf541017c; d2period=0xf5410920; d2window=0xf5410924
    d2hsmode=0xf5410928; d2hsperiod=0xf541092c
    logfile=cp.out/(cp.side+'.stderr')
    HTOP=re.compile(r'op=(read|write) offset=(0x[0-9a-f]+) value=(0x[0-9a-f]+) result=(-?[0-9]+)')
    def htp_lines(start):
        return ['op=%s offset=%s value=%s result=%s'%m.groups()
                for m in HTOP.finditer(logfile.read_bytes()[start:].decode(errors='replace'))]
    before=logfile.stat().st_size
    r68_neighbors=[cp.read(lsel+8),cp.read(lperiod+8),cp.read(lsel+1),cp.read(lperiod+2),cp.read(d2hsmode+1)]
    need('CP_HTP' not in logfile.read_bytes()[before:].decode(errors='replace'),
         'An r68 window leaked onto a neighbour or unaligned word')
    # Fresh-like state: the r67b block left 0x818/FINV_0/ASYNC_0/FINV_1 at 0 and cleared
    # ASYNC_1; the fresh pair reaches VPH_LINE with ASYNC_1=0x3020 (r63b bits 5/12/13).
    cp.write(async1,0x3020)
    # Candidate A: VPH_LINE mode 0. b997ec getter (OFST, SEL), b99762 SEL/OFST setter with
    # 0x10f4bdc[0]={1,0,0} and OFST=(0+300)*54, b9db68 with 0x10f4c54[0]={0,0,0xdbf23,0,1},
    # b9db08 PERIOD bit31.
    s0=logfile.stat().st_size
    need(cp.read(lofst)==0,'VPH_LINE OFST initial value differs')
    need(cp.read(lsel)==0,'VPH_LINE SEL initial value differs')
    need(cp.read(lsel)==0,'VPH_LINE SEL RMW read differs')
    cp.write(lsel,1)
    need(cp.read(lofst)==0,'VPH_LINE OFST RMW read differs')
    cp.write(lofst,0x3f48)
    need(cp.read(lofst)==0x3f48,'VPH_LINE OFST bit31 RMW read differs')
    cp.write(lofst,0x3f48)
    need(cp.read(lofst)==0x3f48,'VPH_LINE OFST read-back differs')
    need(cp.read(v818)==0,'VPH_LINE 0x818 RMW read differs')
    cp.write(v818,0)
    need(cp.read(finv0)==0,'VPH_LINE FINV_0 RMW read differs')
    cp.write(finv0,0)
    need(cp.read(lperiod)==0,'VPH_LINE PERIOD RMW read differs')
    cp.write(lperiod,0x000dbf23)
    need(cp.read(async0)==0,'VPH_LINE ASYNC_0 RMW read differs')
    cp.write(async0,0)
    need(cp.read(lwindow)==0,'VPH_LINE WINDOW RMW read differs')
    cp.write(lwindow,1)
    need(cp.read(lwindow)==1,'VPH_LINE WINDOW read-back differs')
    need(cp.read(lperiod)==0x000dbf23,'VPH_LINE PERIOD bit31 RMW read differs')
    cp.write(lperiod,0x800dbf23)
    need(cp.read(lperiod)==0x800dbf23,'VPH_LINE PERIOD bit31 read-back differs')
    cand_a=htp_lines(s0)
    need(len(cand_a)==23,'VPH_LINE candidate transaction count differs')
    # Candidate B: DMYVBB2, key table 0x10f4fa4 entry 0. The r4=3 dispatch first runs the
    # b997ec getter on VPH_LINE, then b98dc0 with 0x10f472c={1,0,0} and OFST=(0+300)*54,
    # b9ce1a with 0x10f47a4={0,0xdbf23,0,1}, b9cebe with 0x10f4844={0,0xdbf23,0}, b9cdba.
    s0=logfile.stat().st_size
    need(cp.read(lofst)==0x3f48,'DMYVBB2 dispatch getter VPH_LINE OFST differs')
    need(cp.read(lsel)==1,'DMYVBB2 dispatch getter VPH_LINE SEL differs')
    need(cp.read(d2sel)==0,'DMYVBB2 SEL initial value differs')
    cp.write(d2sel,1)
    need(cp.read(d2ofst)==0,'DMYVBB2 OFST RMW read differs')
    cp.write(d2ofst,0x3f48)
    need(cp.read(d2ofst)==0x3f48,'DMYVBB2 OFST bit31 RMW read differs')
    cp.write(d2ofst,0x3f48)
    need(cp.read(d2ofst)==0x3f48,'DMYVBB2 OFST read-back differs')
    need(cp.read(finv1)==0,'DMYVBB2 FINV_1 RMW read differs')
    cp.write(finv1,0)
    need(cp.read(d2period)==0,'DMYVBB2 PERIOD RMW read differs')
    cp.write(d2period,0x000dbf23)
    need(cp.read(async1)==0x3020,'DMYVBB2 ASYNC_1 RMW read differs')
    cp.write(async1,0x3020)
    need(cp.read(d2window)==0,'DMYVBB2 WINDOW RMW read differs')
    cp.write(d2window,1)
    need(cp.read(d2window)==1,'DMYVBB2 WINDOW read-back differs')
    need(cp.read(d2hsmode)==0,'DMYVBB2 HSMODE RMW read differs')
    cp.write(d2hsmode,0)
    need(cp.read(d2hsperiod)==0,'DMYVBB2 HSPERIOD RMW read differs')
    cp.write(d2hsperiod,0x000dbf23)
    need(cp.read(d2hsmode)==0,'DMYVBB2 HSMODE high-field RMW read differs')
    cp.write(d2hsmode,0)
    need(cp.read(d2hsmode)==0,'DMYVBB2 HSMODE read-back differs')
    need(cp.read(d2period)==0x000dbf23,'DMYVBB2 PERIOD bit31 RMW read differs')
    cp.write(d2period,0x800dbf23)
    need(cp.read(d2period)==0x800dbf23,'DMYVBB2 PERIOD bit31 read-back differs')
    cand_b=htp_lines(s0)
    need(len(cand_b)==28,'DMYVBB2 candidate B transaction count differs')
    # qtest-only reset so that candidate C starts from the same DMYVBB2 state as B did.
    s0=logfile.stat().st_size
    for a in (d2period,d2window,d2hsperiod,d2hsmode,d2ofst,d2sel):
        cp.write(a,0)
    r68_reset=htp_lines(s0)
    # Candidate C: DMYVBB2, key table entry 1 (0x10f48bc={1,0,0}, 0x10f4934={0,0xdbf23,0,1},
    # 0x10f49d4={1,0x6df91,0}); the runtime key is not known statically.
    s0=logfile.stat().st_size
    need(cp.read(lofst)==0x3f48,'DMYVBB2 dispatch getter VPH_LINE OFST differs (C)')
    need(cp.read(lsel)==1,'DMYVBB2 dispatch getter VPH_LINE SEL differs (C)')
    need(cp.read(d2sel)==0,'DMYVBB2 SEL after reset differs')
    cp.write(d2sel,1)
    need(cp.read(d2ofst)==0,'DMYVBB2 OFST RMW read differs (C)')
    cp.write(d2ofst,0x3f48)
    need(cp.read(d2ofst)==0x3f48,'DMYVBB2 OFST bit31 RMW read differs (C)')
    cp.write(d2ofst,0x3f48)
    need(cp.read(d2ofst)==0x3f48,'DMYVBB2 OFST read-back differs (C)')
    need(cp.read(finv1)==0,'DMYVBB2 FINV_1 RMW read differs (C)')
    cp.write(finv1,0)
    need(cp.read(d2period)==0,'DMYVBB2 PERIOD RMW read differs (C)')
    cp.write(d2period,0x000dbf23)
    need(cp.read(async1)==0x3020,'DMYVBB2 ASYNC_1 RMW read differs (C)')
    cp.write(async1,0x3020)
    need(cp.read(d2window)==0,'DMYVBB2 WINDOW RMW read differs (C)')
    cp.write(d2window,1)
    need(cp.read(d2window)==1,'DMYVBB2 WINDOW read-back differs (C)')
    need(cp.read(d2hsmode)==0,'DMYVBB2 HSMODE RMW read differs (C)')
    cp.write(d2hsmode,1)
    need(cp.read(d2hsperiod)==0,'DMYVBB2 HSPERIOD RMW read differs (C)')
    cp.write(d2hsperiod,0x6df91)
    need(cp.read(d2hsmode)==1,'DMYVBB2 HSMODE high-field RMW read differs (C)')
    cp.write(d2hsmode,1)
    need(cp.read(d2hsmode)==1,'DMYVBB2 HSMODE read-back differs (C)')
    need(cp.read(d2period)==0x000dbf23,'DMYVBB2 PERIOD bit31 RMW read differs (C)')
    cp.write(d2period,0x800dbf23)
    need(cp.read(d2period)==0x800dbf23,'DMYVBB2 PERIOD bit31 read-back differs (C)')
    cand_c=htp_lines(s0)
    need(len(cand_c)==28,'DMYVBB2 candidate C transaction count differs')
    # Generic field RMW tests: masks only, no claim about original values.
    g0=logfile.stat().st_size
    for a,v in ((lsel,0xf),(lofst,0x003fffff),(lofst,0x803fffff),(lperiod,0x03ffffff),(lperiod,0x83ffffff),
                (lwindow,0x03ffffff),(d2sel,0xf),(d2ofst,0x03ffffff),(d2ofst,0x83ffffff),
                (d2period,0x03ffffff),(d2period,0x83ffffff),(d2window,0x03ffffff),
                (d2hsmode,0x003f003f),(d2hsperiod,0x03ffffff)):
        cp.write(a,v)
        need(cp.read(a)==v,'r68 generic mask write/readback differs at '+hex(a))
    # The shared bits are zero-only on this path: zero (and the r63b ASYNC_1 bits) is accepted.
    for a,v in ((v818,0),(finv0,0),(async0,0),(finv1,0),(async1,0x3020)):
        cp.write(a,v)
        need(cp.read(a)==v,'r68 zero-only shared word differs at '+hex(a))
    r68_generic=htp_lines(g0)
    need(len(r68_generic)==38,'r68 generic transaction count differs')
    r68_bad_writes=[
        rejected_write(cp,lsel,0x10,'CP_HTP'),rejected_write(cp,lofst,0x00400000,'CP_HTP'),
        rejected_write(cp,lofst,0x40000000,'CP_HTP'),rejected_write(cp,lperiod,0x04000000,'CP_HTP'),
        rejected_write(cp,lperiod,0x40000000,'CP_HTP'),rejected_write(cp,lwindow,0x04000000,'CP_HTP'),
        rejected_write(cp,lwindow,0x80000000,'CP_HTP'),rejected_write(cp,d2sel,0x10,'CP_HTP'),
        rejected_write(cp,d2ofst,0x04000000,'CP_HTP'),rejected_write(cp,d2ofst,0x40000000,'CP_HTP'),
        rejected_write(cp,d2period,0x04000000,'CP_HTP'),rejected_write(cp,d2period,0x40000000,'CP_HTP'),
        rejected_write(cp,d2window,0x04000000,'CP_HTP'),rejected_write(cp,d2window,0x80000000,'CP_HTP'),
        rejected_write(cp,d2hsmode,0x40,'CP_HTP'),rejected_write(cp,d2hsmode,0x400000,'CP_HTP'),
        rejected_write(cp,d2hsmode,0x80000000,'CP_HTP'),rejected_write(cp,d2hsperiod,0x04000000,'CP_HTP'),
        rejected_write(cp,d2hsperiod,0x80000000,'CP_HTP'),
        # The unproven shared bits stay closed.
        rejected_write(cp,v818,0x10,'CP_HTP'),rejected_write(cp,finv0,0x200,'CP_HTP'),
        rejected_write(cp,async0,0x200,'CP_HTP'),rejected_write(cp,finv1,0x400000,'CP_HTP'),
        rejected_write(cp,async1,0x400000,'CP_HTP'),rejected_write(cp,async1,0x403020,'CP_HTP')]
    need(cp.read(lsel)==0xf and cp.read(lofst)==0x803fffff and cp.read(lperiod)==0x83ffffff and
         cp.read(lwindow)==0x03ffffff and cp.read(d2sel)==0xf and cp.read(d2ofst)==0x83ffffff and
         cp.read(d2period)==0x83ffffff and cp.read(d2window)==0x03ffffff and
         cp.read(d2hsmode)==0x003f003f and cp.read(d2hsperiod)==0x03ffffff and
         cp.read(v818)==0 and cp.read(finv0)==0 and cp.read(async0)==0 and
         cp.read(finv1)==0 and cp.read(async1)==0x3020,
         'r68 rejected write changed configuration')
    cp.write(async1,0)
    r68_groups=[
        dict(name='VPH_LINE',kind='candidate',fresh_actual=False,
             source='static tables: 0x10f4bdc + 0x0c*mode entry 0 ={1,0,0}; 0x10f4c54 + 0x14*mode entry 0 ={0,0,0xdbf23,0,1} (w1/w3 are 0 for every mode, #595); OFST=(0+300)*54',
             sel_value=1,ofst_value=0x3f48,period_value=0x800dbf23,window_value=1,
             reg818_value=0,finv_0_value=0,async_0_value=0,transactions=cand_a,
             physical_reset_known=False,ready_or_ack=False),
        dict(name='DMYVBB2',kind='candidate',fresh_actual=False,
             source='key table 0x10f4fa4 entry 0 (key 0): 0x10f472c={1,0,0}, 0x10f47a4={0,0xdbf23,0,1}, 0x10f4844={0,0xdbf23,0,0}; OFST=(0+300)*54',
             sel_value=1,ofst_value=0x3f48,period_value=0x800dbf23,window_value=1,
             hsmode_value=0,hsperiod_value=0xdbf23,finv_1_value=0,async_1_value=0x3020,transactions=cand_b,
             physical_reset_known=False,ready_or_ack=False),
        dict(name='DMYVBB2',kind='candidate',fresh_actual=False,
             source='key table 0x10f4fa4 entry 1 (key 1): 0x10f48bc={1,0,0}, 0x10f4934={0,0xdbf23,0,1}, 0x10f49d4={1,0x6df91,0}; OFST=(0+300)*54',
             sel_value=1,ofst_value=0x3f48,period_value=0x800dbf23,window_value=1,
             hsmode_value=1,hsperiod_value=0x6df91,finv_1_value=0,async_1_value=0x3020,transactions=cand_c,
             physical_reset_known=False,ready_or_ack=False)]
    r68_generic_result=dict(kind='generic_field_rmw',claims_original_values=False,
                            transactions=r68_generic,qtest_only_reset=r68_reset,
                            shared_bits_zero_only=['0x818.4','FINV_0.9','ASYNC_0.9','FINV_1.22','ASYNC_1.22'],
                            physical_reset_known=False,ready_or_ack=False)
    r68_neighbors_result=dict(values=r68_neighbors,physical_reset_known=False,ready_or_ack=False)

    # r69: VFC through the companion device a7c2-cp-htp-ext (window 0xf5411400, core offsets
    # 0x10e40/0x10e44/0x10e48), then the bit0 strobes on 0xf5410000 (core offset 0xfa40, inside
    # the existing index-4 window; a plain bit0 word). Candidate replay
    # (fresh_actual=false) and generic field tests are kept apart as in r68b. The physical
    # reset value of VFC_EN is unknown; this model resets it to 0.
    vctrl=0xf5411400; ven=0xf5411404; vreset=0xf5411408; mtsel=0xf5410000
    logfile=cp.out/(cp.side+'.stderr');before=logfile.stat().st_size
    r69_neighbors=[cp.read(vctrl-4),cp.read(vreset+4),cp.read(vctrl+1)]
    need('CP_HTP' not in logfile.read_bytes()[before:].decode(errors='replace'),
         'The VFC companion window leaked onto a neighbour or unaligned word')
    # Candidate: the idx0 path of ba0948 ([10:8]<-0), ba08c0 (bit0<-0), ba09fa ([25:16]
    # cleared), ba0b1c (VFC_RESET 0x3ff), ba0a3a (VFC_EN OR 0x001/0x200/0x080/0x004/0x008),
    # then the b9b0cc/b9b0e0 strobes on 0xf5410000. Read-backs are discarded, not ready.
    s0=logfile.stat().st_size
    need(cp.read(vctrl)==0,'VFC_CONTROL initial value differs')
    cp.write(vctrl,0);need(cp.read(vctrl)==0,'VFC_CONTROL [10:8] read-back differs')
    need(cp.read(vctrl)==0,'VFC_CONTROL bit0 RMW read differs')
    cp.write(vctrl,0);need(cp.read(vctrl)==0,'VFC_CONTROL bit0 read-back differs')
    need(cp.read(vctrl)==0,'VFC_CONTROL [25:16] RMW read differs')
    cp.write(vctrl,0);need(cp.read(vctrl)==0,'VFC_CONTROL [25:16] read-back differs')
    cp.write(vreset,0x3ff);need(cp.read(vreset)==0x3ff,'VFC_RESET read-back differs')
    en=0
    for exp in (0x001,0x201,0x281,0x285,0x28d):
        need(cp.read(ven)==en,'VFC_EN RMW read differs')
        cp.write(ven,exp);need(cp.read(ven)==exp,'VFC_EN read-back differs');en=exp
    strobe_base=cp.read(mtsel)
    cp.write(mtsel,strobe_base|1);need(cp.read(mtsel)==(strobe_base|1),'MTG_SEL strobe set read-back differs')
    strobe_again=cp.read(mtsel)
    cp.write(mtsel,strobe_again&~1);need(cp.read(mtsel)==(strobe_again&~1),'MTG_SEL strobe clear read-back differs')
    cand69=htp_lines(s0)
    need(len(cand69)==32,'r69 candidate transaction count differs')
    # Generic field masks; no claim about original CP values.
    g0=logfile.stat().st_size
    for addr,v in ((vctrl,0x03ff0701),(ven,0x28d),(vreset,0x3ff)):
        cp.write(addr,v)
        need(cp.read(addr)==v,'r69 generic mask write/readback differs at '+hex(addr))
    generic69=htp_lines(g0)
    need(len(generic69)==6,'r69 generic transaction count differs')
    r69_bad_writes=[
        rejected_write(cp,vctrl,0x2,'CP_HTP'),rejected_write(cp,vctrl,0x800,'CP_HTP'),
        rejected_write(cp,vctrl,0x8000,'CP_HTP'),rejected_write(cp,vctrl,0x04000000,'CP_HTP'),
        rejected_write(cp,vctrl,0x80000000,'CP_HTP'),rejected_write(cp,ven,0x2,'CP_HTP'),
        rejected_write(cp,ven,0x100,'CP_HTP'),rejected_write(cp,ven,0x400,'CP_HTP'),
        rejected_write(cp,ven,0x1000,'CP_HTP'),rejected_write(cp,vreset,0x400,'CP_HTP')]
    need(cp.read(vctrl)==0x03ff0701 and cp.read(ven)==0x28d and cp.read(vreset)==0x3ff,
         'r69 rejected write changed configuration')
    r69_groups=[
        dict(name='VFC',kind='candidate',fresh_actual=False,device='a7c2-cp-htp-ext',
             source='#583 idx0 path: ba0948 [10:8]<-0, ba08c0 bit0<-0, ba09fa [25:16] cleared, ba0b1c 0x3ff, ba0a3a OR 0x001/0x200/0x080/0x004/0x008',
             control_value=0,reset_value=0x3ff,en_value=0x28d,en_physical_reset_known=False,
             transactions=cand69[:26],physical_reset_known=False,ready_or_ack=False),
        dict(name='STROBE_0000',kind='candidate',fresh_actual=False,device='a7c2-cp-htp',
             source='#583 b9b0cc/b9b0e0: R, W set bit0, R, R, W clear bit0, R on 0xf5410000 (core offset 0xfa40, index-4 window); read-backs discarded, not ready',
             base_value_at_strobe=strobe_base,transactions=cand69[26:],
             physical_reset_known=False,ready_or_ack=False)]
    r69_generic_result=dict(kind='generic_field_rmw',claims_original_values=False,transactions=generic69,
                            physical_reset_known=False,ready_or_ack=False)
    r69_neighbors_result=dict(values=r69_neighbors,physical_reset_known=False,ready_or_ack=False)
    # r79: two opaque 32-bit words of the HTP selector-102 group through the companion device: 0xf5400e10 (core
    # offset 0x850; the r78 dynamic stop b71668 stored 1 there) and 0xf5400610 (core offset 0x50; static base0
    # order e10 -> 610, #662/#663). Authoritative names/fields/effects are UNKNOWN: plain full-width storage, no
    # RMW/set_bit contract, no mask, no fixed read-back. The candidate replay (fresh_actual=false) is kept apart
    # from the generic storage checks; the actual 0x610 value is UNKNOWN and is NOT guessed.
    w610=0xf5400610;we10=0xf5400e10
    logfile=cp.out/(cp.side+'.stderr');before=logfile.stat().st_size
    r79_neighbors=[cp.read(we10-4),cp.read(we10+4),cp.read(we10+1),cp.read(we10+2),
                   cp.read(w610-4),cp.read(w610+4),cp.read(w610+1),cp.read(w610+2)]
    need('CP_HTP' not in logfile.read_bytes()[before:].decode(errors='replace'),
         'An r79 word window leaked onto a neighbour or unaligned word')
    # Candidate for 0xe10 only: the single observed store of 1 and the same-address read the accessor performs next.
    s0=logfile.stat().st_size
    need(cp.read(we10)==0,'r79 0xe10 initial value differs')
    cp.write(we10,1);need(cp.read(we10)==1,'r79 0xe10 candidate 1 read-back differs')
    cand79=htp_lines(s0)
    need(cand79==['op=read offset=0x850 value=0x0 result=0','op=write offset=0x850 value=0x1 result=0',
                 'op=read offset=0x850 value=0x1 result=0'],'r79 0xe10 candidate transactions differ: '+repr(cand79))
    # Generic opaque storage for both words (no claim about original CP values).
    g0=logfile.stat().st_size
    for addr in (we10,w610):
        for v in (0xffffffff,0xa5a55a5a,0x80000000,0):
            cp.write(addr,v);need(cp.read(addr)==v,'r79 opaque storage read-back differs at '+hex(addr))
    generic79=htp_lines(g0)
    need(len(generic79)==16,'r79 generic transaction count differs')
    # Structural rejects: sub-word and unaligned accesses never reach the core (no CP_HTP line, state unchanged).
    r0=logfile.stat().st_size
    for addr in (we10,w610):
        cp.qtest('writeb %#x 0xff'%addr);cp.qtest('writew %#x 0xff00'%addr);cp.qtest('writel %#x 0xdeadbeef'%(addr+2))
    need(cp.read(we10)==0 and cp.read(w610)==0,'r79 sub-word/unaligned write changed a word')
    struct79=htp_lines(r0)
    need(struct79==['op=read offset=0x850 value=0x0 result=0','op=read offset=0x50 value=0x0 result=0'],
         'r79 sub-word/unaligned writes reached the core: '+repr(struct79))
    r79_groups=[
        dict(name='WORD_0E10',kind='candidate',fresh_actual=False,device='a7c2-cp-htp-ext',base=hex(we10),core_offset='0x850',bytes=4,
             source='#656 r78 dynamic stop: b71662 str r1,[r0,r2] with r0=0xe10, r1=1; the same-address ldr did not execute there',
             candidate_value=1,transactions=cand79,authoritative_name_known=False,
             physical_reset_known=False,ready_or_ack=False),
        dict(name='WORD_0610',kind='opaque_storage',fresh_actual=False,device='a7c2-cp-htp-ext',base=hex(w610),core_offset='0x50',bytes=4,
             source='static base0 selector-102 order e10 -> 610 (#662/#663); the actual value is UNKNOWN and not guessed',
             candidate_value=None,transactions=[],authoritative_name_known=False,
             physical_reset_known=False,ready_or_ack=False)]
    r79_generic_result=dict(kind='opaque_full_width_storage',claims_original_values=False,transactions=generic79,
                            physical_reset_known=False,ready_or_ack=False)
    r79_neighbors_result=dict(values=r79_neighbors,structural_reject_readback=struct79,
                              physical_reset_known=False,ready_or_ack=False)
    # r80: selector-103 e20/620 and selector-104 static-candidate e30/630. e20's candidate replay is the
    # r79g-observed store of 1; 620 has no guessed value. selector-104 has no candidate replay at all.
    we20=0xf5400e20;w620=0xf5400620;we30=0xf5400e30;w630=0xf5400630
    logfile=cp.out/(cp.side+'.stderr');before=logfile.stat().st_size
    r80_neighbors=[]
    for addr in (we20,w620,we30,w630):
        r80_neighbors += [cp.read(addr-4),cp.read(addr+4),cp.read(addr+1),cp.read(addr+2)]
    need('CP_HTP' not in logfile.read_bytes()[before:].decode(errors='replace'),
         'An r80 word window leaked onto a neighbour or unaligned word')
    s0=logfile.stat().st_size
    need(cp.read(we20)==0,'r80 0xe20 initial value differs')
    cp.write(we20,1);need(cp.read(we20)==1,'r80 0xe20 candidate 1 read-back differs')
    cand80=htp_lines(s0)
    need(cand80==['op=read offset=0x860 value=0x0 result=0','op=write offset=0x860 value=0x1 result=0',
                 'op=read offset=0x860 value=0x1 result=0'],'r80 0xe20 candidate transactions differ: '+repr(cand80))
    g0=logfile.stat().st_size
    for addr in (we20,w620,we30,w630):
        for v in (0xffffffff,0xa5a55a5a,0x80000000,0):
            cp.write(addr,v);need(cp.read(addr)==v,'r80 opaque storage read-back differs at '+hex(addr))
    generic80=htp_lines(g0)
    need(len(generic80)==32,'r80 generic transaction count differs')
    r0=logfile.stat().st_size
    for addr in (we20,w620,we30,w630):
        cp.qtest('writeb %#x 0xff'%addr);cp.qtest('writew %#x 0xff00'%addr);cp.qtest('writel %#x 0xdeadbeef'%(addr+2))
    for addr in (we20,w620,we30,w630):
        need(cp.read(addr)==0,'r80 sub-word/unaligned write changed a word')
    struct80=htp_lines(r0)
    need(struct80==['op=read offset=0x860 value=0x0 result=0','op=read offset=0x60 value=0x0 result=0',
                   'op=read offset=0x870 value=0x0 result=0','op=read offset=0x70 value=0x0 result=0'],
         'r80 sub-word/unaligned accesses reached the core: '+repr(struct80))
    r80_groups=[
        dict(name='WORD_0E20',group='selector103',kind='candidate',fresh_actual=False,device='a7c2-cp-htp-ext',base=hex(we20),core_offset='0x860',bytes=4,
             source='#664/#665 r79g: selector 103 -> b71662, r0=0xe20, r1=1, then the unmapped store aborted',candidate_value=1,
             transactions=cand80,authoritative_name_known=False,physical_reset_known=False,ready_or_ack=False),
        dict(name='WORD_0620',group='selector103',kind='opaque_storage',fresh_actual=False,device='a7c2-cp-htp-ext',base=hex(w620),core_offset='0x60',bytes=4,
             source='static base0 selector-103 order e20 -> 620 (#662); actual value UNKNOWN until observed',candidate_value=None,
             transactions=[],authoritative_name_known=False,physical_reset_known=False,ready_or_ack=False),
        dict(name='WORD_0E30',group='selector104_static_candidate',kind='static_candidate',fresh_actual=False,device='a7c2-cp-htp-ext',base=hex(we30),core_offset='0x870',bytes=4,
             source='static base0 selector-104 order e30 -> 630 (#662); no fresh consumption claim',candidate_value=None,
             transactions=[],authoritative_name_known=False,physical_reset_known=False,ready_or_ack=False),
        dict(name='WORD_0630',group='selector104_static_candidate',kind='static_candidate',fresh_actual=False,device='a7c2-cp-htp-ext',base=hex(w630),core_offset='0x70',bytes=4,
             source='static base0 selector-104 order e30 -> 630 (#662); no fresh consumption claim',candidate_value=None,
             transactions=[],authoritative_name_known=False,physical_reset_known=False,ready_or_ack=False)]
    r80_generic_result=dict(kind='opaque_full_width_storage',claims_original_values=False,transactions=generic80,
                            physical_reset_known=False,ready_or_ack=False)
    r80_neighbors_result=dict(values=r80_neighbors,structural_reject_readback=struct80,
                              physical_reset_known=False,ready_or_ack=False)
    # r104: selector-118 opaque words through the companion device: 0xf54004f4 (the r103b dynamic stop, b7164e stored 1;
    # dispatched by absolute address because it lies 0xcc below the window base) and its +0x800 pair 0xf5400cf4 (core
    # offset 0x734). The 0x4f4 candidate replay is the single dynamic store of 1 followed by the static 4 and 16; the
    # 0xcf4 1/4/16 order is static here. Unmapped neighbours and sub-word/unaligned accesses stay
    # rejected; both words are independent opaque full-width storage (fresh_actual=false). Expected 41 transactions.
    w4f4=0xf54004f4;wcf4=0xf5400cf4
    logfile=cp.out/(cp.side+'.stderr');before=logfile.stat().st_size
    r104_neighbors=[cp.read(addr) for addr in (w4f4-8,w4f4+8,w4f4+1,w4f4+2,wcf4-8,wcf4+4,wcf4+1,wcf4+2)]
    need('CP_HTP' not in logfile.read_bytes()[before:].decode(errors='replace'),
         'An r104 word window leaked onto a neighbour or unaligned word')
    s0=logfile.stat().st_size
    need(cp.read(w4f4)==0,'r104 0x4f4 initial value differs')
    for v in (1,4,16):
        cp.write(w4f4,v);need(cp.read(w4f4)==v,'r104 0x4f4 candidate read-back differs for %d'%v)
    cand104=htp_lines(s0)
    need(cand104==['op=read offset=0xf54004f4 value=0x0 result=0','op=write offset=0xf54004f4 value=0x1 result=0','op=read offset=0xf54004f4 value=0x1 result=0',
                  'op=write offset=0xf54004f4 value=0x4 result=0','op=read offset=0xf54004f4 value=0x4 result=0',
                  'op=write offset=0xf54004f4 value=0x10 result=0','op=read offset=0xf54004f4 value=0x10 result=0'],
         'r104 0x4f4 candidate transactions differ: '+repr(cand104))
    s1=logfile.stat().st_size
    need(cp.read(wcf4)==0,'r104 0xcf4 initial value differs')
    for v in (1,4,16):
        cp.write(wcf4,v);need(cp.read(wcf4)==v,'r104 0xcf4 static-order read-back differs for %d'%v)
    static104=htp_lines(s1)
    need(static104==['op=read offset=0x734 value=0x0 result=0','op=write offset=0x734 value=0x1 result=0','op=read offset=0x734 value=0x1 result=0',
                    'op=write offset=0x734 value=0x4 result=0','op=read offset=0x734 value=0x4 result=0',
                    'op=write offset=0x734 value=0x10 result=0','op=read offset=0x734 value=0x10 result=0'],
         'r104 0xcf4 static-order transactions differ: '+repr(static104))
    g0=logfile.stat().st_size
    for addr in (w4f4,wcf4):
        for v in (0xffffffff,0xa5a55a5a,0x80000000,0):
            cp.write(addr,v);need(cp.read(addr)==v,'r104 opaque storage read-back differs at '+hex(addr))
    generic104=htp_lines(g0)
    need(len(generic104)==16,'r104 generic transaction count differs')
    i0=logfile.stat().st_size
    cp.write(w4f4,0x1234);need(cp.read(wcf4)==0,'r104 0xcf4 changed after a 0x4f4 write')
    cp.write(wcf4,0x5678);need(cp.read(w4f4)==0x1234,'r104 0x4f4 changed after a 0xcf4 write')
    need(cp.read(wcf4)==0x5678,'r104 0xcf4 isolation read-back differs')
    isolation104=htp_lines(i0)
    need(isolation104==['op=write offset=0xf54004f4 value=0x1234 result=0','op=read offset=0x734 value=0x0 result=0',
                       'op=write offset=0x734 value=0x5678 result=0','op=read offset=0xf54004f4 value=0x1234 result=0',
                       'op=read offset=0x734 value=0x5678 result=0'],'r104 isolation transactions differ: '+repr(isolation104))
    r0=logfile.stat().st_size
    for addr in (w4f4,wcf4):
        cp.qtest('writeb %#x 0xff'%addr);cp.qtest('writew %#x 0xff00'%addr);cp.qtest('writel %#x 0xdeadbeef'%(addr+2))
    need(cp.read(w4f4)==0x1234 and cp.read(wcf4)==0x5678,'r104 sub-word/unaligned write changed a word')
    struct104=htp_lines(r0)
    need(struct104==['op=read offset=0xf54004f4 value=0x1234 result=0','op=read offset=0x734 value=0x5678 result=0'],
         'r104 sub-word/unaligned accesses reached the core: '+repr(struct104))
    f0=logfile.stat().st_size
    cp.write(w4f4,0);cp.write(wcf4,0)
    need(cp.read(w4f4)==0 and cp.read(wcf4)==0,'r104 final zero read-back differs')
    final104=htp_lines(f0)
    need(len(final104)==4,'r104 final zero transaction count differs')
    r104_groups=[
        dict(name='WORD_04F4',group='selector118',kind='candidate',fresh_actual=False,device='a7c2-cp-htp-ext',base=hex(w4f4),dispatch='absolute_address',signed_core_offset='-0xcc',bytes=4,
             source='#853 r103b: selector 118 -> b71648, r0=0x4f0, r1=1 at b7164e aborted; 4 and 16 are the static order (#856)',candidate_value=1,static_values=[4,16],
             transactions=cand104,authoritative_name_known=False,physical_reset_known=False,ready_or_ack=False),
        dict(name='WORD_0CF4',group='selector118',kind='static_candidate',fresh_actual=False,device='a7c2-cp-htp-ext',base=hex(wcf4),dispatch='core_offset',core_offset='0x734',bytes=4,
             source='static selector-118 base+4 order: 0x4f4 <- 1,4,16 then 0xcf4 <- 1,4,16 (#856); no fresh consumption claim',candidate_value=None,
             transactions=static104,authoritative_name_known=False,physical_reset_known=False,ready_or_ack=False)]
    r104_generic_result=dict(kind='opaque_full_width_storage',claims_original_values=False,transactions=generic104,
                             physical_reset_known=False,ready_or_ack=False)
    r104_isolation_result=dict(transactions=isolation104,independent=True,physical_reset_known=False,ready_or_ack=False)
    r104_neighbors_result=dict(values=r104_neighbors,structural_reject_readback=struct104,final_zero=final104,
                              physical_reset_known=False,ready_or_ack=False)
    indices=runpy.run_path(str(HERE/'stage-peripherals.py'))['HTP_SELECTOR_INDICES']
    ext_slots=14+4*len(indices)+1
    r104_model=dict(words=['0xf54004f4','0xf5400cf4'],ext_slots=ext_slots,below_window_word_dispatch='absolute_address',
                    logged_dispatch_offset='0xf54004f4',windows_extended=False,index0_others_mapped=False,
                    index0_others=['0xf5400cf8'],mapped_successors=list(indices),
                    physical_reset_known=False,ready_or_ack=False,irq=False,clock=False,reset=False,side_effects=False,physical_compatible=False)
    # r107: selector-1 opaque words at 0xf5400e00 and 0xf5400600. Candidate values are separate from generic storage;
    # static successors 0x10/0x100/0x400/0x1000 are not fresh_actual. Actual new log lines are 14+16+5+2=37.
    we00=0xf5400e00;w600=0xf5400600
    logfile=cp.out/(cp.side+'.stderr');before=logfile.stat().st_size
    s0=logfile.stat().st_size
    need(cp.read(we00)==0,'r107 e00 reset is not zero')
    cp.write(we00,1);need(cp.read(we00)==1,'r107 e00 candidate 1 read-back differs')
    cp.write(we00,0x10);need(cp.read(we00)==0x10,'r107 e00 candidate 0x10 read-back differs')
    cand_e00=htp_lines(s0)
    need(cand_e00==['op=read offset=0x840 value=0x0 result=0','op=write offset=0x840 value=0x1 result=0','op=read offset=0x840 value=0x1 result=0',
                   'op=write offset=0x840 value=0x10 result=0','op=read offset=0x840 value=0x10 result=0'],
         'r107 e00 candidate transactions differ: '+repr(cand_e00))
    s1=logfile.stat().st_size
    need(cp.read(w600)==0,'r107 600 reset is not zero')
    for v in (1,0x100,0x400,0x1000):
        cp.write(w600,v);need(cp.read(w600)==v,'r107 600 static-order read-back differs for '+hex(v))
    cand_600=htp_lines(s1)
    need(cand_600==['op=read offset=0x40 value=0x0 result=0','op=write offset=0x40 value=0x1 result=0','op=read offset=0x40 value=0x1 result=0',
                   'op=write offset=0x40 value=0x100 result=0','op=read offset=0x40 value=0x100 result=0',
                   'op=write offset=0x40 value=0x400 result=0','op=read offset=0x40 value=0x400 result=0',
                   'op=write offset=0x40 value=0x1000 result=0','op=read offset=0x40 value=0x1000 result=0'],
         'r107 600 candidate transactions differ: '+repr(cand_600))
    g0=logfile.stat().st_size
    for addr in (we00,w600):
        for v in (0xffffffff,0xa5a55a5a,0x80000000,0):
            cp.write(addr,v);need(cp.read(addr)==v,'r107 opaque storage read-back differs at '+hex(addr))
    generic107=htp_lines(g0)
    need(len(generic107)==16,'r107 generic transaction count differs')
    i0=logfile.stat().st_size
    cp.write(we00,0x1234);need(cp.read(w600)==0,'r107 600 changed after e00 write')
    cp.write(w600,0x5678);need(cp.read(we00)==0x1234,'r107 e00 changed after 600 write')
    need(cp.read(w600)==0x5678,'r107 600 isolation read-back differs')
    isolation107=htp_lines(i0)
    need(isolation107==['op=write offset=0x840 value=0x1234 result=0','op=read offset=0x40 value=0x0 result=0',
                       'op=write offset=0x40 value=0x5678 result=0','op=read offset=0x840 value=0x1234 result=0','op=read offset=0x40 value=0x5678 result=0'],
         'r107 isolation transactions differ: '+repr(isolation107))
    # Re-take the log offset here: the candidate/generic/isolation transactions above are legitimate device traffic.
    before=logfile.stat().st_size
    outside=[]
    for addr in (we00-4,we00+4,we00+1,we00+2,w600-4,w600+4,w600+1,w600+2,0xf5400df4,0xf5400e08,0xf54004fc,0xf54005f8):
        outside.append(dict(address=hex(addr),value=cp.read(addr)))
    need('CP_HTP' not in logfile.read_bytes()[before:].decode(errors='replace'),'r107 neighbour/unaligned accesses reached the device')
    r0=logfile.stat().st_size
    for addr in (we00,w600):
        cp.qtest('writeb %#x 0xff'%addr);cp.qtest('writew %#x 0xff00'%addr);cp.qtest('writel %#x 0xdeadbeef'%(addr+2))
    need(cp.read(we00)==0x1234 and cp.read(w600)==0x5678,'r107 sub-word/unaligned write changed a word')
    struct107=htp_lines(r0)
    need(struct107==['op=read offset=0x840 value=0x1234 result=0','op=read offset=0x40 value=0x5678 result=0'],
         'r107 sub-word/unaligned accesses reached the core: '+repr(struct107))
    r107_groups=[
        dict(name='WORD_0E00',group='selector1',kind='candidate',fresh_actual=False,device='a7c2-cp-htp-ext',base=hex(we00),dispatch='core_offset',core_offset='0x840',bytes=4,
             source='#899/#900 r106: selector 1 -> b71662, r0=0xe00, r1=1 at b71668 aborted; 0x10 is the static successor (#899)',candidate_value=1,static_values=[0x10],
             transactions=cand_e00,authoritative_name_known=False,physical_reset_known=False,ready_or_ack=False),
        dict(name='WORD_0600',group='selector1',kind='static_candidate',fresh_actual=False,device='a7c2-cp-htp-ext',base=hex(w600),dispatch='core_offset',core_offset='0x40',bytes=4,
             source='static selector-1 order: 0x600 <- 1,0x100,0x400,0x1000 (#899); no fresh consumption claim',candidate_value=None,
             transactions=cand_600,authoritative_name_known=False,physical_reset_known=False,ready_or_ack=False)]
    r107_generic_result=dict(kind='opaque_full_width_storage',claims_original_values=False,transactions=generic107,
                             physical_reset_known=False,ready_or_ack=False)
    r107_isolation_result=dict(transactions=isolation107,independent=True,physical_reset_known=False,ready_or_ack=False)
    r107_neighbors_result=dict(values=outside,structural_reject_readback=struct107,physical_reset_known=False,ready_or_ack=False)
    r107_model=dict(words=['0xf5400e00','0xf5400600'],ext_slots=ext_slots,core_offsets=['0x840','0x40'],windows_extended=False,
                    not_mapped=['0xf5400df4','0xf5400e04','0xf5400e08','0xf54005f8','0xf5400604'],reject_only=['0xf54004fc'],
                    candidate_new_lines=14,generic_new_lines=16,isolation_new_lines=5,final_new_lines=2,
                    physical_reset_known=False,ready_or_ack=False,irq=False,clock=False,reset=False,dmmcfg_side_effect=False,physical_compatible=False)
    # Only 4f8 was the r107 fault; cf0/4f0 are unconsumed static successors, not status words.
    r108_groups=[]
    words108=((0xf54004f8,0xf54004f8,(0x003c0014,)),(0xf5400cf0,0x730,(1,4,16)),(0xf54004f0,0xf54004f0,(1,4,16)))
    for addr,key,values in words108:
        start=logfile.stat().st_size
        need(cp.read(addr)==0,'r108 reset differs at '+hex(addr))
        expected=['op=read offset=%#x value=0x0 result=0'%key]
        for v in values:
            cp.write(addr,v);need(cp.read(addr)==v,'r108 sequence differs at '+hex(addr))
            expected.extend('op=%s offset=%#x value=%#x result=0'%(op,key,v) for op in ('write','read'))
        lines=htp_lines(start)
        need(lines==expected,'r108 dispatch differs: '+repr(lines))
        fault=addr==0xf54004f8
        r108_groups.append(dict(name='WORD_%04X'%(addr&0xffff),group='selector118',device='a7c2-cp-htp-ext',
            base=hex(addr),bytes=4,dispatch='absolute_address' if key==addr else 'core_offset',key=hex(key),
            kind='candidate' if fault else 'static_candidate',candidate_value=values[0] if fault else None,
            static_values=[] if fault else list(values),fresh_actual=False,transactions=lines,
            authoritative_name_known=False,physical_reset_known=False,ready_or_ack=False))
    start=logfile.stat().st_size
    for addr,_,_ in words108:
        for v in (0xffffffff,0xa5a55a5a,0x80000000,0):
            cp.write(addr,v);need(cp.read(addr)==v,'r108 full-width storage differs at '+hex(addr))
    generic108=htp_lines(start)
    need(len(generic108)==24,'r108 generic transaction count differs')
    start=logfile.stat().st_size
    sentinels=((0xf54004f8,0x80123456),(0xf5400cf0,0x44442222),(0xf54004f0,0x11113333))
    for addr,v in sentinels:
        cp.write(addr,v)
    preserved=sentinels+((w4f4,0),(wcf4,0))
    for addr,v in preserved:
        need(cp.read(addr)==v,'r108 isolation differs at '+hex(addr))
    isolation108=htp_lines(start)
    need(len(isolation108)==8,'r108 isolation transaction count differs')
    start=logfile.stat().st_size
    holes=(0xf54004ec,0xf5400cec,0xf5400cf8)  # 504/d04 are now data; 4fc is reject-only.
    for addr in (holes[0],0xf54004fc,*holes[1:]):
        cp.read(addr);cp.write(addr,0xdeadbeef)
    for addr,_,_ in words108:
        for width,delta in (('b',0),('w',0),('w',3),('l',1),('l',2),('l',3)):
            cp.qtest('read%s %#x'%(width,addr+delta))
            cp.qtest('write%s %#x 0xff'%(width,addr+delta))
    need('CP_HTP' not in logfile.read_bytes()[start:].decode(errors='replace'),'r108 invalid access reached HTP')
    start=logfile.stat().st_size
    for addr,v in preserved:
        need(cp.read(addr)==v,'r108 rejected write changed '+hex(addr))
    final108=htp_lines(start)
    need(final108==isolation108[-5:],'r108 final readback differs')
    # The old invalid probes never produced core lines; preserve every logged byte.
    prefix=[line for line in logfile.read_bytes().splitlines(True) if line.startswith(b'CP_HTP ')]
    digest=hashlib.sha256(b''.join(prefix)).hexdigest()
    need(len(prefix)==1970 and digest=='7d5d5fbacee3980042d28de2d64eadda56b0323ea18375e166ae24f81d297ac3',
         'HTP r108 transaction prefix differs: '+digest)
    # r128: five JPEG_IEC_MTG syncsel words at 0xf5410bc0..0xf5410bd0 (core 0x10600..0x10610)
    # and 0x830 bits24..28. The original 0x5378bc setter RMWs low6=7 and bits16..17=1;
    # the 0x5384a0 setter then sets bit 24+index on 0x830. No ready/ack/IRQ claim.
    r128_base=0xf5410bc0
    r128_words=[r128_base+4*i for i in range(5)]
    r128_before=logfile.stat().st_size
    r128_initial=[]
    for addr in r128_words:
        current=cp.read(addr)
        r128_initial.append(current)
        need(current==0,'r128 syncsel initial value differs at '+hex(addr))
        want=(current & ~0x0003003f)|0x00010007
        cp.write(addr,want)
        need(cp.read(addr)==want,'r128 syncsel RMW readback differs at '+hex(addr))
    r128_seq=htp_lines(r128_before)
    r128_bad_start=logfile.stat().st_size
    r128_bad_writes=[rejected_write(cp,r128_words[0],0x40,'CP_HTP'),
                     rejected_write(cp,r128_words[0],0x00040000,'CP_HTP'),
                     rejected_write(cp,r128_words[0],0x80000000,'CP_HTP')]
    need(cp.read(r128_words[0])==0x00010007,'r128 rejected write changed word0')
    cp.write(r128_words[0],0x0003003f)
    need(cp.read(r128_words[0])==0x0003003f,'r128 max mask value differs')
    for addr in r128_words[1:]:
        need(cp.read(addr)==0x00010007,'r128 syncsel isolation differs at '+hex(addr))
    r128_after_bad=htp_lines(r128_bad_start)
    r128_neighbor_start=logfile.stat().st_size
    # r136 maps 0xf5410aa8..0xf5410bbc, so the lower neighbour r128_base-4 = 0xf5410bbc is now a
    # legitimate r136 word; only the upper neighbour beyond the JPEG_IEC window is still unmapped.
    r128_neighbors=[cp.read(r128_base+0x14)]
    r128_lower=cp.read(r128_base-4)
    need(r128_lower==0,'r136 neighbour before the JPEG_IEC window is not zero')
    r128_lower_lines=htp_lines(r128_neighbor_start)
    need(r128_lower_lines==['op=read offset=0xf5410bbc value=0x0 result=0'],
         'r136 lower neighbour readback differs: '+repr(r128_lower_lines))
    r128_upper_start=logfile.stat().st_size
    need(b'CP_HTP ' not in logfile.read_bytes()[r128_upper_start:],
         'r128 syncsel window leaked onto a neighbour')
    r128_830_start=logfile.stat().st_size
    need(cp.read(b830)==0x1f,'r128 0x830 initial value differs')
    r128_b830=[0x1f]
    want=0x1f
    for bit in range(24,29):
        want|=1<<bit
        cp.write(b830,want)
        need(cp.read(b830)==want,'r128 0x830 cumulative value differs')
        r128_b830.append(want)
    r128_b830_bad=[rejected_write(cp,b830,0x20000000,'CP_HTP'),
                   rejected_write(cp,b830,0x20,'CP_HTP'),
                   rejected_write(cp,b830,0x80000000,'CP_HTP')]
    need(cp.read(b830)==0x1f00001f,'r128 0x830 rejected write changed value')
    cp.write(b830,0x1f)
    need(cp.read(b830)==0x1f,'r128 0x830 restore differs')
    r128_b830_lines=htp_lines(r128_830_start)
    r128_result=dict(device='a7c2-cp-htp-ext',words=[hex(x) for x in r128_words],
                     window_base=hex(r128_base),window_bytes=0x14,
                     core_offsets=['0x10600','0x10604','0x10608','0x1060c','0x10610'],
                     mask=0x0003003f,initial=r128_initial,original_rmw=r128_seq,
                     bad_writes=r128_bad_writes,after_bad=r128_after_bad,
                     neighbors=dict(lower=hex(r128_base-4),upper=hex(r128_base+0x14)),
                     bit_table_0x830=dict(start='0x1f',sequence=r128_b830,
                                          bad_writes=r128_b830_bad,lines=r128_b830_lines,
                                          final='0x1f'),
                     fresh_actual=False,functional_reset=0,physical_reset_known=False,
                     ready_or_ack=False,irq=False)
    # r130: selector-19 opaque words 0xf54008d0 and 0xf54000d0 on the second
    # a7c2-cp-htp-ext instance (`r130-words`). Original 0x52cc9c TBH case r0=19
    # (0x52d000) writes 1,4 to 0xf54008d0 and 1,4 to 0xf54000d0 through b71662/b7162e.
    # Plain full-width storage only; no mask, fixed readback, ready/ack or IRQ claim.
    w8d0=0xf54008d0;wd0=0xf54000d0
    r130_groups=[]
    r130_specs=((w8d0,0x310,'core_offset','0x310',1,[4]),
                (wd0,wd0,'absolute_address','-0x4f0',None,[1,4]))
    for addr,key,dispatch,core,dv,sv in r130_specs:
        start=logfile.stat().st_size
        need(cp.read(addr)==0,'r130 reset differs at '+hex(addr))
        expected=['op=read offset=%#x value=0x0 result=0'%key]
        vals=([dv] if dv is not None else [])+list(sv)
        for v in vals:
            cp.write(addr,v);need(cp.read(addr)==v,'r130 sequence differs at '+hex(addr))
            expected.extend('op=%s offset=%#x value=%#x result=0'%(op,key,v) for op in ('write','read'))
        lines=htp_lines(start)
        need(lines==expected,'r130 dispatch differs: '+repr(lines))
        r130_groups.append(dict(name='WORD_%04X'%(addr&0xffff),group='selector19',
            device='a7c2-cp-htp-ext',secondary_instance=True,base=hex(addr),bytes=4,
            dispatch=dispatch,key=hex(key),core_offset=core,
            kind='candidate' if dv is not None else 'static_candidate',candidate_value=dv,
            static_values=sv,fresh_actual=False,transactions=lines,
            authoritative_name_known=False,physical_reset_known=False,ready_or_ack=False))
    start=logfile.stat().st_size
    for addr in (w8d0,wd0):
        for v in (0xffffffff,0xa5a55a5a,0x80000000,0):
            cp.write(addr,v);need(cp.read(addr)==v,'r130 full-width storage differs at '+hex(addr))
    generic130=htp_lines(start)
    need(len(generic130)==16,'r130 generic transaction count differs')
    start=logfile.stat().st_size
    sentinels130=((w8d0,0x12345678),(wd0,0x9abcdef0))
    for addr,v in sentinels130:
        cp.write(addr,v)
    for addr,v in sentinels130:
        need(cp.read(addr)==v,'r130 isolation differs at '+hex(addr))
    need(cp.read(0xf54004f8)==0x80123456,'r130 isolation changed r108 sentinel 0x04f8')
    isolation130=htp_lines(start)
    need(isolation130==[
        'op=write offset=0x310 value=0x12345678 result=0',
        'op=write offset=0xf54000d0 value=0x9abcdef0 result=0',
        'op=read offset=0x310 value=0x12345678 result=0',
        'op=read offset=0xf54000d0 value=0x9abcdef0 result=0',
        'op=read offset=0xf54004f8 value=0x80123456 result=0'],
        'r130 isolation transactions differ: '+repr(isolation130))
    start=logfile.stat().st_size
    for addr in (w8d0-4,w8d0+4,wd0-4,wd0+4):
        cp.read(addr);cp.write(addr,0xdeadbeef)
    for addr in (w8d0,wd0):
        for width,delta in (('b',0),('w',0),('w',3),('l',1),('l',2),('l',3)):
            cp.qtest('read%s %#x'%(width,addr+delta))
            cp.qtest('write%s %#x 0xff'%(width,addr+delta))
    need('CP_HTP' not in logfile.read_bytes()[start:].decode(errors='replace'),'r130 invalid access reached HTP')
    start=logfile.stat().st_size
    for addr,v in sentinels130:
        need(cp.read(addr)==v,'r130 rejected write changed '+hex(addr))
    final130=htp_lines(start)
    need(len(final130)==2,'r130 final readback differs')
    r130_result=dict(device='a7c2-cp-htp-ext',secondary_instance=True,property='r130-words',
                     windows=[[hex(w8d0),4],[hex(wd0),4]],words=[hex(w8d0),hex(wd0)],
                     core_offsets=['0x310','-0x4f0'],groups=r130_groups,
                     generic=generic130,isolation=isolation130,final=final130,
                     neighbors=dict(not_mapped=list(map(hex,(w8d0-4,w8d0+4,wd0-4,wd0+4))),
                                    subword_unaligned_rejected=True,
                                    structural_reject_readback=final130),
                     fresh_actual=False,functional_reset=0,physical_reset_known=False,
                     ready_or_ack=False,irq=False,clock=False,reset=False,
                     dmmcfg_side_effect=False,side_effects=False,physical_compatible=False)
    # r131: selector-93 opaque words 0xf5400810 and 0xf5400010 on the third
    # a7c2-cp-htp-ext instance (`r131-words`). Original 0x52cc9c TBH case r0=0x5d (93)
    # (0x52d9da) writes 1,0x10 to 0xf5400810 and 1,0x10,0x100,0x400 to 0xf5400010.
    # Plain full-width storage only; no mask, fixed readback, ready/ack or IRQ claim.
    w810=0xf5400810;w010=0xf5400010
    r131_groups=[]
    r131_specs=((w810,0x250,'core_offset','0x250',1,[0x10]),
                (w010,w010,'absolute_address','-0x5b0',None,[1,0x10,0x100,0x400]))
    for addr,key,dispatch,core,dv,sv in r131_specs:
        start=logfile.stat().st_size
        need(cp.read(addr)==0,'r131 reset differs at '+hex(addr))
        expected=['op=read offset=%#x value=0x0 result=0'%key]
        vals=([dv] if dv is not None else [])+list(sv)
        for v in vals:
            cp.write(addr,v);need(cp.read(addr)==v,'r131 sequence differs at '+hex(addr))
            expected.extend('op=%s offset=%#x value=%#x result=0'%(op,key,v) for op in ('write','read'))
        lines=htp_lines(start)
        need(lines==expected,'r131 dispatch differs: '+repr(lines))
        r131_groups.append(dict(name='WORD_%04X'%(addr&0xffff),group='selector93',
            device='a7c2-cp-htp-ext',third_instance=True,base=hex(addr),bytes=4,
            dispatch=dispatch,key=hex(key),core_offset=core,
            kind='candidate' if dv is not None else 'static_candidate',candidate_value=dv,
            static_values=sv,fresh_actual=False,transactions=lines,
            authoritative_name_known=False,physical_reset_known=False,ready_or_ack=False))
    start=logfile.stat().st_size
    for addr in (w810,w010):
        for v in (0xffffffff,0xa5a55a5a,0x80000000,0):
            cp.write(addr,v);need(cp.read(addr)==v,'r131 full-width storage differs at '+hex(addr))
    generic131=htp_lines(start)
    need(len(generic131)==16,'r131 generic transaction count differs')
    start=logfile.stat().st_size
    sentinels131=((w810,0x12345678),(w010,0x9abcdef0))
    for addr,v in sentinels131:
        cp.write(addr,v)
    for addr,v in sentinels131:
        need(cp.read(addr)==v,'r131 isolation differs at '+hex(addr))
    need(cp.read(0xf54004f8)==0x80123456,'r131 isolation changed r108 sentinel 0x04f8')
    isolation131=htp_lines(start)
    need(isolation131==[
        'op=write offset=0x250 value=0x12345678 result=0',
        'op=write offset=0xf5400010 value=0x9abcdef0 result=0',
        'op=read offset=0x250 value=0x12345678 result=0',
        'op=read offset=0xf5400010 value=0x9abcdef0 result=0',
        'op=read offset=0xf54004f8 value=0x80123456 result=0'],
        'r131 isolation transactions differ: '+repr(isolation131))
    start=logfile.stat().st_size
    for addr in (w810-4,w810+4,w010-4,w010+4):
        cp.read(addr);cp.write(addr,0xdeadbeef)
    for addr in (w810,w010):
        for width,delta in (('b',0),('w',0),('w',3),('l',1),('l',2),('l',3)):
            cp.qtest('read%s %#x'%(width,addr+delta))
            cp.qtest('write%s %#x 0xff'%(width,addr+delta))
    need('CP_HTP' not in logfile.read_bytes()[start:].decode(errors='replace'),'r131 invalid access reached HTP')
    start=logfile.stat().st_size
    for addr,v in sentinels131:
        need(cp.read(addr)==v,'r131 rejected write changed '+hex(addr))
    final131=htp_lines(start)
    need(len(final131)==2,'r131 final readback differs')
    r131_result=dict(device='a7c2-cp-htp-ext',third_instance=True,property='r131-words',
                     windows=[[hex(w810),4],[hex(w010),4]],words=[hex(w810),hex(w010)],
                     core_offsets=['0x250','-0x5b0'],groups=r131_groups,
                     generic=generic131,isolation=isolation131,final=final131,
                     neighbors=dict(not_mapped=list(map(hex,(w810-4,w810+4,w010-4,w010+4))),
                                    subword_unaligned_rejected=True,
                                    structural_reject_readback=final131),
                     fresh_actual=False,functional_reset=0,physical_reset_known=False,
                     ready_or_ack=False,irq=False,clock=False,reset=False,
                     dmmcfg_side_effect=False,side_effects=False,physical_compatible=False)
    # r132: selector-21 opaque words 0xf5400840 and 0xf5400040 on the fourth
    # a7c2-cp-htp-ext instance (`r132-words`). Original 0x52cc9c TBH case r0=0x15 (21)
    # (0x52d022) writes 1,4,0x10 to 0xf5400840 and 1,4,0x10 to 0xf5400040.
    # Plain full-width storage only; no mask, fixed readback, ready/ack or IRQ claim.
    w840=0xf5400840;w040=0xf5400040
    r132_groups=[]
    r132_specs=((w840,0x280,'core_offset','0x280',1,[4,0x10]),
                (w040,w040,'absolute_address','-0x580',None,[1,4,0x10]))
    for addr,key,dispatch,core,dv,sv in r132_specs:
        start=logfile.stat().st_size
        need(cp.read(addr)==0,'r132 reset differs at '+hex(addr))
        expected=['op=read offset=%#x value=0x0 result=0'%key]
        vals=([dv] if dv is not None else [])+list(sv)
        for v in vals:
            cp.write(addr,v);need(cp.read(addr)==v,'r132 sequence differs at '+hex(addr))
            expected.extend('op=%s offset=%#x value=%#x result=0'%(op,key,v) for op in ('write','read'))
        lines=htp_lines(start)
        need(lines==expected,'r132 dispatch differs: '+repr(lines))
        r132_groups.append(dict(name='WORD_%04X'%(addr&0xffff),group='selector21',
            device='a7c2-cp-htp-ext',fourth_instance=True,base=hex(addr),bytes=4,
            dispatch=dispatch,key=hex(key),core_offset=core,
            kind='candidate' if dv is not None else 'static_candidate',candidate_value=dv,
            static_values=sv,fresh_actual=False,transactions=lines,
            authoritative_name_known=False,physical_reset_known=False,ready_or_ack=False))
    start=logfile.stat().st_size
    for addr in (w840,w040):
        for v in (0xffffffff,0xa5a55a5a,0x80000000,0):
            cp.write(addr,v);need(cp.read(addr)==v,'r132 full-width storage differs at '+hex(addr))
    generic132=htp_lines(start)
    need(len(generic132)==16,'r132 generic transaction count differs')
    start=logfile.stat().st_size
    sentinels132=((w840,0x12345678),(w040,0x9abcdef0))
    for addr,v in sentinels132:
        cp.write(addr,v)
    for addr,v in sentinels132:
        need(cp.read(addr)==v,'r132 isolation differs at '+hex(addr))
    need(cp.read(0xf54004f8)==0x80123456,'r132 isolation changed r108 sentinel 0x04f8')
    isolation132=htp_lines(start)
    need(isolation132==[
        'op=write offset=0x280 value=0x12345678 result=0',
        'op=write offset=0xf5400040 value=0x9abcdef0 result=0',
        'op=read offset=0x280 value=0x12345678 result=0',
        'op=read offset=0xf5400040 value=0x9abcdef0 result=0',
        'op=read offset=0xf54004f8 value=0x80123456 result=0'],
        'r132 isolation transactions differ: '+repr(isolation132))
    start=logfile.stat().st_size
    for addr in (w840-4,w840+4,w040-4,w040+4):
        cp.read(addr);cp.write(addr,0xdeadbeef)
    for addr in (w840,w040):
        for width,delta in (('b',0),('w',0),('w',3),('l',1),('l',2),('l',3)):
            cp.qtest('read%s %#x'%(width,addr+delta))
            cp.qtest('write%s %#x 0xff'%(width,addr+delta))
    need('CP_HTP' not in logfile.read_bytes()[start:].decode(errors='replace'),'r132 invalid access reached HTP')
    start=logfile.stat().st_size
    for addr,v in sentinels132:
        need(cp.read(addr)==v,'r132 rejected write changed '+hex(addr))
    final132=htp_lines(start)
    need(len(final132)==2,'r132 final readback differs')
    r132_result=dict(device='a7c2-cp-htp-ext',fourth_instance=True,property='r132-words',
                     windows=[[hex(w840),4],[hex(w040),4]],words=[hex(w840),hex(w040)],
                     core_offsets=['0x280','-0x580'],groups=r132_groups,
                     generic=generic132,isolation=isolation132,final=final132,
                     neighbors=dict(not_mapped=list(map(hex,(w840-4,w840+4,w040-4,w040+4))),
                                    subword_unaligned_rejected=True,
                                    structural_reject_readback=final132),
                     fresh_actual=False,functional_reset=0,physical_reset_known=False,
                     ready_or_ack=False,irq=False,clock=False,reset=False,
                     dmmcfg_side_effect=False,side_effects=False,physical_compatible=False)
    # r133: selector-22 opaque words 0xf5400850 and 0xf5400050 on the fifth
    # a7c2-cp-htp-ext instance (`r133-words`). Original 0x52cc9c TBH case r0=0x16 (22)
    # (0x52d056) writes 1,4,0x10 to 0xf5400850 and 1,4,0x10 to 0xf5400050.
    # Plain full-width storage only; no mask, fixed readback, ready/ack or IRQ claim.
    w850=0xf5400850;w050=0xf5400050
    r133_groups=[]
    r133_specs=((w850,0x290,'core_offset','0x290',1,[4,0x10]),
                (w050,w050,'absolute_address','-0x570',None,[1,4,0x10]))
    for addr,key,dispatch,core,dv,sv in r133_specs:
        start=logfile.stat().st_size
        need(cp.read(addr)==0,'r133 reset differs at '+hex(addr))
        expected=['op=read offset=%#x value=0x0 result=0'%key]
        vals=([dv] if dv is not None else [])+list(sv)
        for v in vals:
            cp.write(addr,v);need(cp.read(addr)==v,'r133 sequence differs at '+hex(addr))
            expected.extend('op=%s offset=%#x value=%#x result=0'%(op,key,v) for op in ('write','read'))
        lines=htp_lines(start)
        need(lines==expected,'r133 dispatch differs: '+repr(lines))
        r133_groups.append(dict(name='WORD_%04X'%(addr&0xffff),group='selector22',
            device='a7c2-cp-htp-ext',fifth_instance=True,base=hex(addr),bytes=4,
            dispatch=dispatch,key=hex(key),core_offset=core,
            kind='candidate' if dv is not None else 'static_candidate',candidate_value=dv,
            static_values=sv,fresh_actual=False,transactions=lines,
            authoritative_name_known=False,physical_reset_known=False,ready_or_ack=False))
    start=logfile.stat().st_size
    for addr in (w850,w050):
        for v in (0xffffffff,0xa5a55a5a,0x80000000,0):
            cp.write(addr,v);need(cp.read(addr)==v,'r133 full-width storage differs at '+hex(addr))
    generic133=htp_lines(start)
    need(len(generic133)==16,'r133 generic transaction count differs')
    start=logfile.stat().st_size
    sentinels133=((w850,0x12345678),(w050,0x9abcdef0))
    for addr,v in sentinels133:
        cp.write(addr,v)
    for addr,v in sentinels133:
        need(cp.read(addr)==v,'r133 isolation differs at '+hex(addr))
    need(cp.read(0xf54004f8)==0x80123456,'r133 isolation changed r108 sentinel 0x04f8')
    isolation133=htp_lines(start)
    need(isolation133==[
        'op=write offset=0x290 value=0x12345678 result=0',
        'op=write offset=0xf5400050 value=0x9abcdef0 result=0',
        'op=read offset=0x290 value=0x12345678 result=0',
        'op=read offset=0xf5400050 value=0x9abcdef0 result=0',
        'op=read offset=0xf54004f8 value=0x80123456 result=0'],
        'r133 isolation transactions differ: '+repr(isolation133))
    start=logfile.stat().st_size
    for addr in (w850-4,w850+4,w050-4,w050+4):
        cp.read(addr);cp.write(addr,0xdeadbeef)
    for addr in (w850,w050):
        for width,delta in (('b',0),('w',0),('w',3),('l',1),('l',2),('l',3)):
            cp.qtest('read%s %#x'%(width,addr+delta))
            cp.qtest('write%s %#x 0xff'%(width,addr+delta))
    need('CP_HTP' not in logfile.read_bytes()[start:].decode(errors='replace'),'r133 invalid access reached HTP')
    start=logfile.stat().st_size
    for addr,v in sentinels133:
        need(cp.read(addr)==v,'r133 rejected write changed '+hex(addr))
    final133=htp_lines(start)
    need(len(final133)==2,'r133 final readback differs')
    r133_result=dict(device='a7c2-cp-htp-ext',fifth_instance=True,property='r133-words',
                     windows=[[hex(w850),4],[hex(w050),4]],words=[hex(w850),hex(w050)],
                     core_offsets=['0x290','-0x570'],groups=r133_groups,
                     generic=generic133,isolation=isolation133,final=final133,
                     neighbors=dict(not_mapped=list(map(hex,(w850-4,w850+4,w050-4,w050+4))),
                                    subword_unaligned_rejected=True,
                                    structural_reject_readback=final133),
                     fresh_actual=False,functional_reset=0,physical_reset_known=False,
                     ready_or_ack=False,irq=False,clock=False,reset=False,
                     dmmcfg_side_effect=False,side_effects=False,physical_compatible=False)
    # r134/r135: every remaining 0x52cc9c TBH word mapped in bulk: one sorted core key table plus seven
    # companion banks (r134-bank 0..6; 31x6 + 2 windows). r135 uses the tail-jump-corrected v2 table: 190
    # words (absolute 0xf5400120/0xf5400130 and core key 0x30 -> 0xf54005f0 added, 79 value lists
    # corrected). Two words already lie inside existing windows (0xf54005c0 main, 0xf5400dc0 DD4) and
    # only need core acceptance. Replay the exact static write values of each word (store + readback).
    stage134=runpy.run_path(str(HERE/'stage-peripherals.py'))
    table134=stage134['HTP_R134_TABLE']; banks134=stage134['HTP_EXT_R134_BANKS']; counts134=stage134['HTP_R134_BANK_COUNTS']
    need(len(table134)==stage134['HTP_R134_WORD_COUNT']==190 and len(banks134)==stage134['HTP_R134_BANK_COUNT']==7
         and counts134==[31,31,31,31,31,31,2] and [len(b) for b in banks134]==counts134
         and sum(counts134)==stage134['HTP_R134_WINDOW_COUNT']==188,'r134 table shape differs')
    need([x[2] for x in table134]==sorted({x[2] for x in table134}) and table134[0][2]==0,'r134 keys not sorted/unique or key 0 missing')
    need(all((x[1]=='core_offset')==(x[0]>=0x5c0) and
             x[2]==((x[0]-0x5c0) if x[0]>=0x5c0 else 0xf5400000+x[0]) and list(x[3])==sorted(set(x[3])) and x[3] for x in table134),
         'r134 dispatch/key derivation differs')
    need(sum(1 for x in table134 if not x[5])==2 and [hex(x[0]) for x in table134 if not x[5]]==['0x5c0','0xdc0'],'r134 core-only words differ')
    windowed134=[x for x in table134 if x[5]]
    need([[b for b,s in bank] for bank in banks134]==[[0xf5400000+x[0] for x in windowed134[sum(counts134[:i]):sum(counts134[:i])+counts134[i]]] for i in range(7)],
         'r134 bank bases differ from the table')
    start=logfile.stat().st_size
    expected134=[]
    for r0,dispatch,key,values,selectors,windowed in table134:
        addr=0xf5400000+r0
        need(cp.read(addr)==0,'r134 reset differs at '+hex(addr))
        expected134.append('op=read offset=%#x value=0x0 result=0'%key)
        for v in values:
            cp.write(addr,v);need(cp.read(addr)==v,'r134 sequence differs at '+hex(addr))
            expected134.extend('op=%s offset=%#x value=%#x result=0'%(op,key,v) for op in ('write','read'))
    replay134=htp_lines(start)
    need(replay134==expected134,'r134 replay differs: '+repr(replay134[:4])+' ... '+repr(replay134[-4:]))
    need(len(replay134)==1284,'r134 replay line count differs')
    start=logfile.stat().st_size
    a134=[0xf5400000+table134[i][0] for i in (0,94,189)]
    for addr,v in zip(a134,(0x11111111,0x22222222,0x33333333)):
        cp.write(addr,v)
    isolation134=[cp.read(a) for a in a134]
    need(isolation134==[0x11111111,0x22222222,0x33333333],'r134 isolation differs')
    isolation134_lines=htp_lines(start)
    need(len(isolation134_lines)==6,'r134 isolation line count differs')
    start=logfile.stat().st_size
    # Neighbours (+/-4) are probed only for windowed words whose +/-4 neighbour is not another mapped
    # word or inside an existing window: core-only 0xf54005c0 has its +4 neighbour inside the main window,
    # and the r135 word 0xf54005f0 has its -4 neighbour 0xf54005ec inside the main window; both would be
    # logged by the core with result=-1. a134[1] (0xf54007c0) is skipped because its +4 neighbour is the
    # adjacent table word 0xf54007c4. The main window spans 0xf54005c0..0xf54005f0 (0x30 bytes), so
    # 0xf5400594/0xf54007c4-adjacent holes are genuinely unmapped. 0xf54005f4 is probed as the free
    # neighbour of the newly added 0xf54005f0.
    table134_addrs={0xf5400000+x[0] for x in table134}
    for addr in (a134[0],a134[2],0xf5400000+table134[1][0],0xf54005f4):
        for d in (-4,4):
            if addr+d in table134_addrs or 0xf54005c0 <= addr+d < 0xf54005f0:
                continue
            cp.read(addr+d);cp.write(addr+d,0xdeadbeef)
    for addr in (0xf54005f4,):
        cp.read(addr);cp.write(addr,0xdeadbeef)
    for addr in (a134[0],a134[1],a134[2],0xf5400000+table134[1][0]):
        for width,delta in (('b',0),('w',0),('w',3),('l',1),('l',2),('l',3)):
            cp.qtest('read%s %#x'%(width,addr+delta))
            cp.qtest('write%s %#x 0xff'%(width,addr+delta))
    need('CP_HTP' not in logfile.read_bytes()[start:].decode(errors='replace'),'r134 invalid access reached HTP')
    start=logfile.stat().st_size
    final134=[cp.read(a) for a in a134]
    need(final134==[0x11111111,0x22222222,0x33333333],'r134 rejected write changed sentinels')
    final134_lines=htp_lines(start)
    need(len(final134_lines)==3,'r134 final readback differs')
    r134_result=dict(device='a7c2-cp-htp-ext + core',property='r134-bank',banks=len(banks134),bank_slots=stage134['HTP_R134_BANK_SLOTS'],bank_counts=counts134,
                     windowed_words=188,core_only_words=2,core_only_addresses=['0xf54005c0','0xf5400dc0'],words=190,
                     core_offset_words=sum(1 for x in table134 if x[1]=='core_offset'),
                     absolute_words=sum(1 for x in table134 if x[1]=='absolute_address'),
                     bank_bases=[[hex(b) for b,s in bank] for bank in banks134],
                     table_version='v2-tail-jump-corrected',
                     r135_added_words=['0x30 (core, 0xf54005f0)', '0xf5400120 (absolute)', '0xf5400130 (absolute)'],
                     r135_corrected_value_lists=79,
                     replay_lines=len(replay134),isolation_lines=len(isolation134_lines),final_lines=len(final134_lines),
                     selectors_covered=sorted({s for x in table134 for s in x[4]}),
                     fresh_actual=False,functional_reset=0,physical_reset_known=False,
                     ready_or_ack=False,irq=False,clock=False,reset=False,
                     dmmcfg_side_effect=False,side_effects=False,physical_compatible=False)
    # r136: the second TBH table (0x42f8bc, 72 entries) BFI target region 0xf5410aa8..0xf5410bbc.
    # Plain full-width opaque storage on three r136-bank instances; replay every word's write/read
    # values (0x1, 0x4, 0x10, 0x10000) and a BFI-style read-modify-write sequence.
    stage136=runpy.run_path(str(HERE/'stage-peripherals.py'))
    table136=stage136['HTP_R136_TABLE']; banks136=stage136['HTP_EXT_R136_BANKS']; counts136=stage136['HTP_R136_BANK_COUNTS']
    need(len(table136)==stage136['HTP_R136_WORD_COUNT']==70 and len(banks136)==stage136['HTP_R136_BANK_COUNT']==3
         and counts136==[31,31,8] and [len(b) for b in banks136]==counts136
         and sum(counts136)==70,'r136 table shape differs')
    need([x[0] for x in table136]==[0xf5410aa8+4*i for i in range(70)],'r136 addresses differ')
    need(sum(1 for x in table136 if x[1])==65 and sum(1 for x in table136 if not x[1])==5,'r136 referenced count differs')
    start=logfile.stat().st_size
    expected136=[]
    for addr,referenced,index in table136:
        need(cp.read(addr)==0,'r136 reset differs at '+hex(addr))
        expected136.append('op=read offset=%#x value=0x0 result=0'%addr)
        for v in (1,4,0x10,0x10000):
            cp.write(addr,v);need(cp.read(addr)==v,'r136 sequence differs at '+hex(addr))
            expected136.extend('op=%s offset=%#x value=%#x result=0'%(op,addr,v) for op in ('write','read'))
    replay136=htp_lines(start)
    need(replay136==expected136,'r136 replay differs: '+repr(replay136[:4])+' ... '+repr(replay136[-4:]))
    need(len(replay136)==630,'r136 replay line count differs')
    start=logfile.stat().st_size
    a136=[table136[i][0] for i in (0,34,69)]
    for addr,v in zip(a136,(0x11111111,0x22222222,0x33333333)):
        cp.write(addr,v)
    isolation136=[cp.read(a) for a in a136]
    need(isolation136==[0x11111111,0x22222222,0x33333333],'r136 isolation differs')
    isolation136_lines=htp_lines(start)
    need(len(isolation136_lines)==6,'r136 isolation line count differs')
    start=logfile.stat().st_size
    # Neighbours are probed only outside the region and outside the r128 JPEG_IEC window at 0xf5410bc0.
    for addr in (0xf5410aa4,0xf5410bc0+0x14):
        cp.read(addr);cp.write(addr,0xdeadbeef)
    for addr in (a136[0],a136[1],a136[2]):
        for width,delta in (('b',0),('w',0),('w',3),('l',1),('l',2),('l',3)):
            cp.qtest('read%s %#x'%(width,addr+delta))
            cp.qtest('write%s %#x 0xff'%(width,addr+delta))
    need('CP_HTP' not in logfile.read_bytes()[start:].decode(errors='replace'),'r136 invalid access reached HTP')
    start=logfile.stat().st_size
    final136=[cp.read(a) for a in a136]
    need(final136==[0x11111111,0x22222222,0x33333333],'r136 rejected write changed sentinels')
    final136_lines=htp_lines(start)
    need(len(final136_lines)==3,'r136 final readback differs')
    r136_result=dict(device='a7c2-cp-htp-ext + core',property='r136-bank',banks=len(banks136),bank_slots=31,bank_counts=counts136,
                     words=70,referenced_words=65,unreferenced_words=5,
                     region=['0xf5410aa8','0xf5410bbc'],excluded_r128_window=['0xf5410bc0',0x14],
                     bank_bases=[[hex(b) for b,s in bank] for bank in banks136],
                     replay_lines=len(replay136),isolation_lines=len(isolation136_lines),final_lines=len(final136_lines),
                     table_version='tbh2-72case-bfi',
                     fresh_actual=False,functional_reset=0,physical_reset_known=False,
                     ready_or_ack=False,irq=False,clock=False,reset=False,
                     dmmcfg_side_effect=False,side_effects=False,physical_compatible=False)
    # r138: four first-base descriptor helper words. The CP performs nibble RMW itself;
    # the model provides independent full-width storage and leaves every hole/second base unmapped.
    stage138=runpy.run_path(str(HERE/'stage-peripherals.py'))
    table138=stage138['HTP_R138_TABLE']; banks138=stage138['HTP_EXT_R138_BANKS']; counts138=stage138['HTP_R138_BANK_COUNTS']
    need(len(table138)==stage138['HTP_R138_WORD_COUNT']==4 and len(banks138)==stage138['HTP_R138_BANK_COUNT']==1
         and counts138==[4] and [len(b) for b in banks138]==counts138,'r138 table shape differs')
    need([x[0] for x in table138]==[0xf3411000+8*i for i in range(4)],'r138 addresses differ')
    need(banks138==[[[addr,4] for addr,index in table138]],'r138 bank bases differ')
    start=logfile.stat().st_size
    expected138=[]
    for addr,index in table138:
        need(cp.read(addr)==0,'r138 reset differs at '+hex(addr))
        expected138.append('op=read offset=%#x value=0x0 result=0'%addr)
        for v in (1,4,0x10,0x500000):
            cp.write(addr,v);need(cp.read(addr)==v,'r138 sequence differs at '+hex(addr))
            expected138.extend('op=%s offset=%#x value=%#x result=0'%(op,addr,v) for op in ('write','read'))
    replay138=htp_lines(start)
    need(replay138==expected138,'r138 replay differs: '+repr(replay138))
    need(len(replay138)==36,'r138 replay line count differs')
    start=logfile.stat().st_size
    a138=[table138[i][0] for i in (0,2,3)]
    for addr,v in zip(a138,(0x11111111,0x22222222,0x33333333)):
        cp.write(addr,v)
    isolation138=[cp.read(a) for a in a138]
    need(isolation138==[0x11111111,0x22222222,0x33333333],'r138 isolation differs')
    isolation138_lines=htp_lines(start)
    need(len(isolation138_lines)==6,'r138 isolation line count differs')
    start=logfile.stat().st_size
    for addr in (0xf3410ffc,0xf3411004,0xf341100c,0xf3411014,0xf341101c,0xf3411480):
        cp.read(addr);cp.write(addr,0xdeadbeef)
    for addr in a138:
        for width,delta in (('b',0),('w',0),('w',3),('l',1),('l',2),('l',3)):
            cp.qtest('read%s %#x'%(width,addr+delta))
            cp.qtest('write%s %#x 0xff'%(width,addr+delta))
    need('CP_HTP' not in logfile.read_bytes()[start:].decode(errors='replace'),'r138 invalid access reached HTP')
    start=logfile.stat().st_size
    final138=[cp.read(a) for a in a138]
    need(final138==[0x11111111,0x22222222,0x33333333],'r138 rejected write changed sentinels')
    final138_lines=htp_lines(start)
    need(len(final138_lines)==3,'r138 final readback differs')
    r138_result=dict(device='a7c2-cp-htp-ext + core',property='r138-bank',banks=1,bank_slots=4,bank_counts=counts138,
                     words=4,addresses=[hex(x[0]) for x in table138],bank_bases=[[[hex(b),s] for b,s in bank] for bank in banks138],
                     replay_lines=len(replay138),isolation_lines=len(isolation138_lines),final_lines=len(final138_lines),
                     table_version='descriptor-first-base-four-word',second_base_mapped=False,
                     fresh_actual=False,functional_reset=0,physical_reset_known=False,
                     ready_or_ack=False,irq=False,clock=False,reset=False,
                     dmmcfg_side_effect=False,side_effects=False,physical_compatible=False)
    # r142: four first-base descriptor helper words. The CP performs nibble RMW itself;
    # the model provides independent full-width storage and leaves every hole/second base unmapped.
    stage138=runpy.run_path(str(HERE/'stage-peripherals.py'))
    table138=stage138['HTP_R142_TABLE']; banks138=stage138['HTP_EXT_R142_BANKS']; counts138=stage138['HTP_R142_BANK_COUNTS']
    need(len(table138)==stage138['HTP_R142_WORD_COUNT']==4 and len(banks138)==stage138['HTP_R142_BANK_COUNT']==1
         and counts138==[4] and [len(b) for b in banks138]==counts138,'r142 table shape differs')
    need([x[0] for x in table138]==[0xf3511000+8*i for i in range(4)],'r142 addresses differ')
    need(banks138==[[[addr,4] for addr,index in table138]],'r142 bank bases differ')
    start=logfile.stat().st_size
    expected138=[]
    for addr,index in table138:
        need(cp.read(addr)==0,'r142 reset differs at '+hex(addr))
        expected138.append('op=read offset=%#x value=0x0 result=0'%addr)
        for v in (1,4,0x10,0x500000):
            cp.write(addr,v);need(cp.read(addr)==v,'r142 sequence differs at '+hex(addr))
            expected138.extend('op=%s offset=%#x value=%#x result=0'%(op,addr,v) for op in ('write','read'))
    replay138=htp_lines(start)
    need(replay138==expected138,'r142 replay differs: '+repr(replay138))
    need(len(replay138)==36,'r142 replay line count differs')
    start=logfile.stat().st_size
    a138=[table138[i][0] for i in (0,2,3)]
    for addr,v in zip(a138,(0x11111111,0x22222222,0x33333333)):
        cp.write(addr,v)
    isolation138=[cp.read(a) for a in a138]
    need(isolation138==[0x11111111,0x22222222,0x33333333],'r142 isolation differs')
    isolation138_lines=htp_lines(start)
    need(len(isolation138_lines)==6,'r142 isolation line count differs')
    start=logfile.stat().st_size
    for addr in (0xf3510ffc,0xf3511004,0xf351100c,0xf3511014,0xf351101c,0xf3511480):
        cp.read(addr);cp.write(addr,0xdeadbeef)
    for addr in a138:
        for width,delta in (('b',0),('w',0),('w',3),('l',1),('l',2),('l',3)):
            cp.qtest('read%s %#x'%(width,addr+delta))
            cp.qtest('write%s %#x 0xff'%(width,addr+delta))
    need('CP_HTP' not in logfile.read_bytes()[start:].decode(errors='replace'),'r142 invalid access reached HTP')
    start=logfile.stat().st_size
    final138=[cp.read(a) for a in a138]
    need(final138==[0x11111111,0x22222222,0x33333333],'r142 rejected write changed sentinels')
    final138_lines=htp_lines(start)
    need(len(final138_lines)==3,'r142 final readback differs')
    r142_result=dict(device='a7c2-cp-htp-ext + core',property='r142-bank',banks=1,bank_slots=4,bank_counts=counts138,
                     words=4,addresses=[hex(x[0]) for x in table138],bank_bases=[[[hex(b),s] for b,s in bank] for bank in banks138],
                     replay_lines=len(replay138),isolation_lines=len(isolation138_lines),final_lines=len(final138_lines),
                     table_version='descriptor-first-base-four-word',second_base_mapped=False,
                     fresh_actual=False,functional_reset=0,physical_reset_known=False,
                     ready_or_ack=False,irq=False,clock=False,reset=False,
                     dmmcfg_side_effect=False,side_effects=False,physical_compatible=False)
    # r144: four first-base descriptor helper words. The CP performs nibble RMW itself;
    # the model provides independent full-width storage and leaves every hole/second base unmapped.
    stage138=runpy.run_path(str(HERE/'stage-peripherals.py'))
    table138=stage138['HTP_R144_TABLE']; banks138=stage138['HTP_EXT_R144_BANKS']; counts138=stage138['HTP_R144_BANK_COUNTS']
    need(len(table138)==stage138['HTP_R144_WORD_COUNT']==4 and len(banks138)==stage138['HTP_R144_BANK_COUNT']==1
         and counts138==[4] and [len(b) for b in banks138]==counts138,'r144 table shape differs')
    need([x[0] for x in table138]==[0xf3c11000+8*i for i in range(4)],'r144 addresses differ')
    need(banks138==[[[addr,4] for addr,index in table138]],'r144 bank bases differ')
    start=logfile.stat().st_size
    expected138=[]
    for addr,index in table138:
        need(cp.read(addr)==0,'r144 reset differs at '+hex(addr))
        expected138.append('op=read offset=%#x value=0x0 result=0'%addr)
        for v in (1,4,0x10,0x500000):
            cp.write(addr,v);need(cp.read(addr)==v,'r144 sequence differs at '+hex(addr))
            expected138.extend('op=%s offset=%#x value=%#x result=0'%(op,addr,v) for op in ('write','read'))
    replay138=htp_lines(start)
    need(replay138==expected138,'r144 replay differs: '+repr(replay138))
    need(len(replay138)==36,'r144 replay line count differs')
    start=logfile.stat().st_size
    a138=[table138[i][0] for i in (0,2,3)]
    for addr,v in zip(a138,(0x11111111,0x22222222,0x33333333)):
        cp.write(addr,v)
    isolation138=[cp.read(a) for a in a138]
    need(isolation138==[0x11111111,0x22222222,0x33333333],'r144 isolation differs')
    isolation138_lines=htp_lines(start)
    need(len(isolation138_lines)==6,'r144 isolation line count differs')
    start=logfile.stat().st_size
    for addr in (0xf3c10ffc,0xf3c11004,0xf3c1100c,0xf3c11014,0xf3c1101c,0xf3c11480):
        cp.read(addr);cp.write(addr,0xdeadbeef)
    for addr in a138:
        for width,delta in (('b',0),('w',0),('w',3),('l',1),('l',2),('l',3)):
            cp.qtest('read%s %#x'%(width,addr+delta))
            cp.qtest('write%s %#x 0xff'%(width,addr+delta))
    need('CP_HTP' not in logfile.read_bytes()[start:].decode(errors='replace'),'r144 invalid access reached HTP')
    start=logfile.stat().st_size
    final138=[cp.read(a) for a in a138]
    need(final138==[0x11111111,0x22222222,0x33333333],'r144 rejected write changed sentinels')
    final138_lines=htp_lines(start)
    need(len(final138_lines)==3,'r144 final readback differs')
    r144_result=dict(device='a7c2-cp-htp-ext + core',property='r144-bank',banks=1,bank_slots=4,bank_counts=counts138,
                     words=4,addresses=[hex(x[0]) for x in table138],bank_bases=[[[hex(b),s] for b,s in bank] for bank in banks138],
                     replay_lines=len(replay138),isolation_lines=len(isolation138_lines),final_lines=len(final138_lines),
                     table_version='descriptor-first-base-four-word',second_base_mapped=False,
                     fresh_actual=False,functional_reset=0,physical_reset_known=False,
                     ready_or_ack=False,irq=False,clock=False,reset=False,
                     dmmcfg_side_effect=False,side_effects=False,physical_compatible=False)
    # r145: four first-base descriptor helper words. The CP performs nibble RMW itself;
    # the model provides independent full-width storage and leaves every hole/second base unmapped.
    stage138=runpy.run_path(str(HERE/'stage-peripherals.py'))
    table138=stage138['HTP_R145_TABLE']; banks138=stage138['HTP_EXT_R145_BANKS']; counts138=stage138['HTP_R145_BANK_COUNTS']
    need(len(table138)==stage138['HTP_R145_WORD_COUNT']==4 and len(banks138)==stage138['HTP_R145_BANK_COUNT']==1
         and counts138==[4] and [len(b) for b in banks138]==counts138,'r145 table shape differs')
    need([x[0] for x in table138]==[0xf3822000+8*i for i in range(4)],'r145 addresses differ')
    need(banks138==[[[addr,4] for addr,index in table138]],'r145 bank bases differ')
    start=logfile.stat().st_size
    expected138=[]
    for addr,index in table138:
        need(cp.read(addr)==0,'r145 reset differs at '+hex(addr))
        expected138.append('op=read offset=%#x value=0x0 result=0'%addr)
        for v in (1,4,0x10,0x500000):
            cp.write(addr,v);need(cp.read(addr)==v,'r145 sequence differs at '+hex(addr))
            expected138.extend('op=%s offset=%#x value=%#x result=0'%(op,addr,v) for op in ('write','read'))
    replay138=htp_lines(start)
    need(replay138==expected138,'r145 replay differs: '+repr(replay138))
    need(len(replay138)==36,'r145 replay line count differs')
    start=logfile.stat().st_size
    a138=[table138[i][0] for i in (0,2,3)]
    for addr,v in zip(a138,(0x11111111,0x22222222,0x33333333)):
        cp.write(addr,v)
    isolation138=[cp.read(a) for a in a138]
    need(isolation138==[0x11111111,0x22222222,0x33333333],'r145 isolation differs')
    isolation138_lines=htp_lines(start)
    need(len(isolation138_lines)==6,'r145 isolation line count differs')
    start=logfile.stat().st_size
    for addr in (0xf3821ffc,0xf3822004,0xf382200c,0xf3822014,0xf382201c,0xf3822400):
        cp.read(addr);cp.write(addr,0xdeadbeef)
    for addr in a138:
        for width,delta in (('b',0),('w',0),('w',3),('l',1),('l',2),('l',3)):
            cp.qtest('read%s %#x'%(width,addr+delta))
            cp.qtest('write%s %#x 0xff'%(width,addr+delta))
    need('CP_HTP' not in logfile.read_bytes()[start:].decode(errors='replace'),'r145 invalid access reached HTP')
    start=logfile.stat().st_size
    final138=[cp.read(a) for a in a138]
    need(final138==[0x11111111,0x22222222,0x33333333],'r145 rejected write changed sentinels')
    final138_lines=htp_lines(start)
    need(len(final138_lines)==3,'r145 final readback differs')
    r145_result=dict(device='a7c2-cp-htp-ext + core',property='r145-bank',banks=1,bank_slots=4,bank_counts=counts138,
                     words=4,addresses=[hex(x[0]) for x in table138],bank_bases=[[[hex(b),s] for b,s in bank] for bank in banks138],
                     replay_lines=len(replay138),isolation_lines=len(isolation138_lines),final_lines=len(final138_lines),
                     table_version='descriptor-first-base-four-word',second_base_mapped=False,
                     fresh_actual=False,functional_reset=0,physical_reset_known=False,
                     ready_or_ack=False,irq=False,clock=False,reset=False,
                     dmmcfg_side_effect=False,side_effects=False,physical_compatible=False)
    # r149: four first-base descriptor helper words. The CP performs nibble RMW itself;
    # the model provides independent full-width storage and leaves every hole/second base unmapped.
    stage138=runpy.run_path(str(HERE/'stage-peripherals.py'))
    table138=stage138['HTP_R149_TABLE']; banks138=stage138['HTP_EXT_R149_BANKS']; counts138=stage138['HTP_R149_BANK_COUNTS']
    need(len(table138)==stage138['HTP_R149_WORD_COUNT']==4 and len(banks138)==stage138['HTP_R149_BANK_COUNT']==1
         and counts138==[4] and [len(b) for b in banks138]==counts138,'r149 table shape differs')
    need([x[0] for x in table138]==[0xf3922000+8*i for i in range(4)],'r149 addresses differ')
    need(banks138==[[[addr,4] for addr,index in table138]],'r149 bank bases differ')
    start=logfile.stat().st_size
    expected138=[]
    for addr,index in table138:
        need(cp.read(addr)==0,'r149 reset differs at '+hex(addr))
        expected138.append('op=read offset=%#x value=0x0 result=0'%addr)
        for v in (1,4,0x10,0x500000):
            cp.write(addr,v);need(cp.read(addr)==v,'r149 sequence differs at '+hex(addr))
            expected138.extend('op=%s offset=%#x value=%#x result=0'%(op,addr,v) for op in ('write','read'))
    replay138=htp_lines(start)
    need(replay138==expected138,'r149 replay differs: '+repr(replay138))
    need(len(replay138)==36,'r149 replay line count differs')
    start=logfile.stat().st_size
    a138=[table138[i][0] for i in (0,2,3)]
    for addr,v in zip(a138,(0x11111111,0x22222222,0x33333333)):
        cp.write(addr,v)
    isolation138=[cp.read(a) for a in a138]
    need(isolation138==[0x11111111,0x22222222,0x33333333],'r149 isolation differs')
    isolation138_lines=htp_lines(start)
    need(len(isolation138_lines)==6,'r149 isolation line count differs')
    start=logfile.stat().st_size
    for addr in (0xf3921ffc,0xf3922004,0xf392200c,0xf3922014,0xf392201c,0xf3922200,0xf3922280,0xf3922300,0xf3922380,0xf3922400):
        cp.read(addr);cp.write(addr,0xdeadbeef)
    for addr in a138:
        for width,delta in (('b',0),('w',0),('w',3),('l',1),('l',2),('l',3)):
            cp.qtest('read%s %#x'%(width,addr+delta))
            cp.qtest('write%s %#x 0xff'%(width,addr+delta))
    need('CP_HTP' not in logfile.read_bytes()[start:].decode(errors='replace'),'r149 invalid access reached HTP')
    start=logfile.stat().st_size
    final138=[cp.read(a) for a in a138]
    need(final138==[0x11111111,0x22222222,0x33333333],'r149 rejected write changed sentinels')
    final138_lines=htp_lines(start)
    need(len(final138_lines)==3,'r149 final readback differs')
    r149_result=dict(device='a7c2-cp-htp-ext + core',property='r149-bank',banks=1,bank_slots=4,bank_counts=counts138,
                     words=4,addresses=[hex(x[0]) for x in table138],bank_bases=[[[hex(b),s] for b,s in bank] for bank in banks138],
                     replay_lines=len(replay138),isolation_lines=len(isolation138_lines),final_lines=len(final138_lines),
                     table_version='descriptor-first-base-four-word',second_base_mapped=False,
                     fresh_actual=False,functional_reset=0,physical_reset_known=False,
                     ready_or_ack=False,irq=False,clock=False,reset=False,
                     dmmcfg_side_effect=False,side_effects=False,physical_compatible=False)
    # r151: four first-base descriptor helper words. The CP performs nibble RMW itself;
    # the model provides independent full-width storage and leaves every hole/second base unmapped.
    stage138=runpy.run_path(str(HERE/'stage-peripherals.py'))
    table138=stage138['HTP_R151_TABLE']; banks138=stage138['HTP_EXT_R151_BANKS']; counts138=stage138['HTP_R151_BANK_COUNTS']
    need(len(table138)==stage138['HTP_R151_WORD_COUNT']==4 and len(banks138)==stage138['HTP_R151_BANK_COUNT']==1
         and counts138==[4] and [len(b) for b in banks138]==counts138,'r151 table shape differs')
    need([x[0] for x in table138]==[0xf3c22000+8*i for i in range(4)],'r151 addresses differ')
    need(banks138==[[[addr,4] for addr,index in table138]],'r151 bank bases differ')
    start=logfile.stat().st_size
    expected138=[]
    for addr,index in table138:
        need(cp.read(addr)==0,'r151 reset differs at '+hex(addr))
        expected138.append('op=read offset=%#x value=0x0 result=0'%addr)
        for v in (1,4,0x10,0x500000):
            cp.write(addr,v);need(cp.read(addr)==v,'r151 sequence differs at '+hex(addr))
            expected138.extend('op=%s offset=%#x value=%#x result=0'%(op,addr,v) for op in ('write','read'))
    replay138=htp_lines(start)
    need(replay138==expected138,'r151 replay differs: '+repr(replay138))
    need(len(replay138)==36,'r151 replay line count differs')
    start=logfile.stat().st_size
    a138=[table138[i][0] for i in (0,2,3)]
    for addr,v in zip(a138,(0x11111111,0x22222222,0x33333333)):
        cp.write(addr,v)
    isolation138=[cp.read(a) for a in a138]
    need(isolation138==[0x11111111,0x22222222,0x33333333],'r151 isolation differs')
    isolation138_lines=htp_lines(start)
    need(len(isolation138_lines)==6,'r151 isolation line count differs')
    start=logfile.stat().st_size
    for addr in (0xf3c21ffc,0xf3c22004,0xf3c2200c,0xf3c22014,0xf3c2201c,0xf3c22200,0xf3c22400):
        cp.read(addr);cp.write(addr,0xdeadbeef)
    for addr in a138:
        for width,delta in (('b',0),('w',0),('w',3),('l',1),('l',2),('l',3)):
            cp.qtest('read%s %#x'%(width,addr+delta))
            cp.qtest('write%s %#x 0xff'%(width,addr+delta))
    need('CP_HTP' not in logfile.read_bytes()[start:].decode(errors='replace'),'r151 invalid access reached HTP')
    start=logfile.stat().st_size
    final138=[cp.read(a) for a in a138]
    need(final138==[0x11111111,0x22222222,0x33333333],'r151 rejected write changed sentinels')
    final138_lines=htp_lines(start)
    need(len(final138_lines)==3,'r151 final readback differs')
    r151_result=dict(device='a7c2-cp-htp-ext + core',property='r151-bank',banks=1,bank_slots=4,bank_counts=counts138,
                     words=4,addresses=[hex(x[0]) for x in table138],bank_bases=[[[hex(b),s] for b,s in bank] for bank in banks138],
                     replay_lines=len(replay138),isolation_lines=len(isolation138_lines),final_lines=len(final138_lines),
                     table_version='descriptor-first-base-four-word',second_base_mapped=False,
                     fresh_actual=False,functional_reset=0,physical_reset_known=False,
                     ready_or_ack=False,irq=False,clock=False,reset=False,
                     dmmcfg_side_effect=False,side_effects=False,physical_compatible=False)
    # r152: four first-base descriptor helper words. The CP performs nibble RMW itself;
    # the model provides independent full-width storage and leaves every hole/second base unmapped.
    stage138=runpy.run_path(str(HERE/'stage-peripherals.py'))
    table138=stage138['HTP_R152_TABLE']; banks138=stage138['HTP_EXT_R152_BANKS']; counts138=stage138['HTP_R152_BANK_COUNTS']
    need(len(table138)==stage138['HTP_R152_WORD_COUNT']==4 and len(banks138)==stage138['HTP_R152_BANK_COUNT']==1
         and counts138==[4] and [len(b) for b in banks138]==counts138,'r152 table shape differs')
    need([x[0] for x in table138]==[0xf3832000+8*i for i in range(4)],'r152 addresses differ')
    need(banks138==[[[addr,4] for addr,index in table138]],'r152 bank bases differ')
    start=logfile.stat().st_size
    expected138=[]
    for addr,index in table138:
        need(cp.read(addr)==0,'r152 reset differs at '+hex(addr))
        expected138.append('op=read offset=%#x value=0x0 result=0'%addr)
        for v in (1,4,0x10,0x500000):
            cp.write(addr,v);need(cp.read(addr)==v,'r152 sequence differs at '+hex(addr))
            expected138.extend('op=%s offset=%#x value=%#x result=0'%(op,addr,v) for op in ('write','read'))
    replay138=htp_lines(start)
    need(replay138==expected138,'r152 replay differs: '+repr(replay138))
    need(len(replay138)==36,'r152 replay line count differs')
    start=logfile.stat().st_size
    a138=[table138[i][0] for i in (0,2,3)]
    for addr,v in zip(a138,(0x11111111,0x22222222,0x33333333)):
        cp.write(addr,v)
    isolation138=[cp.read(a) for a in a138]
    need(isolation138==[0x11111111,0x22222222,0x33333333],'r152 isolation differs')
    isolation138_lines=htp_lines(start)
    need(len(isolation138_lines)==6,'r152 isolation line count differs')
    start=logfile.stat().st_size
    for addr in (0xf3831ffc,0xf3832004,0xf383200c,0xf3832014,0xf383201c,0xf3832200,0xf3832280,0xf3832300,0xf3832380,0xf3832480):
        cp.read(addr);cp.write(addr,0xdeadbeef)
    for addr in a138:
        for width,delta in (('b',0),('w',0),('w',3),('l',1),('l',2),('l',3)):
            cp.qtest('read%s %#x'%(width,addr+delta))
            cp.qtest('write%s %#x 0xff'%(width,addr+delta))
    need('CP_HTP' not in logfile.read_bytes()[start:].decode(errors='replace'),'r152 invalid access reached HTP')
    start=logfile.stat().st_size
    final138=[cp.read(a) for a in a138]
    need(final138==[0x11111111,0x22222222,0x33333333],'r152 rejected write changed sentinels')
    final138_lines=htp_lines(start)
    need(len(final138_lines)==3,'r152 final readback differs')
    r152_result=dict(device='a7c2-cp-htp-ext + core',property='r152-bank',banks=1,bank_slots=4,bank_counts=counts138,
                     words=4,addresses=[hex(x[0]) for x in table138],bank_bases=[[[hex(b),s] for b,s in bank] for bank in banks138],
                     replay_lines=len(replay138),isolation_lines=len(isolation138_lines),final_lines=len(final138_lines),
                     table_version='descriptor-first-base-four-word',second_base_mapped=False,
                     fresh_actual=False,functional_reset=0,physical_reset_known=False,
                     ready_or_ack=False,irq=False,clock=False,reset=False,
                     dmmcfg_side_effect=False,side_effects=False,physical_compatible=False)
    # r154: four first-base descriptor helper words. The CP performs nibble RMW itself;
    # the model provides independent full-width storage and leaves every hole/second base unmapped.
    stage138=runpy.run_path(str(HERE/'stage-peripherals.py'))
    table138=stage138['HTP_R154_TABLE']; banks138=stage138['HTP_EXT_R154_BANKS']; counts138=stage138['HTP_R154_BANK_COUNTS']
    need(len(table138)==stage138['HTP_R154_WORD_COUNT']==4 and len(banks138)==stage138['HTP_R154_BANK_COUNT']==1
         and counts138==[4] and [len(b) for b in banks138]==counts138,'r154 table shape differs')
    need([x[0] for x in table138]==[0xf3932000+8*i for i in range(4)],'r154 addresses differ')
    need(banks138==[[[addr,4] for addr,index in table138]],'r154 bank bases differ')
    start=logfile.stat().st_size
    expected138=[]
    for addr,index in table138:
        need(cp.read(addr)==0,'r154 reset differs at '+hex(addr))
        expected138.append('op=read offset=%#x value=0x0 result=0'%addr)
        for v in (1,4,0x10,0x500000):
            cp.write(addr,v);need(cp.read(addr)==v,'r154 sequence differs at '+hex(addr))
            expected138.extend('op=%s offset=%#x value=%#x result=0'%(op,addr,v) for op in ('write','read'))
    replay138=htp_lines(start)
    need(replay138==expected138,'r154 replay differs: '+repr(replay138))
    need(len(replay138)==36,'r154 replay line count differs')
    start=logfile.stat().st_size
    a138=[table138[i][0] for i in (0,2,3)]
    for addr,v in zip(a138,(0x11111111,0x22222222,0x33333333)):
        cp.write(addr,v)
    isolation138=[cp.read(a) for a in a138]
    need(isolation138==[0x11111111,0x22222222,0x33333333],'r154 isolation differs')
    isolation138_lines=htp_lines(start)
    need(len(isolation138_lines)==6,'r154 isolation line count differs')
    start=logfile.stat().st_size
    for addr in (0xf3931ffc,0xf3932004,0xf393200c,0xf3932014,0xf393201c,0xf3932200,0xf3932280,0xf3932300,0xf3932380,0xf3932480):
        cp.read(addr);cp.write(addr,0xdeadbeef)
    for addr in a138:
        for width,delta in (('b',0),('w',0),('w',3),('l',1),('l',2),('l',3)):
            cp.qtest('read%s %#x'%(width,addr+delta))
            cp.qtest('write%s %#x 0xff'%(width,addr+delta))
    need('CP_HTP' not in logfile.read_bytes()[start:].decode(errors='replace'),'r154 invalid access reached HTP')
    start=logfile.stat().st_size
    final138=[cp.read(a) for a in a138]
    need(final138==[0x11111111,0x22222222,0x33333333],'r154 rejected write changed sentinels')
    final138_lines=htp_lines(start)
    need(len(final138_lines)==3,'r154 final readback differs')
    r154_result=dict(device='a7c2-cp-htp-ext + core',property='r154-bank',banks=1,bank_slots=4,bank_counts=counts138,
                     words=4,addresses=[hex(x[0]) for x in table138],bank_bases=[[[hex(b),s] for b,s in bank] for bank in banks138],
                     replay_lines=len(replay138),isolation_lines=len(isolation138_lines),final_lines=len(final138_lines),
                     table_version='descriptor-first-base-four-word',second_base_mapped=False,
                     fresh_actual=False,functional_reset=0,physical_reset_known=False,
                     ready_or_ack=False,irq=False,clock=False,reset=False,
                     dmmcfg_side_effect=False,side_effects=False,physical_compatible=False)
    # r156: four first-base descriptor helper words. The CP performs nibble RMW itself;
    # the model provides independent full-width storage and leaves every hole/second base unmapped.
    stage138=runpy.run_path(str(HERE/'stage-peripherals.py'))
    table138=stage138['HTP_R156_TABLE']; banks138=stage138['HTP_EXT_R156_BANKS']; counts138=stage138['HTP_R156_BANK_COUNTS']
    need(len(table138)==stage138['HTP_R156_WORD_COUNT']==4 and len(banks138)==stage138['HTP_R156_BANK_COUNT']==1
         and counts138==[4] and [len(b) for b in banks138]==counts138,'r156 table shape differs')
    need([x[0] for x in table138]==[0xf3c32000+8*i for i in range(4)],'r156 addresses differ')
    need(banks138==[[[addr,4] for addr,index in table138]],'r156 bank bases differ')
    start=logfile.stat().st_size
    expected138=[]
    for addr,index in table138:
        need(cp.read(addr)==0,'r156 reset differs at '+hex(addr))
        expected138.append('op=read offset=%#x value=0x0 result=0'%addr)
        for v in (1,4,0x10,0x500000):
            cp.write(addr,v);need(cp.read(addr)==v,'r156 sequence differs at '+hex(addr))
            expected138.extend('op=%s offset=%#x value=%#x result=0'%(op,addr,v) for op in ('write','read'))
    replay138=htp_lines(start)
    need(replay138==expected138,'r156 replay differs: '+repr(replay138))
    need(len(replay138)==36,'r156 replay line count differs')
    start=logfile.stat().st_size
    a138=[table138[i][0] for i in (0,2,3)]
    for addr,v in zip(a138,(0x11111111,0x22222222,0x33333333)):
        cp.write(addr,v)
    isolation138=[cp.read(a) for a in a138]
    need(isolation138==[0x11111111,0x22222222,0x33333333],'r156 isolation differs')
    isolation138_lines=htp_lines(start)
    need(len(isolation138_lines)==6,'r156 isolation line count differs')
    start=logfile.stat().st_size
    for addr in (0xf3c31ffc,0xf3c32004,0xf3c3200c,0xf3c32014,0xf3c3201c,0xf3c32200,0xf3c32280,0xf3c32300,0xf3c32380,0xf3c32480):
        cp.read(addr);cp.write(addr,0xdeadbeef)
    for addr in a138:
        for width,delta in (('b',0),('w',0),('w',3),('l',1),('l',2),('l',3)):
            cp.qtest('read%s %#x'%(width,addr+delta))
            cp.qtest('write%s %#x 0xff'%(width,addr+delta))
    need('CP_HTP' not in logfile.read_bytes()[start:].decode(errors='replace'),'r156 invalid access reached HTP')
    start=logfile.stat().st_size
    final138=[cp.read(a) for a in a138]
    need(final138==[0x11111111,0x22222222,0x33333333],'r156 rejected write changed sentinels')
    final138_lines=htp_lines(start)
    need(len(final138_lines)==3,'r156 final readback differs')
    r156_result=dict(device='a7c2-cp-htp-ext + core',property='r156-bank',banks=1,bank_slots=4,bank_counts=counts138,
                     words=4,addresses=[hex(x[0]) for x in table138],bank_bases=[[[hex(b),s] for b,s in bank] for bank in banks138],
                     replay_lines=len(replay138),isolation_lines=len(isolation138_lines),final_lines=len(final138_lines),
                     table_version='descriptor-first-base-four-word',second_base_mapped=False,
                     fresh_actual=False,functional_reset=0,physical_reset_known=False,
                     ready_or_ack=False,irq=False,clock=False,reset=False,
                     dmmcfg_side_effect=False,side_effects=False,physical_compatible=False)
    # r160: four first-base descriptor helper words. The CP performs nibble RMW itself;
    # the model provides independent full-width storage and leaves every hole/second base unmapped.
    stage138=runpy.run_path(str(HERE/'stage-peripherals.py'))
    table138=stage138['HTP_R160_TABLE']; banks138=stage138['HTP_EXT_R160_BANKS']; counts138=stage138['HTP_R160_BANK_COUNTS']
    need(len(table138)==stage138['HTP_R160_WORD_COUNT']==4 and len(banks138)==stage138['HTP_R160_BANK_COUNT']==1
         and counts138==[4] and [len(b) for b in banks138]==counts138,'r160 table shape differs')
    need([x[0] for x in table138]==[0xf3582000+8*i for i in range(4)],'r160 addresses differ')
    need(banks138==[[[addr,4] for addr,index in table138]],'r160 bank bases differ')
    start=logfile.stat().st_size
    expected138=[]
    for addr,index in table138:
        need(cp.read(addr)==0,'r160 reset differs at '+hex(addr))
        expected138.append('op=read offset=%#x value=0x0 result=0'%addr)
        for v in (1,4,0x10,0x500000):
            cp.write(addr,v);need(cp.read(addr)==v,'r160 sequence differs at '+hex(addr))
            expected138.extend('op=%s offset=%#x value=%#x result=0'%(op,addr,v) for op in ('write','read'))
    replay138=htp_lines(start)
    need(replay138==expected138,'r160 replay differs: '+repr(replay138))
    need(len(replay138)==36,'r160 replay line count differs')
    start=logfile.stat().st_size
    a138=[table138[i][0] for i in (0,2,3)]
    for addr,v in zip(a138,(0x11111111,0x22222222,0x33333333)):
        cp.write(addr,v)
    isolation138=[cp.read(a) for a in a138]
    need(isolation138==[0x11111111,0x22222222,0x33333333],'r160 isolation differs')
    isolation138_lines=htp_lines(start)
    need(len(isolation138_lines)==6,'r160 isolation line count differs')
    start=logfile.stat().st_size
    for addr in (0xf3581ffc,0xf3582004,0xf358200c,0xf3582014,0xf358201c,0xf3582200,0xf3582280,0xf3582300,0xf3582380,0xf3582400,0xf3582480):
        cp.read(addr);cp.write(addr,0xdeadbeef)
    for addr in a138:
        for width,delta in (('b',0),('w',0),('w',3),('l',1),('l',2),('l',3)):
            cp.qtest('read%s %#x'%(width,addr+delta))
            cp.qtest('write%s %#x 0xff'%(width,addr+delta))
    need('CP_HTP' not in logfile.read_bytes()[start:].decode(errors='replace'),'r160 invalid access reached HTP')
    start=logfile.stat().st_size
    final138=[cp.read(a) for a in a138]
    need(final138==[0x11111111,0x22222222,0x33333333],'r160 rejected write changed sentinels')
    final138_lines=htp_lines(start)
    need(len(final138_lines)==3,'r160 final readback differs')
    r160_result=dict(device='a7c2-cp-htp-ext + core',property='r160-bank',banks=1,bank_slots=4,bank_counts=counts138,
                     words=4,addresses=[hex(x[0]) for x in table138],bank_bases=[[[hex(b),s] for b,s in bank] for bank in banks138],
                     replay_lines=len(replay138),isolation_lines=len(isolation138_lines),final_lines=len(final138_lines),
                     table_version='descriptor-first-base-four-word',second_base_mapped=False,
                     fresh_actual=False,functional_reset=0,physical_reset_known=False,
                     ready_or_ack=False,irq=False,clock=False,reset=False,
                     dmmcfg_side_effect=False,side_effects=False,physical_compatible=False)
    # r158: four first-base descriptor helper words. The CP performs nibble RMW itself;
    # the model provides independent full-width storage and leaves every hole/second base unmapped.
    stage138=runpy.run_path(str(HERE/'stage-peripherals.py'))
    table138=stage138['HTP_R158_TABLE']; banks138=stage138['HTP_EXT_R158_BANKS']; counts138=stage138['HTP_R158_BANK_COUNTS']
    need(len(table138)==stage138['HTP_R158_WORD_COUNT']==4 and len(banks138)==stage138['HTP_R158_BANK_COUNT']==1
         and counts138==[4] and [len(b) for b in banks138]==counts138,'r158 table shape differs')
    need([x[0] for x in table138]==[0xf3580000+8*i for i in range(4)],'r158 addresses differ')
    need(banks138==[[[addr,4] for addr,index in table138]],'r158 bank bases differ')
    start=logfile.stat().st_size
    expected138=[]
    for addr,index in table138:
        need(cp.read(addr)==0,'r158 reset differs at '+hex(addr))
        expected138.append('op=read offset=%#x value=0x0 result=0'%addr)
        for v in (1,4,0x10,0x500000):
            cp.write(addr,v);need(cp.read(addr)==v,'r158 sequence differs at '+hex(addr))
            expected138.extend('op=%s offset=%#x value=%#x result=0'%(op,addr,v) for op in ('write','read'))
    replay138=htp_lines(start)
    need(replay138==expected138,'r158 replay differs: '+repr(replay138))
    need(len(replay138)==36,'r158 replay line count differs')
    start=logfile.stat().st_size
    a138=[table138[i][0] for i in (0,2,3)]
    for addr,v in zip(a138,(0x11111111,0x22222222,0x33333333)):
        cp.write(addr,v)
    isolation138=[cp.read(a) for a in a138]
    need(isolation138==[0x11111111,0x22222222,0x33333333],'r158 isolation differs')
    isolation138_lines=htp_lines(start)
    need(len(isolation138_lines)==6,'r158 isolation line count differs')
    start=logfile.stat().st_size
    for addr in (0xf357fffc,0xf3580004,0xf358000c,0xf3580014,0xf358001c,0xf3580200,0xf3580280,0xf3580300,0xf3580380,0xf3580480):
        cp.read(addr);cp.write(addr,0xdeadbeef)
    for addr in a138:
        for width,delta in (('b',0),('w',0),('w',3),('l',1),('l',2),('l',3)):
            cp.qtest('read%s %#x'%(width,addr+delta))
            cp.qtest('write%s %#x 0xff'%(width,addr+delta))
    need('CP_HTP' not in logfile.read_bytes()[start:].decode(errors='replace'),'r158 invalid access reached HTP')
    start=logfile.stat().st_size
    final138=[cp.read(a) for a in a138]
    need(final138==[0x11111111,0x22222222,0x33333333],'r158 rejected write changed sentinels')
    final138_lines=htp_lines(start)
    need(len(final138_lines)==3,'r158 final readback differs')
    r158_result=dict(device='a7c2-cp-htp-ext + core',property='r158-bank',banks=1,bank_slots=4,bank_counts=counts138,
                     words=4,addresses=[hex(x[0]) for x in table138],bank_bases=[[[hex(b),s] for b,s in bank] for bank in banks138],
                     replay_lines=len(replay138),isolation_lines=len(isolation138_lines),final_lines=len(final138_lines),
                     table_version='descriptor-first-base-four-word',second_base_mapped=False,
                     fresh_actual=False,functional_reset=0,physical_reset_known=False,
                     ready_or_ack=False,irq=False,clock=False,reset=False,
                     dmmcfg_side_effect=False,side_effects=False,physical_compatible=False)
    # r157: three direct packed-LSB words. CP packs/unpacks the low four bits itself;
    # independent full-width storage is provided, with holes and other helpers left unmapped.
    stage138=runpy.run_path(str(HERE/'stage-peripherals.py'))
    table138=stage138['HTP_R157_TABLE']; banks138=stage138['HTP_EXT_R157_BANKS']; counts138=stage138['HTP_R157_BANK_COUNTS']
    need(len(table138)==stage138['HTP_R157_WORD_COUNT']==3 and len(banks138)==stage138['HTP_R157_BANK_COUNT']==1
         and counts138==[3] and [len(b) for b in banks138]==counts138,'r157 table shape differs')
    need([x[0] for x in table138]==[0xf5408040+4*i for i in range(3)],'r157 addresses differ')
    need(banks138==[[[addr,4] for addr,index in table138]],'r157 bank bases differ')
    start=logfile.stat().st_size
    expected138=[]
    for addr,index in table138:
        need(cp.read(addr)==0,'r157 reset differs at '+hex(addr))
        expected138.append('op=read offset=%#x value=0x0 result=0'%addr)
        for v in (0x7,0xf,0x500000,0xa5a5a5a5):
            cp.write(addr,v);need(cp.read(addr)==v,'r157 sequence differs at '+hex(addr))
            expected138.extend('op=%s offset=%#x value=%#x result=0'%(op,addr,v) for op in ('write','read'))
    replay138=htp_lines(start)
    need(replay138==expected138,'r157 replay differs: '+repr(replay138))
    need(len(replay138)==27,'r157 replay line count differs')
    start=logfile.stat().st_size
    a138=[table138[i][0] for i in (0,1,2)]
    for addr,v in zip(a138,(0x11111111,0x22222222,0x33333333)):
        cp.write(addr,v)
    isolation138=[cp.read(a) for a in a138]
    need(isolation138==[0x11111111,0x22222222,0x33333333],'r157 isolation differs')
    isolation138_lines=htp_lines(start)
    need(len(isolation138_lines)==6,'r157 isolation line count differs')
    start=logfile.stat().st_size
    for addr in (0xf540803c,0xf540804c,0xf5408050):
        cp.read(addr);cp.write(addr,0xdeadbeef)
    for addr in a138:
        for width,delta in (('b',0),('w',0),('w',3),('l',1),('l',2),('l',3)):
            cp.qtest('read%s %#x'%(width,addr+delta))
            cp.qtest('write%s %#x 0xff'%(width,addr+delta))
    invalid138=htp_lines(start)
    # 0xf540803c is inside the core window and must leave exactly two rejected core records.
    # Other holes and rejected ext subword accesses must not create successful HTP records.
    need(invalid138==['op=read offset=0x7a7c value=0x0 result=-1',
                      'op=write offset=0x7a7c value=0xdeadbeef result=-1'],
         'r157 invalid access was not rejected: '+repr(invalid138))
    start=logfile.stat().st_size
    final138=[cp.read(a) for a in a138]
    need(final138==[0x11111111,0x22222222,0x33333333],'r157 rejected write changed sentinels')
    final138_lines=htp_lines(start)
    need(len(final138_lines)==3,'r157 final readback differs')
    r157_result=dict(device='a7c2-cp-htp-ext + core',property='r157-bank',banks=1,bank_slots=3,bank_counts=counts138,
                     words=3,addresses=[hex(x[0]) for x in table138],bank_bases=[[[hex(b),s] for b,s in bank] for bank in banks138],
                     replay_lines=len(replay138),isolation_lines=len(isolation138_lines),final_lines=len(final138_lines),
                     table_version='packed-three-word',neighbors_unmapped=True,
                     observed_write_value=7,static_values=[7],fresh_actual=False,functional_reset=0,physical_reset_known=False,
                     ready_or_ack=False,irq=False,clock=False,reset=False,
                     dmmcfg_side_effect=False,side_effects=False,physical_compatible=False)
    # r161: two independent Thumb RMW words at 0xf3480000/0xf3480010.
    # The CP performs read/OR 1/write; full-width storage leaves holes and sub-word accesses unmapped.
    stage138=runpy.run_path(str(HERE/'stage-peripherals.py'))
    table138=stage138['HTP_R161_TABLE']; banks138=stage138['HTP_EXT_R161_BANKS']; counts138=stage138['HTP_R161_BANK_COUNTS']
    need(len(table138)==stage138['HTP_R161_WORD_COUNT']==2 and len(banks138)==stage138['HTP_R161_BANK_COUNT']==1
         and counts138==[2] and [len(b) for b in banks138]==counts138,'r161 table shape differs')
    need([x[0] for x in table138]==[0xf3480000+0x10*i for i in range(2)],'r161 addresses differ')
    need(banks138==[[[addr,4] for addr,index in table138]],'r161 bank bases differ')
    start=logfile.stat().st_size
    expected138=[]
    for addr,index in table138:
        need(cp.read(addr)==0,'r161 reset differs at '+hex(addr))
        expected138.append('op=read offset=%#x value=0x0 result=0'%addr)
        for v in (0x1,0xf,0x500000,0xa5a5a5a5):
            cp.write(addr,v);need(cp.read(addr)==v,'r161 sequence differs at '+hex(addr))
            expected138.extend('op=%s offset=%#x value=%#x result=0'%(op,addr,v) for op in ('write','read'))
    replay138=htp_lines(start)
    need(replay138==expected138,'r161 replay differs: '+repr(replay138))
    need(len(replay138)==18,'r161 replay line count differs')
    start=logfile.stat().st_size
    a138=[table138[i][0] for i in (0,1)]
    for addr,v in zip(a138,(0x11111111,0x22222222)):
        cp.write(addr,v)
    isolation138=[cp.read(a) for a in a138]
    need(isolation138==[0x11111111,0x22222222],'r161 isolation differs')
    isolation138_lines=htp_lines(start)
    need(len(isolation138_lines)==4,'r161 isolation line count differs')
    start=logfile.stat().st_size
    for addr in (0xf347fffc,0xf3480004,0xf3480008,0xf348000c,0xf3480014,0xf3480018):
        cp.read(addr);cp.write(addr,0xdeadbeef)
    for addr in a138:
        for width,delta in (('b',0),('w',0),('w',3),('l',1),('l',2),('l',3)):
            cp.qtest('read%s %#x'%(width,addr+delta))
            cp.qtest('write%s %#x 0xff'%(width,addr+delta))
    need('CP_HTP' not in logfile.read_bytes()[start:].decode(errors='replace'),'r161 invalid access reached HTP')
    start=logfile.stat().st_size
    final138=[cp.read(a) for a in a138]
    need(final138==[0x11111111,0x22222222],'r161 rejected write changed sentinels')
    final138_lines=htp_lines(start)
    need(len(final138_lines)==2,'r161 final readback differs')
    r161_result=dict(device='a7c2-cp-htp-ext + core',property='r161-bank',banks=1,bank_slots=2,bank_counts=counts138,
                     words=2,addresses=[hex(x[0]) for x in table138],bank_bases=[[[hex(b),s] for b,s in bank] for bank in banks138],
                     replay_lines=len(replay138),isolation_lines=len(isolation138_lines),final_lines=len(final138_lines),
                     table_version='thumb-two-word-rmw',neighbors_unmapped=True,
                     rmw_or_immediate=1,static_values=[1],fresh_actual=False,functional_reset=0,physical_reset_known=False,
                     ready_or_ack=False,irq=False,clock=False,reset=False,
                     dmmcfg_side_effect=False,side_effects=False,physical_compatible=False)
    # r163: independent Thumb configuration words at 0xf3480038/0xf3480070.
    # Direct store +0x70 writes 0; static successor +0x38 writes 0x10. r163-local holes stay unmapped.
    stage138=runpy.run_path(str(HERE/'stage-peripherals.py'))
    table138=stage138['HTP_R163_TABLE']; banks138=stage138['HTP_EXT_R163_BANKS']; counts138=stage138['HTP_R163_BANK_COUNTS']
    need(len(table138)==stage138['HTP_R163_WORD_COUNT']==2 and len(banks138)==stage138['HTP_R163_BANK_COUNT']==1
         and counts138==[2] and [len(b) for b in banks138]==counts138,'r163 table shape differs')
    need([x[0] for x in table138]==[0xf3480038,0xf3480070],'r163 addresses differ')
    need(banks138==[[[addr,4] for addr,index in table138]],'r163 bank bases differ')
    start=logfile.stat().st_size
    expected138=[]
    for addr,index in table138:
        need(cp.read(addr)==0,'r163 reset differs at '+hex(addr))
        expected138.append('op=read offset=%#x value=0x0 result=0'%addr)
        for v in (0x0,0x10,0x500000,0xa5a5a5a5):
            cp.write(addr,v);need(cp.read(addr)==v,'r163 sequence differs at '+hex(addr))
            expected138.extend('op=%s offset=%#x value=%#x result=0'%(op,addr,v) for op in ('write','read'))
    replay138=htp_lines(start)
    need(replay138==expected138,'r163 replay differs: '+repr(replay138))
    need(len(replay138)==18,'r163 replay line count differs')
    start=logfile.stat().st_size
    a138=[table138[i][0] for i in (0,1)]
    for addr,v in zip(a138,(0x11111111,0x22222222)):
        cp.write(addr,v)
    isolation138=[cp.read(a) for a in a138]
    need(isolation138==[0x11111111,0x22222222],'r163 isolation differs')
    isolation138_lines=htp_lines(start)
    need(len(isolation138_lines)==4,'r163 isolation line count differs')
    start=logfile.stat().st_size
    for addr in (0xf3480034,0xf348003c,0xf3480040,0xf348006c,0xf3480074,0xf3480078):
        cp.read(addr);cp.write(addr,0xdeadbeef)
    for addr in a138:
        for width,delta in (('b',0),('w',0),('w',3),('l',1),('l',2),('l',3)):
            cp.qtest('read%s %#x'%(width,addr+delta))
            cp.qtest('write%s %#x 0xff'%(width,addr+delta))
    need('CP_HTP' not in logfile.read_bytes()[start:].decode(errors='replace'),'r163 invalid access reached HTP')
    start=logfile.stat().st_size
    final138=[cp.read(a) for a in a138]
    need(final138==[0x11111111,0x22222222],'r163 rejected write changed sentinels')
    final138_lines=htp_lines(start)
    need(len(final138_lines)==2,'r163 final readback differs')
    r163_result=dict(device='a7c2-cp-htp-ext + core',property='r163-bank',banks=1,bank_slots=2,bank_counts=counts138,
                     words=2,addresses=[hex(x[0]) for x in table138],bank_bases=[[[hex(b),s] for b,s in bank] for bank in banks138],
                     replay_lines=len(replay138),isolation_lines=len(isolation138_lines),final_lines=len(final138_lines),
                     table_version='thumb-two-word-config',neighbors_unmapped=True,
                     direct_write_value=0,static_write_value=0x10,execution_addresses=['0xf3480070','0xf3480038'],static_values=[0,0x10],fresh_actual=False,functional_reset=0,physical_reset_known=False,
                     ready_or_ack=False,irq=False,clock=False,reset=False,
                     dmmcfg_side_effect=False,side_effects=False,physical_compatible=False)
    # r164: independent Thumb configuration words at 0xf3481004/0xf3481060.
    # Direct store +0x1004 writes 1; static successor +0x1060 writes 0x80000.
    stage138=runpy.run_path(str(HERE/'stage-peripherals.py'))
    table138=stage138['HTP_R164_TABLE']; banks138=stage138['HTP_EXT_R164_BANKS']; counts138=stage138['HTP_R164_BANK_COUNTS']
    need(len(table138)==stage138['HTP_R164_WORD_COUNT']==2 and len(banks138)==stage138['HTP_R164_BANK_COUNT']==1
         and counts138==[2] and [len(b) for b in banks138]==counts138,'r164 table shape differs')
    need([x[0] for x in table138]==[0xf3481004,0xf3481060],'r164 addresses differ')
    need(banks138==[[[addr,4] for addr,index in table138]],'r164 bank bases differ')
    start=logfile.stat().st_size
    expected138=[]
    for addr,index in table138:
        need(cp.read(addr)==0,'r164 reset differs at '+hex(addr))
        expected138.append('op=read offset=%#x value=0x0 result=0'%addr)
        for v in (0x1,0x80000,0x500000,0xa5a5a5a5):
            cp.write(addr,v);need(cp.read(addr)==v,'r164 sequence differs at '+hex(addr))
            expected138.extend('op=%s offset=%#x value=%#x result=0'%(op,addr,v) for op in ('write','read'))
    replay138=htp_lines(start)
    need(replay138==expected138,'r164 replay differs: '+repr(replay138))
    need(len(replay138)==18,'r164 replay line count differs')
    start=logfile.stat().st_size
    a138=[table138[i][0] for i in (0,1)]
    for addr,v in zip(a138,(0x11111111,0x22222222)):
        cp.write(addr,v)
    isolation138=[cp.read(a) for a in a138]
    need(isolation138==[0x11111111,0x22222222],'r164 isolation differs')
    isolation138_lines=htp_lines(start)
    need(len(isolation138_lines)==4,'r164 isolation line count differs')
    start=logfile.stat().st_size
    for addr in (0xf3481000,0xf3481008,0xf3481010,0xf348105c,0xf3481064,0xf3481068):
        cp.read(addr);cp.write(addr,0xdeadbeef)
    for addr in a138:
        for width,delta in (('b',0),('w',0),('w',3),('l',1),('l',2),('l',3)):
            cp.qtest('read%s %#x'%(width,addr+delta))
            cp.qtest('write%s %#x 0xff'%(width,addr+delta))
    need('CP_HTP' not in logfile.read_bytes()[start:].decode(errors='replace'),'r164 invalid access reached HTP')
    start=logfile.stat().st_size
    final138=[cp.read(a) for a in a138]
    need(final138==[0x11111111,0x22222222],'r164 rejected write changed sentinels')
    final138_lines=htp_lines(start)
    need(len(final138_lines)==2,'r164 final readback differs')
    r164_result=dict(device='a7c2-cp-htp-ext + core',property='r164-bank',banks=1,bank_slots=2,bank_counts=counts138,
                     words=2,addresses=[hex(x[0]) for x in table138],bank_bases=[[[hex(b),s] for b,s in bank] for bank in banks138],
                     replay_lines=len(replay138),isolation_lines=len(isolation138_lines),final_lines=len(final138_lines),
                     table_version='thumb-two-word-config-far',neighbors_unmapped=True,
                     direct_write_value=1,static_write_value=0x80000,execution_addresses=['0xf3481004','0xf3481060'],static_values=[1,0x80000],fresh_actual=False,functional_reset=0,physical_reset_known=False,
                     ready_or_ack=False,irq=False,clock=False,reset=False,
                     dmmcfg_side_effect=False,side_effects=False,physical_compatible=False)
    # r165: independent Thumb RMW/read words at 0xf3481040/0xf3481044.
    # Direct +0x1040 ORs 7; +0x1044 is a static read with branch-dependent later write.
    stage138=runpy.run_path(str(HERE/'stage-peripherals.py'))
    table138=stage138['HTP_R165_TABLE']; banks138=stage138['HTP_EXT_R165_BANKS']; counts138=stage138['HTP_R165_BANK_COUNTS']
    need(len(table138)==stage138['HTP_R165_WORD_COUNT']==2 and len(banks138)==stage138['HTP_R165_BANK_COUNT']==1
         and counts138==[2] and [len(b) for b in banks138]==counts138,'r165 table shape differs')
    need([x[0] for x in table138]==[0xf3481040,0xf3481044],'r165 addresses differ')
    need(banks138==[[[addr,4] for addr,index in table138]],'r165 bank bases differ')
    start=logfile.stat().st_size
    expected138=[]
    for addr,index in table138:
        need(cp.read(addr)==0,'r165 reset differs at '+hex(addr))
        expected138.append('op=read offset=%#x value=0x0 result=0'%addr)
        for v in (0x7,0xa5a5a5a5,0x500000,0x5a5a5a5a):
            cp.write(addr,v);need(cp.read(addr)==v,'r165 sequence differs at '+hex(addr))
            expected138.extend('op=%s offset=%#x value=%#x result=0'%(op,addr,v) for op in ('write','read'))
    replay138=htp_lines(start)
    need(replay138==expected138,'r165 replay differs: '+repr(replay138))
    need(len(replay138)==18,'r165 replay line count differs')
    start=logfile.stat().st_size
    a138=[table138[i][0] for i in (0,1)]
    for addr,v in zip(a138,(0x11111111,0x22222222)):
        cp.write(addr,v)
    isolation138=[cp.read(a) for a in a138]
    need(isolation138==[0x11111111,0x22222222],'r165 isolation differs')
    isolation138_lines=htp_lines(start)
    need(len(isolation138_lines)==4,'r165 isolation line count differs')
    start=logfile.stat().st_size
    for addr in (0xf3481034,0xf348104c,0xf3481090):
        cp.read(addr);cp.write(addr,0xdeadbeef)
    for addr in a138:
        for width,delta in (('b',0),('w',0),('w',3),('l',1),('l',2),('l',3)):
            cp.qtest('read%s %#x'%(width,addr+delta))
            cp.qtest('write%s %#x 0xff'%(width,addr+delta))
    need('CP_HTP' not in logfile.read_bytes()[start:].decode(errors='replace'),'r165 invalid access reached HTP')
    start=logfile.stat().st_size
    final138=[cp.read(a) for a in a138]
    need(final138==[0x11111111,0x22222222],'r165 rejected write changed sentinels')
    final138_lines=htp_lines(start)
    need(len(final138_lines)==2,'r165 final readback differs')
    r165_result=dict(device='a7c2-cp-htp-ext + core',property='r165-bank',banks=1,bank_slots=2,bank_counts=counts138,
                     words=2,addresses=[hex(x[0]) for x in table138],bank_bases=[[[hex(b),s] for b,s in bank] for bank in banks138],
                     replay_lines=len(replay138),isolation_lines=len(isolation138_lines),final_lines=len(final138_lines),
                     table_version='thumb-rmw-read-pair',neighbors_unmapped=True,
                     direct_rmw_or=7,static_read=True,branch_dependent_write=True,execution_addresses=['0xf3481040','0xf3481044'],static_values=[7],fresh_actual=False,functional_reset=0,physical_reset_known=False,
                     ready_or_ack=False,irq=False,clock=False,reset=False,
                     dmmcfg_side_effect=False,side_effects=False,physical_compatible=False)
    # r168: independent Thumb stores at table offsets 0xf3481050/0xf3481054.
    # Execute +0x1054 then +0x1050, both with r0=0x3ffe3ffe.
    stage138=runpy.run_path(str(HERE/'stage-peripherals.py'))
    table138=stage138['HTP_R168_TABLE']; banks138=stage138['HTP_EXT_R168_BANKS']; counts138=stage138['HTP_R168_BANK_COUNTS']
    need(len(table138)==stage138['HTP_R168_WORD_COUNT']==2 and len(banks138)==stage138['HTP_R168_BANK_COUNT']==1
         and counts138==[2] and [len(b) for b in banks138]==counts138,'r168 table shape differs')
    need([x[0] for x in table138]==[0xf3481050,0xf3481054],'r168 addresses differ')
    need(banks138==[[[addr,4] for addr,index in table138]],'r168 bank bases differ')
    start=logfile.stat().st_size
    expected138=[]
    for addr,index in table138:
        need(cp.read(addr)==0,'r168 reset differs at '+hex(addr))
        expected138.append('op=read offset=%#x value=0x0 result=0'%addr)
        for v in (0x3ffe3ffe,0xa5a5a5a5,0x500000,0x5a5a5a5a):
            cp.write(addr,v);need(cp.read(addr)==v,'r168 sequence differs at '+hex(addr))
            expected138.extend('op=%s offset=%#x value=%#x result=0'%(op,addr,v) for op in ('write','read'))
    replay138=htp_lines(start)
    need(replay138==expected138,'r168 replay differs: '+repr(replay138))
    need(len(replay138)==18,'r168 replay line count differs')
    start=logfile.stat().st_size
    a138=[table138[i][0] for i in (0,1)]
    for addr,v in zip(a138,(0x11111111,0x22222222)):
        cp.write(addr,v)
    isolation138=[cp.read(a) for a in a138]
    need(isolation138==[0x11111111,0x22222222],'r168 isolation differs')
    isolation138_lines=htp_lines(start)
    need(len(isolation138_lines)==4,'r168 isolation line count differs')
    start=logfile.stat().st_size
    for addr in (0xf3481034,0xf348104c,0xf3481058,0xf348105c,0xf3481090):
        cp.read(addr);cp.write(addr,0xdeadbeef)
    for addr in a138:
        for width,delta in (('b',0),('w',0),('w',3),('l',1),('l',2),('l',3)):
            cp.qtest('read%s %#x'%(width,addr+delta))
            cp.qtest('write%s %#x 0xff'%(width,addr+delta))
    need('CP_HTP' not in logfile.read_bytes()[start:].decode(errors='replace'),'r168 invalid access reached HTP')
    start=logfile.stat().st_size
    final138=[cp.read(a) for a in a138]
    need(final138==[0x11111111,0x22222222],'r168 rejected write changed sentinels')
    final138_lines=htp_lines(start)
    need(len(final138_lines)==2,'r168 final readback differs')
    r168_result=dict(device='a7c2-cp-htp-ext + core',property='r168-bank',banks=1,bank_slots=2,bank_counts=counts138,
                     words=2,addresses=[hex(x[0]) for x in table138],bank_bases=[[[hex(b),s] for b,s in bank] for bank in banks138],
                     replay_lines=len(replay138),isolation_lines=len(isolation138_lines),final_lines=len(final138_lines),
                     table_version='thumb-two-store-reversed',neighbors_unmapped=True,
                     direct_write_value=0x3ffe3ffe,static_write_value=0x3ffe3ffe,execution_addresses=['0xf3481054','0xf3481050'],static_values=[0x3ffe3ffe,0x3ffe3ffe],fresh_actual=False,functional_reset=0,physical_reset_known=False,
                     ready_or_ack=False,irq=False,clock=False,reset=False,
                     dmmcfg_side_effect=False,side_effects=False,physical_compatible=False)
    # r166: one independent Thumb BFI/RMW word at 0xf3481048.
    # Static successor adds 2, shifts right 14 and BFIs bits 14..31; no write-value prediction.
    stage138=runpy.run_path(str(HERE/'stage-peripherals.py'))
    table138=stage138['HTP_R166_TABLE']; banks138=stage138['HTP_EXT_R166_BANKS']; counts138=stage138['HTP_R166_BANK_COUNTS']
    need(len(table138)==stage138['HTP_R166_WORD_COUNT']==1 and len(banks138)==stage138['HTP_R166_BANK_COUNT']==1
         and counts138==[1] and [len(b) for b in banks138]==counts138,'r166 table shape differs')
    need([x[0] for x in table138]==[0xf3481048],'r166 addresses differ')
    need(banks138==[[[addr,4] for addr,index in table138]],'r166 bank bases differ')
    start=logfile.stat().st_size
    expected138=[]
    for addr,index in table138:
        need(cp.read(addr)==0,'r166 reset differs at '+hex(addr))
        expected138.append('op=read offset=%#x value=0x0 result=0'%addr)
        for v in (0x500000,0xa5a5a5a5,0x5a0000,0x5aa5a5a5):
            cp.write(addr,v);need(cp.read(addr)==v,'r166 sequence differs at '+hex(addr))
            expected138.extend('op=%s offset=%#x value=%#x result=0'%(op,addr,v) for op in ('write','read'))
    replay138=htp_lines(start)
    need(replay138==expected138,'r166 replay differs: '+repr(replay138))
    need(len(replay138)==9,'r166 replay line count differs')
    start=logfile.stat().st_size
    a138=[table138[i][0] for i in (0,)]
    for addr,v in zip(a138,(0x11111111,)):
        cp.write(addr,v)
    isolation138=[cp.read(a) for a in a138]
    need(isolation138==[0x11111111],'r166 isolation differs')
    isolation138_lines=htp_lines(start)
    need(len(isolation138_lines)==2,'r166 isolation line count differs')
    start=logfile.stat().st_size
    for addr in (0xf3481034,0xf348104c,0xf3481058,0xf348105c,0xf3481090):
        cp.read(addr);cp.write(addr,0xdeadbeef)
    for addr in a138:
        for width,delta in (('b',0),('w',0),('w',3),('l',1),('l',2),('l',3)):
            cp.qtest('read%s %#x'%(width,addr+delta))
            cp.qtest('write%s %#x 0xff'%(width,addr+delta))
    need('CP_HTP' not in logfile.read_bytes()[start:].decode(errors='replace'),'r166 invalid access reached HTP')
    start=logfile.stat().st_size
    final138=[cp.read(a) for a in a138]
    need(final138==[0x11111111],'r166 rejected write changed sentinels')
    final138_lines=htp_lines(start)
    need(len(final138_lines)==1,'r166 final readback differs')
    r166_result=dict(device='a7c2-cp-htp-ext + core',property='r166-bank',banks=1,bank_slots=1,bank_counts=counts138,
                     words=1,addresses=[hex(x[0]) for x in table138],bank_bases=[[[hex(b),s] for b,s in bank] for bank in banks138],
                     replay_lines=len(replay138),isolation_lines=len(isolation138_lines),final_lines=len(final138_lines),
                     table_version='thumb-bfi-rmw-single',neighbors_unmapped=True,
                     rmw_add=2,rmw_shift_right=14,rmw_bfi_lsb=14,rmw_bfi_width=18,execution_addresses=['0xf3481048'],static_values=[],fresh_actual=False,functional_reset=0,physical_reset_known=False,
                     ready_or_ack=False,irq=False,clock=False,reset=False,
                     dmmcfg_side_effect=False,side_effects=False,physical_compatible=False)
    # r169: one independent Thumb BIC/RMW word at 0xf348103c.
    # Static successor clears bits 0x30000 and stores; no write-value prediction.
    stage138=runpy.run_path(str(HERE/'stage-peripherals.py'))
    table138=stage138['HTP_R169_TABLE']; banks138=stage138['HTP_EXT_R169_BANKS']; counts138=stage138['HTP_R169_BANK_COUNTS']
    need(len(table138)==stage138['HTP_R169_WORD_COUNT']==1 and len(banks138)==stage138['HTP_R169_BANK_COUNT']==1
         and counts138==[1] and [len(b) for b in banks138]==counts138,'r169 table shape differs')
    need([x[0] for x in table138]==[0xf348103c],'r169 addresses differ')
    need(banks138==[[[addr,4] for addr,index in table138]],'r169 bank bases differ')
    start=logfile.stat().st_size
    expected138=[]
    for addr,index in table138:
        need(cp.read(addr)==0,'r169 reset differs at '+hex(addr))
        expected138.append('op=read offset=%#x value=0x0 result=0'%addr)
        for v in (0x500000,0xa5a5a5a5,0x5a0000,0x5aa5a5a5):
            cp.write(addr,v);need(cp.read(addr)==v,'r169 sequence differs at '+hex(addr))
            expected138.extend('op=%s offset=%#x value=%#x result=0'%(op,addr,v) for op in ('write','read'))
    replay138=htp_lines(start)
    need(replay138==expected138,'r169 replay differs: '+repr(replay138))
    need(len(replay138)==9,'r169 replay line count differs')
    start=logfile.stat().st_size
    a138=[table138[i][0] for i in (0,)]
    for addr,v in zip(a138,(0x11111111,)):
        cp.write(addr,v)
    isolation138=[cp.read(a) for a in a138]
    need(isolation138==[0x11111111],'r169 isolation differs')
    isolation138_lines=htp_lines(start)
    need(len(isolation138_lines)==2,'r169 isolation line count differs')
    start=logfile.stat().st_size
    for addr in (0xf3481034,0xf348104c,0xf3481058,0xf348105c,0xf3481090):
        cp.read(addr);cp.write(addr,0xdeadbeef)
    for addr in a138:
        for width,delta in (('b',0),('w',0),('w',3),('l',1),('l',2),('l',3)):
            cp.qtest('read%s %#x'%(width,addr+delta))
            cp.qtest('write%s %#x 0xff'%(width,addr+delta))
    need('CP_HTP' not in logfile.read_bytes()[start:].decode(errors='replace'),'r169 invalid access reached HTP')
    start=logfile.stat().st_size
    final138=[cp.read(a) for a in a138]
    need(final138==[0x11111111],'r169 rejected write changed sentinels')
    final138_lines=htp_lines(start)
    need(len(final138_lines)==1,'r169 final readback differs')
    r169_result=dict(device='a7c2-cp-htp-ext + core',property='r169-bank',banks=1,bank_slots=1,bank_counts=counts138,
                     words=1,addresses=[hex(x[0]) for x in table138],bank_bases=[[[hex(b),s] for b,s in bank] for bank in banks138],
                     replay_lines=len(replay138),isolation_lines=len(isolation138_lines),final_lines=len(final138_lines),
                     table_version='thumb-bic-rmw-single',neighbors_unmapped=True,
                     rmw_clear_bits=0x30000,execution_addresses=['0xf348103c'],static_values=[],fresh_actual=False,functional_reset=0,physical_reset_known=False,
                     ready_or_ack=False,irq=False,clock=False,reset=False,
                     dmmcfg_side_effect=False,side_effects=False,physical_compatible=False)
    # r170: one independent Thumb BIC/RMW word at 0xf3481038.
    # Static successor clears bits 0x10000 and stores; no write-value prediction.
    stage138=runpy.run_path(str(HERE/'stage-peripherals.py'))
    table138=stage138['HTP_R170_TABLE']; banks138=stage138['HTP_EXT_R170_BANKS']; counts138=stage138['HTP_R170_BANK_COUNTS']
    need(len(table138)==stage138['HTP_R170_WORD_COUNT']==1 and len(banks138)==stage138['HTP_R170_BANK_COUNT']==1
         and counts138==[1] and [len(b) for b in banks138]==counts138,'r170 table shape differs')
    need([x[0] for x in table138]==[0xf3481038],'r170 addresses differ')
    need(banks138==[[[addr,4] for addr,index in table138]],'r170 bank bases differ')
    start=logfile.stat().st_size
    expected138=[]
    for addr,index in table138:
        need(cp.read(addr)==0,'r170 reset differs at '+hex(addr))
        expected138.append('op=read offset=%#x value=0x0 result=0'%addr)
        for v in (0x500000,0xa5a5a5a5,0x5a0000,0x5aa5a5a5):
            cp.write(addr,v);need(cp.read(addr)==v,'r170 sequence differs at '+hex(addr))
            expected138.extend('op=%s offset=%#x value=%#x result=0'%(op,addr,v) for op in ('write','read'))
    replay138=htp_lines(start)
    need(replay138==expected138,'r170 replay differs: '+repr(replay138))
    need(len(replay138)==9,'r170 replay line count differs')
    start=logfile.stat().st_size
    a138=[table138[i][0] for i in (0,)]
    for addr,v in zip(a138,(0x11111111,)):
        cp.write(addr,v)
    isolation138=[cp.read(a) for a in a138]
    need(isolation138==[0x11111111],'r170 isolation differs')
    isolation138_lines=htp_lines(start)
    need(len(isolation138_lines)==2,'r170 isolation line count differs')
    start=logfile.stat().st_size
    for addr in (0xf3481034,0xf348104c,0xf3481058,0xf348105c,0xf3481090):
        cp.read(addr);cp.write(addr,0xdeadbeef)
    for addr in a138:
        for width,delta in (('b',0),('w',0),('w',3),('l',1),('l',2),('l',3)):
            cp.qtest('read%s %#x'%(width,addr+delta))
            cp.qtest('write%s %#x 0xff'%(width,addr+delta))
    need('CP_HTP' not in logfile.read_bytes()[start:].decode(errors='replace'),'r170 invalid access reached HTP')
    start=logfile.stat().st_size
    final138=[cp.read(a) for a in a138]
    need(final138==[0x11111111],'r170 rejected write changed sentinels')
    final138_lines=htp_lines(start)
    need(len(final138_lines)==1,'r170 final readback differs')
    r170_result=dict(device='a7c2-cp-htp-ext + core',property='r170-bank',banks=1,bank_slots=1,bank_counts=counts138,
                     words=1,addresses=[hex(x[0]) for x in table138],bank_bases=[[[hex(b),s] for b,s in bank] for bank in banks138],
                     replay_lines=len(replay138),isolation_lines=len(isolation138_lines),final_lines=len(final138_lines),
                     table_version='thumb-bic-rmw-single',neighbors_unmapped=True,
                     rmw_clear_bits=0x10000,execution_addresses=['0xf3481038'],static_values=[],fresh_actual=False,functional_reset=0,physical_reset_known=False,
                     ready_or_ack=False,irq=False,clock=False,reset=False,
                     dmmcfg_side_effect=False,side_effects=False,physical_compatible=False)
    # r171: one independent Thumb ORR/RMW word at 0xf348108c.
    # Static successor sets bits 0x1000000 and stores; no write-value prediction.
    stage138=runpy.run_path(str(HERE/'stage-peripherals.py'))
    table138=stage138['HTP_R171_TABLE']; banks138=stage138['HTP_EXT_R171_BANKS']; counts138=stage138['HTP_R171_BANK_COUNTS']
    need(len(table138)==stage138['HTP_R171_WORD_COUNT']==1 and len(banks138)==stage138['HTP_R171_BANK_COUNT']==1
         and counts138==[1] and [len(b) for b in banks138]==counts138,'r171 table shape differs')
    need([x[0] for x in table138]==[0xf348108c],'r171 addresses differ')
    need(banks138==[[[addr,4] for addr,index in table138]],'r171 bank bases differ')
    start=logfile.stat().st_size
    expected138=[]
    for addr,index in table138:
        need(cp.read(addr)==0,'r171 reset differs at '+hex(addr))
        expected138.append('op=read offset=%#x value=0x0 result=0'%addr)
        for v in (0x500000,0xa5a5a5a5,0x5a0000,0x5aa5a5a5):
            cp.write(addr,v);need(cp.read(addr)==v,'r171 sequence differs at '+hex(addr))
            expected138.extend('op=%s offset=%#x value=%#x result=0'%(op,addr,v) for op in ('write','read'))
    replay138=htp_lines(start)
    need(replay138==expected138,'r171 replay differs: '+repr(replay138))
    need(len(replay138)==9,'r171 replay line count differs')
    start=logfile.stat().st_size
    a138=[table138[i][0] for i in (0,)]
    for addr,v in zip(a138,(0x11111111,)):
        cp.write(addr,v)
    isolation138=[cp.read(a) for a in a138]
    need(isolation138==[0x11111111],'r171 isolation differs')
    isolation138_lines=htp_lines(start)
    need(len(isolation138_lines)==2,'r171 isolation line count differs')
    start=logfile.stat().st_size
    for addr in (0xf3481034,0xf348104c,0xf3481058,0xf348105c,0xf3481090):
        cp.read(addr);cp.write(addr,0xdeadbeef)
    for addr in a138:
        for width,delta in (('b',0),('w',0),('w',3),('l',1),('l',2),('l',3)):
            cp.qtest('read%s %#x'%(width,addr+delta))
            cp.qtest('write%s %#x 0xff'%(width,addr+delta))
    need('CP_HTP' not in logfile.read_bytes()[start:].decode(errors='replace'),'r171 invalid access reached HTP')
    start=logfile.stat().st_size
    final138=[cp.read(a) for a in a138]
    need(final138==[0x11111111],'r171 rejected write changed sentinels')
    final138_lines=htp_lines(start)
    need(len(final138_lines)==1,'r171 final readback differs')
    r171_result=dict(device='a7c2-cp-htp-ext + core',property='r171-bank',banks=1,bank_slots=1,bank_counts=counts138,
                     words=1,addresses=[hex(x[0]) for x in table138],bank_bases=[[[hex(b),s] for b,s in bank] for bank in banks138],
                     replay_lines=len(replay138),isolation_lines=len(isolation138_lines),final_lines=len(final138_lines),
                     table_version='thumb-orr-rmw-single',neighbors_unmapped=True,
                     rmw_set_bits=0x1000000,execution_addresses=['0xf348108c'],static_values=[],fresh_actual=False,functional_reset=0,physical_reset_known=False,
                     ready_or_ack=False,irq=False,clock=False,reset=False,
                     dmmcfg_side_effect=False,side_effects=False,physical_compatible=False)
    words=[];invalid=[];prefixes=[]
    for i in range(1,6):
        lo=0xf54004f0+16*i;hi=lo+0x800
        row=(lo+4,hi+4,lo+8,hi,lo)
        if i not in indices:
            # r134 maps 0xf5400540 and 0xf5400d40 (TBH selector 142); the other row-5 words stay rejected.
            invalid.extend(('l',a) for a in row if a not in (0xf5400540, 0xf5400d40))
            continue
        words.extend(row)
        prefixes.extend(((lo-4,4),(hi-7,7)))
        invalid.extend(('l',a) for a in (lo-4,hi-4,lo+12,hi+8,hi+12))
        for addr in row:
            invalid.extend((width,addr+delta) for width,delta in
                           (('b',0),('w',0),('w',3),('l',1),('l',2),('l',3)))
        for base,size in ((lo,12),(hi,8)):
            invalid.extend(('q',a) for a in range(base-7,base+size))
    def checked_ops(ops):
        start=logfile.stat().st_size
        expected=[]
        for op,addr,v in ops:
            key=addr if addr<0xf54005c0 else addr-0xf54005c0
            if op=='write':cp.write(addr,v)
            else:need(cp.read(addr)==v,'HTP selector readback differs at '+hex(addr))
            expected.append('op=%s offset=%#x value=%#x result=0'%(op,key,v))
        actual=htp_lines(start)
        need(actual==expected,'HTP selector dispatch differs: '+repr(actual))
        return actual
    reset_lines=checked_ops(('read',a,0) for a in words)
    replay=checked_ops((op,a,v) for j,a in enumerate(words)
                       for v in ((0x003c0014,) if j%5==2 else (1,4,16)) for op in ('write','read'))
    distinct=[(a,0x80000000+j) for j,a in enumerate(words)]
    writes=checked_ops(('write',a,v) for a,v in distinct)
    isolation=[('read',a,v) for a,v in distinct+list(preserved)]
    before_reject=checked_ops(isolation)
    start=logfile.stat().st_size
    commands=[]
    for width,addr in invalid:
        payload='0x123456788badf00d' if width=='q' else '0xff'
        commands.extend(('read%s %#x'%(width,addr),'write%s %#x %s'%(width,addr,payload)))
    for command in commands:cp.qtest(command)
    need(b'CP_HTP ' not in logfile.read_bytes()[start:],'HTP invalid selector access reached core')
    after_reject=checked_ops(isolation)
    count=1970+42+33+37+37+37+1293+639+45+45+45+45+45+45+45+45+45+36+45+45+24+24+24+24+12+24+12+12+12+2+46*len(indices)+11
    need(before_reject==after_reject and logfile.read_bytes().count(b'CP_HTP ')==count,
         'HTP isolation or log budget differs')
    successor_check=dict(indices=list(indices),reject_only=prefixes,old_lines=len(prefix),
                         old_sha256=digest,total_lines=count,model_reset=reset_lines,
                         static_sequence=replay,sentinel_writes=writes,before_reject=before_reject,
                         invalid_commands=commands,invalid_core_lines=0,after_reject=after_reject,
                         fresh_actual=False,physical_reset_known=False,ready_or_ack=False)
    return dict(original_sequence_readback=True,full_32bit_latch=True,
                initial_read_rejected=before_write,
                lower_neighbor_reg5d0_tested_separately=True,
                upper_neighbor_rejected=upper,
                reg5e4=dict(original_sequence_readback=True,full_32bit_latch=True,
                            initial_read_rejected=second_before_write,
                            lower_neighbor_reg5e0_tested_separately=True,
                            upper_neighbor_rejected=second_upper,
                            independent_from_reg5d4=True),
                regdd4=dict(original_sequence_readback=True,full_32bit_latch=True,
                            initial_read_rejected=third_before_write,
                            lower_neighbor_regdd0_tested_separately=True,
                            upper_neighbor_rejected=third_upper,
                            independent_from_earlier_words=True),
                regdd0=dict(original_sequence_readback=True,full_32bit_latch=True,
                            initial_read_rejected=fourth_before_write,
                            lower_neighbor_rejected=fourth_lower,
                            upper_neighbor_regdd4_preserved=True,
                            independent_from_earlier_words=True),
                reg5d0=dict(original_sequence_readback=True,full_32bit_latch=True,
                            initial_read_rejected=fifth_before_write,
                            lower_neighbor_rejected=fifth_lower,
                            upper_neighbor_reg5d4_preserved=True,
                            independent_from_earlier_words=True),
                reg5e0=dict(original_sequence_readback=True,full_32bit_latch=True,
                            initial_read_rejected=sixth_before_write,
                            lower_neighbor_rejected=sixth_lower,
                            upper_neighbor_reg5e4_preserved=True,
                            independent_from_earlier_words=True),
                frcrtg2=dict(functional_initial_value=0,bit14_set_clear=True,
                            lower_neighbor_reg8034=seventh_lower,
                            upper_neighbor_rejected=seventh_upper,
                            unsupported_write_rejected=unsupported_write,
                            independent_from_earlier_words=True,
                            physical_reset_known=False,ready_or_ack=False),
                reg8030=reg8030_result,
                reg8034=reg8034_result,
                reg8038_expanded=reg8038_result,
                reg803x_neighbors=reg803x_neighbors,
                mtg_sel=dict(functional_initial_value=0,mode_values=[0,1,2,3],
                            lower_neighbor_rejected=eighth_lower,
                            upper_neighbor_rejected=eighth_upper,
                            unsupported_write_rejected=mtg_sel_bad_write,
                            independent_from_earlier_words=True,
                            physical_reset_known=False,ready_or_ack=False),
                mtg_sel_hd_period=dict(original_value=0x1b7e47,full_32bit_latch=True,
                            initial_read_rejected=ninth_before,
                            lower_neighbor_rejected=ninth_lower,
                            upper_neighbor_24_period_preserved=True,
                            independent_from_earlier_words=True,
                            physical_reset_known=False,ready_or_ack=False),
                mtg_sel_24_period=dict(original_value=0x225dd9,full_32bit_latch=True,
                            initial_read_rejected=period24_before,
                            lower_neighbor_hd_period_preserved=True,
                            upper_neighbor_rejected=period24_upper,
                            upper_neighbor_write_rejected=period24_upper_write,
                            independent_from_earlier_words=True,
                            physical_reset_known=False,ready_or_ack=False),
                mtg_ref_det=dict(functional_initial_value=0,normal_values=[0,1,0x201],
                            selector2_readback=0x10201,
                            lower_neighbor_rejected=refdet_lower,
                            upper_neighbor_ref_hd_preserved=True,
                            unsupported_write_rejected=refdet_bad_write,
                            independent_from_earlier_words=True,
                            physical_reset_known=False,ready_or_ack=False),
                mtg_ref_hd=dict(original_value=0x1b7e47,full_32bit_latch=True,
                            initial_read_rejected=refhd_before,
                            lower_neighbor_ref_det_preserved=True,
                            upper_neighbor_ref_24_preserved=True,
                            independent_from_earlier_words=True,
                            physical_reset_known=False,ready_or_ack=False),
                mtg_ref_24=dict(original_value=0x225dd9,full_32bit_latch=True,
                            initial_read_rejected=ref24_before,
                            lower_neighbor_ref_hd_preserved=True,
                            upper_neighbor_rejected=ref24_upper,
                            upper_neighbor_write_rejected=ref24_upper_write,
                            independent_from_earlier_words=True,
                            physical_reset_known=False,ready_or_ack=False),
                mtg_cdc_recv_sel=dict(functional_initial_value=0,normal_value=1,
                            low_four_bit_readback=0xf,
                            lower_neighbor_aud_ofst_preserved=True,
                            upper_neighbor_ofst_preserved=True,
                            unsupported_write_rejected=recvsel_bad_write,
                            independent_from_earlier_words=True,
                            physical_reset_known=False,ready_or_ack=False),
                mtg_cdc_recv_ofst=dict(functional_initial_value=0,normal_value=0,
                            low_22_bit_readback=0x003fffff,bit31_readback=0x803fffff,
                            lower_neighbor_sel_preserved=True,
                            upper_neighbor_rejected=recvofst_upper,
                            upper_neighbor_write_rejected=recvofst_upper_write,
                            unsupported_write_rejected=recvofst_bad_write,
                            independent_from_earlier_words=True,
                            physical_reset_known=False,ready_or_ack=False),
                mtg_syn_recv_period=dict(functional_initial_value=0,normal_value=0x000dbf23,
                            low_22_bit_readback=0x003fffff,bit31_set_clear=True,
                            lower_neighbor_aud_halfperiod_preserved=True,
                            upper_neighbor_window_preserved=True,
                            unsupported_write_rejected=recvperiod_bad_write,
                            independent_from_earlier_words=True,
                            physical_reset_known=False,ready_or_ack=False),
                mtg_syn_recv_window=dict(functional_initial_value=0,normal_value=2,
                            low_22_bit_readback=0x003fffff,
                            lower_neighbor_period_preserved=True,
                            upper_neighbor_hsmode_preserved=True,
                            unsupported_write_rejected=recvwindow_bad_write,
                            independent_from_earlier_words=True,
                            physical_reset_known=False,ready_or_ack=False),
                mtg_syn_recv_hsmode=dict(functional_initial_value=0,normal_value=0,
                            low_six_bit_readback=0x3f,high_field_readback=0x003f003f,
                            lower_neighbor_window_preserved=True,
                            upper_neighbor_hsperiod_preserved=True,
                            unsupported_write_rejected=recvhsmode_bad_write,
                            independent_from_earlier_words=True,
                            physical_reset_known=False,ready_or_ack=False),
                mtg_syn_recv_hsperiod=dict(functional_initial_value=0,normal_value=0x000dbf23,
                            low_22_bit_readback=0x003fffff,
                            lower_neighbor_hsmode_preserved=True,
                            upper_neighbor_rejected=recvhsperiod_upper,
                            upper_neighbor_write_rejected=recvhsperiod_upper_write,
                            unsupported_write_rejected=recvhsperiod_bad_write,
                            independent_from_earlier_words=True,
                            physical_reset_known=False,ready_or_ack=False),
                mtg_syn_finv_1=dict(functional_initial_value=0,normal_value=0,
                            bit20_set_clear=True,
                            upper_neighbors_async0_async1_preserved=True,
                            unsupported_write_rejected=finv1_bad_write,
                            independent_from_earlier_words=True,
                            physical_reset_known=False,ready_or_ack=False),
                mtg_syn_async_0=dict(functional_initial_value=0,normal_async=0,
                            bit24_set_clear=True,
                            lower_neighbor_finv_preserved=True,
                            upper_neighbor_async1_preserved=True,
                            unsupported_write_rejected=async0_bad_write,
                            independent_from_earlier_words=True,
                            physical_reset_known=False,ready_or_ack=False),
                mtg_syn_async_1=dict(functional_initial_value=0,normal_async=0,
                            bit20_set_clear=True,
                            lower_neighbor_async0_preserved=True,
                            upper_neighbor_async2_preserved=True,
                            unsupported_write_rejected=async1_bad_write,
                            independent_from_earlier_words=True,
                            physical_reset_known=False,ready_or_ack=False),
                mtg_syn_async_2=dict(functional_initial_value=0,normal_async=0,
                            bit24_set_clear=True,
                            lower_neighbor_async1_preserved=True,
                            upper_neighbor_reg818=async2_upper,
                            upper_neighbor_reg818_write=async2_upper_write,
                            unsupported_write_rejected=async2_bad_write,
                            independent_from_earlier_words=True,
                            physical_reset_known=False,ready_or_ack=False),
                mtg_syn_dmyvbb0_period=dict(functional_initial_value=0,normal_value=0x000dbf23,
                            normal_bit31_readback=0x800dbf23,bit31_set_clear=True,
                            low_26_bit_readback=0x03ffffff,bit31_and_low_26_bit_readback=0x83ffffff,
                            lower_neighbor_rejected=dmyvbb0period_lower,
                            lower_neighbor_write_rejected=dmyvbb0period_lower_write,
                            upper_neighbor_window_preserved=True,
                            unsupported_write_rejected=dmyvbb0period_bad_write,
                            independent_from_earlier_words=True,
                            physical_reset_known=False,ready_or_ack=False),
                mtg_syn_dmyvbb0_window=dict(functional_initial_value=0,normal_value=2,
                            low_26_bit_readback=0x03ffffff,
                            lower_neighbor_period_preserved=True,
                            upper_neighbor_hsmode_preserved=True,
                            unsupported_write_rejected=dmyvbb0window_bad_write,
                            independent_from_earlier_words=True,
                            physical_reset_known=False,ready_or_ack=False),
                mtg_syn_dmyvbb0_hsmode=dict(functional_initial_value=0,normal_value=0,
                            low_six_bit_readback=0x3f,high_field_readback=0x003f003f,
                            lower_neighbor_window_preserved=True,
                            upper_neighbor_hsperiod_preserved=True,
                            unsupported_write_rejected=dmyvbb0hsmode_bad_write,
                            independent_from_earlier_words=True,
                            physical_reset_known=False,ready_or_ack=False),
                mtg_syn_dmyvbb0_hsperiod=dict(functional_initial_value=0,normal_value=0x000dbf23,
                            low_26_bit_readback=0x03ffffff,
                            lower_neighbor_hsmode_preserved=True,
                            upper_neighbor_dmyvbb1_period=dmyvbb0hsperiod_upper,
                            upper_neighbor_dmyvbb1_period_write=dmyvbb0hsperiod_upper_write,
                            unsupported_write_rejected=dmyvbb0hsperiod_bad_write,
                            independent_from_earlier_words=True,
                            physical_reset_known=False,ready_or_ack=False),
                mtg_cdc_abb_sel=dict(functional_initial_value=0,normal_value=1,
                            low_four_bit_readback=0xf,
                            lower_neighbor_rejected=abbsel_lower,
                            upper_neighbor_ofst_preserved=True,
                            unsupported_write_rejected=abbsel_bad_write,
                            independent_from_earlier_words=True,
                            physical_reset_known=False,ready_or_ack=False),
                mtg_cdc_abb_ofst=dict(functional_initial_value=0,normal_value=0,
                            low_22_bit_readback=0x003fffff,bit31_readback=0x803fffff,
                            lower_neighbor_sel_preserved=True,
                            upper_neighbor_aud_sel_preserved=True,
                            unsupported_write_rejected=abbofst_bad_write,
                            independent_from_earlier_words=True,
                            physical_reset_known=False,ready_or_ack=False),
                mtg_cdc_aud_sel=dict(functional_initial_value=0,normal_value=0,
                            low_four_bit_readback=0xf,
                            lower_neighbor_abb_ofst_preserved=True,
                            upper_neighbor_aud_ofst_preserved=True,
                            unsupported_write_rejected=audsel_bad_write,
                            separate_high_field_write_rejected=audsel_high_field_write,
                            independent_from_earlier_words=True,
                            physical_reset_known=False,ready_or_ack=False),
                mtg_cdc_aud_ofst=dict(functional_initial_value=0,normal_value=0,
                            low_22_bit_readback=0x003fffff,bit31_set_clear=True,
                            lower_neighbor_aud_sel_preserved=True,
                            upper_neighbor_recv_sel_preserved=True,
                            unsupported_write_rejected=audofst_bad_write,
                            bit22_30_gap_write_rejected=audofst_gap_write,
                            independent_from_earlier_words=True,
                            physical_reset_known=False,ready_or_ack=False),
                mtg_syn_abb_period=dict(functional_initial_value=0,normal_value=0x000dbf23,
                            low_22_bit_readback=0x003fffff,bit31_set_clear=True,
                            lower_neighbor_rejected=abbperiod_lower,
                            upper_neighbor_window_preserved=True,
                            unsupported_write_rejected=abbperiod_bad_write,
                            independent_from_earlier_words=True,
                            physical_reset_known=False,ready_or_ack=False),
                mtg_syn_abb_window=dict(functional_initial_value=0,normal_value=2,
                            low_22_bit_readback=0x003fffff,
                            lower_neighbor_period_preserved=True,
                            upper_neighbor_aud_period_preserved=True,
                            unsupported_write_rejected=abbwindow_bad_write,
                            independent_from_earlier_words=True,
                            physical_reset_known=False,ready_or_ack=False),
                mtg_cdc_dmyvbb0_sel=dict(functional_initial_value=0,normal_value=1,
                            low_four_bit_readback=0xf,
                            lower_neighbor_is_dmycam1_ofst=True,
                            upper_neighbor_ofst_preserved=True,
                            unsupported_write_rejected=dmyvbb0sel_bad_write,
                            independent_from_earlier_words=True,
                            physical_reset_known=False,ready_or_ack=False),
                mtg_cdc_dmyvbb0_ofst=dict(functional_initial_value=0,normal_value=0x36,
                            low_26_bit_readback=0x03ffffff,bit31_readback=0x83ffffff,
                            lower_neighbor_sel_preserved=True,
                            upper_neighbor_dmyvbb1_sel=dmyvbb0ofst_upper,
                            upper_neighbor_dmyvbb1_sel_write=dmyvbb0ofst_upper_write,
                            unsupported_write_rejected=dmyvbb0ofst_bad_write,
                            independent_from_earlier_words=True,
                            physical_reset_known=False,ready_or_ack=False),
                mtg_cdc_reglt1_sel=dict(functional_initial_value=0,normal_value=1,
                            low_four_bit_readback=0xf,
                            lower_neighbor_zpd_ofst=reglt1sel_lower,
                            lower_neighbor_zpd_ofst_write=reglt1sel_lower_write,
                            upper_neighbor_ofst_preserved=True,
                            unsupported_write_rejected=reglt1sel_bad_write,
                            separate_high_field_write_rejected=reglt1sel_high_field_write,
                            independent_from_earlier_words=True,
                            physical_reset_known=False,ready_or_ack=False),
                mtg_cdc_reglt1_ofst=dict(functional_initial_value=0,normal_value=0,
                            low_26_bit_readback=0x03ffffff,bit31_readback=0x83ffffff,
                            lower_neighbor_sel_preserved=True,
                            upper_neighbor_rejected=reglt1ofst_upper,
                            upper_neighbor_write_rejected=reglt1ofst_upper_write,
                            unsupported_write_rejected=reglt1ofst_bad_write,
                            independent_from_earlier_words=True,
                            physical_reset_known=False,ready_or_ack=False),
                mtg_syn_reglt1_period=dict(functional_initial_value=0,normal_value=0x000dbf23,
                            low_26_bit_readback=0x03ffffff,bit31_set_clear=True,
                            bit31_and_low_26_bit_readback=0x83ffffff,
                            lower_neighbor_zpd_hsperiod=reglt1period_lower,
                            lower_neighbor_zpd_hsperiod_write=reglt1period_lower_write,
                            upper_neighbor_window_preserved=True,
                            unsupported_write_rejected=reglt1period_bad_write,
                            independent_from_earlier_words=True,
                            physical_reset_known=False,ready_or_ack=False),
                mtg_syn_reglt1_window=dict(functional_initial_value=0,normal_value=2,
                            low_26_bit_readback=0x03ffffff,
                            lower_neighbor_period_preserved=True,
                            upper_neighbor_rejected=reglt1window_upper,
                            upper_neighbor_write_rejected=reglt1window_upper_write,
                            unsupported_write_rejected=reglt1window_bad_write,
                            independent_from_earlier_words=True,
                            physical_reset_known=False,ready_or_ack=False),
                mtg_syn_finv_0=dict(functional_initial_value=0,normal_value=0,bit28_set_clear=True,
                            upper_neighbor_finv_1_preserved=True,lower_neighbor_0800_unmapped=True,
                            bit0_write_rejected=finv0_bit0_write,
                            bit8_write_rejected=finv0_bit8_write,
                            bit31_write_rejected=finv0_bit31_write,
                            independent_from_earlier_words=True,
                            physical_reset_known=False,ready_or_ack=False),
                mtg_syn_aud_period=dict(functional_initial_value=0,normal_value=0x1b7e47,
                            second_table_value=0x225dd9,low_22_bit_readback=0x003fffff,
                            bit22_write_rejected=audperiod_bit22_write,
                            bit31_write_rejected=audperiod_bit31_write,
                            independent_from_earlier_words=True,
                            physical_reset_known=False,ready_or_ack=False),
                mtg_syn_aud_window=dict(functional_initial_value=0,normal_value=2,
                            low_22_bit_readback=0x003fffff,
                            lower_neighbor_aud_period_preserved=True,
                            bit22_write_rejected=audwindow_bit22_write,
                            independent_from_earlier_words=True,
                            physical_reset_known=False,ready_or_ack=False),
                mtg_syn_aud_halfperiod=dict(functional_initial_value=0,normal_value=0,
                            low_22_bit_readback=0x003fffff,
                            upper_neighbor_recv_period_preserved=True,
                            bit31_write_rejected=audhalfperiod_bit31_write,
                            independent_from_earlier_words=True,
                            physical_reset_known=False,ready_or_ack=False),
                mtg_cdc_dmyvbb3_sel=dict(functional_initial_value=0,normal_value=1,
                            low_four_bit_readback=0xf,
                            lower_neighbor_017c_is_r68b_dmyvbb2_ofst=True,
                            unsupported_write_rejected=dmyvbb3sel_bad_write,
                            separate_high_field_write_rejected=dmyvbb3sel_high_field_write,
                            independent_from_earlier_words=True,
                            physical_reset_known=False,ready_or_ack=False),
                mtg_cdc_dmyvbb3_ofst=dict(functional_initial_value=0,normal_value=0,
                            low_26_bit_readback=0x03ffffff,bit31_readback=0x83ffffff,
                            lower_neighbor_sel_preserved=True,
                            upper_neighbor_0188_unmapped=True,
                            unsupported_write_rejected=dmyvbb3ofst_bad_write,
                            independent_from_earlier_words=True,
                            physical_reset_known=False,ready_or_ack=False),
                mtg_syn_dmyvbb3_period=dict(functional_initial_value=0,normal_value=0x000dbf23,
                            low_26_bit_readback=0x03ffffff,bit31_set_clear=True,
                            lower_neighbor_092c_is_r68b_dmyvbb2_hsperiod=True,
                            unsupported_write_rejected=dmyvbb3period_bad_write,
                            independent_from_earlier_words=True,
                            physical_reset_known=False,ready_or_ack=False),
                mtg_syn_dmyvbb3_window=dict(functional_initial_value=0,normal_value=2,
                            low_26_bit_readback=0x03ffffff,
                            lower_neighbor_period_preserved=True,
                            unsupported_write_rejected=dmyvbb3window_bad_write,
                            independent_from_earlier_words=True,
                            physical_reset_known=False,ready_or_ack=False),
                mtg_syn_dmyvbb3_hsmode=dict(functional_initial_value=0,normal_value=0,
                            bits_5_0_and_16_21_readback=0x003f003f,
                            unsupported_write_rejected=dmyvbb3hsmode_bad_write,
                            independent_from_earlier_words=True,
                            physical_reset_known=False,ready_or_ack=False),
                mtg_syn_dmyvbb3_hsperiod=dict(functional_initial_value=0,normal_value=0x000dbf23,
                            low_26_bit_readback=0x03ffffff,
                            upper_neighbor_0940_unmapped=True,
                            unsupported_write_rejected=dmyvbb3hsperiod_bad_write,
                            finv_1_async_1_unchanged=True,
                            independent_from_earlier_words=True,
                            physical_reset_known=False,ready_or_ack=False),
                mtg_groups=groups,
                mtg_group_sel_window=dict(base=0xf5410118,bytes=0x4c,
                            lower_neighbor_0114_unmapped=True,upper_neighbor_0174_unmapped=True,
                            physical_reset_known=False,ready_or_ack=False),
                mtg_group_period_window=dict(base=0xf5410858,bytes=0xa0,
                            lower_neighbor_0854_unmapped=True,upper_neighbor_08f8_unmapped=True,
                            physical_reset_known=False,ready_or_ack=False),
                mtg_syn_finv_1_async_1_group_bits=dict(finv_1_group_bits=0,async_1_group_bits=0x3020,
                            bit20_plus_group_bits=True,unsupported_writes_rejected=True,
                            dmycam1_ofst_through_dmyvbb0_window=True,
                            physical_reset_known=False,ready_or_ack=False),
                mtg_special_groups=special_groups,
                mtg_special_async_2=special_async_2,
                bit_table=bit_table_results,
                bit_table_bad_writes=bit_table_bad_writes,
                bit_table_neighbors=bit_table_neighbors,
                r128_jpeg_iec_syncsel=r128_result,
                r130_selector19_words=r130_result,
                r130_model=dict(property='r130-words',secondary_instance=True,secondary_ext_slots=2,
                                main_ext_slots=ext_slots,secondary_windows=[[hex(w8d0),4],[hex(wd0),4]],
                                fresh_actual=False,functional_reset=0,physical_reset_known=False,
                                ready_or_ack=False,irq=False,clock=False,reset=False,
                                dmmcfg_side_effect=False,side_effects=False,physical_compatible=False),
                r131_selector93_words=r131_result,
                r131_model=dict(property='r131-words',third_instance=True,third_ext_slots=2,
                                main_ext_slots=ext_slots,third_windows=[[hex(w810),4],[hex(w010),4]],
                                fresh_actual=False,functional_reset=0,physical_reset_known=False,
                                ready_or_ack=False,irq=False,clock=False,reset=False,
                                dmmcfg_side_effect=False,side_effects=False,physical_compatible=False),
                r132_selector21_words=r132_result,
                r132_model=dict(property='r132-words',fourth_instance=True,fourth_ext_slots=2,
                                main_ext_slots=ext_slots,fourth_windows=[[hex(w840),4],[hex(w040),4]],
                                fresh_actual=False,functional_reset=0,physical_reset_known=False,
                                ready_or_ack=False,irq=False,clock=False,reset=False,
                                dmmcfg_side_effect=False,side_effects=False,physical_compatible=False),
                r133_selector22_words=r133_result,
                r133_model=dict(property='r133-words',fifth_instance=True,fifth_ext_slots=2,
                                main_ext_slots=ext_slots,fifth_windows=[[hex(w850),4],[hex(w050),4]],
                                fresh_actual=False,functional_reset=0,physical_reset_known=False,
                                ready_or_ack=False,irq=False,clock=False,reset=False,
                                dmmcfg_side_effect=False,side_effects=False,physical_compatible=False),
                r134_tbh_words=r134_result,
                r136_bfi_words=r136_result,
                r138_descriptor_words=r138_result,
                r142_descriptor_words=r142_result,
                r144_descriptor_words=r144_result,
                r145_descriptor_words=r145_result,
                r149_descriptor_words=r149_result,
                r151_descriptor_words=r151_result,
                r152_descriptor_words=r152_result,
                r154_descriptor_words=r154_result,
                r156_descriptor_words=r156_result,
                r160_descriptor_words=r160_result,
                r158_descriptor_words=r158_result,
                r157_packed_words=r157_result,
                r161_thumb_rmw_words=r161_result,
                r163_thumb_config_words=r163_result,
                r164_thumb_config_words=r164_result,
                r165_thumb_rmw_read_words=r165_result,
                r166_thumb_bfi_rmw_word=r166_result,
                r168_thumb_store_words=r168_result,
                r169_thumb_bic_rmw_word=r169_result,
                r170_thumb_bic_rmw_word=r170_result,
                r171_thumb_orr_rmw_word=r171_result,
                r67_groups=r67_groups,
                r68_groups=r68_groups,r68_bad_writes=r68_bad_writes,
                r68_generic=r68_generic_result,r68_neighbors=r68_neighbors_result,
                r69_groups=r69_groups,r69_bad_writes=r69_bad_writes,
                r69_generic=r69_generic_result,r69_neighbors=r69_neighbors_result,
                r79_groups=r79_groups,r79_generic=r79_generic_result,r79_neighbors=r79_neighbors_result,
                r80_groups=r80_groups,r80_generic=r80_generic_result,r80_neighbors=r80_neighbors_result,
                r104_groups=r104_groups,r104_generic=r104_generic_result,r104_isolation=r104_isolation_result,r104_neighbors=r104_neighbors_result,r104_model=r104_model,
                r107_groups=r107_groups,r107_generic=r107_generic_result,r107_isolation=r107_isolation_result,r107_neighbors=r107_neighbors_result,r107_model=r107_model,
                r108_groups=r108_groups,r108_generic=dict(claims_original_values=False,transactions=generic108),
                r108_isolation=dict(independent=True,transactions=isolation108),
                r108_neighbors=dict(not_mapped=list(map(hex,holes)),subword_unaligned_rejected=True,structural_reject_readback=final108),
                selector_successors=successor_check,
                r108_model=dict(ext_slots=ext_slots,windows_extended=False,model_reset=0,physical_reset_known=False,ready_or_ack=False,
                                irq=False,clock=False,reset=False,dmmcfg_side_effect=False,side_effects=False,physical_compatible=False),
                r67_bad_writes=r67_bad_writes,
                r67_neighbors=r67_neighbors_result,
                mtg_special_neighbors=dict(lnzcv_sel_lower=lsel_lower,lnzcv_sel_upper=lsel_upper,
                            lnzcv_period_lower=lperiod_lower,lnzcv_period_upper=lperiod_upper,
                            zpd_sel_lower=zsel_lower,zpd_period_lower=zperiod_lower,
                            lnzcv_sel_unaligned=lsel_unaligned,
                            physical_reset_known=False,ready_or_ack=False),
                physical_reset_known=False,ready_or_ack=False,irq_generated=False)


def p2s_config(cp, result):
    log=cp.out/(cp.side+'.stderr')
    route='CP_P2S profile=cold-empty-irq-config-v1 prefix=7 pending=0 irq=0 physical_reset_known=0'
    need(log.read_text(errors='replace').splitlines().count(route)==1,'Missing P2S opt-in')
    tx=result['p2s_transactions']=[]
    def check(op,reg,event,data=None,readback=None):
        command=f'{op} {0xf4800000+reg:#x}'+('' if data is None else f' {data:#x}')
        start=log.stat().st_size
        reply=cp.qtest(command)
        events=[s for s in log.read_bytes()[start:].decode(errors='replace').splitlines() if s.startswith('CP_P2S ')]
        tx.append(dict(command=command,reply=reply,events=events))
        need(events==([] if event is None else ['CP_P2S '+event]),'P2S callback differs: '+repr(tx[-1]))
        if readback is not None:
            need(len(reply)==1 and int(reply[0],16)==readback,'Unexpected P2S readback')
    def read(reg,value):
        check('readl',reg,f'read reg={reg:x} value={value}',readback=value)
    read(0x908,0);read(0x904,0)
    check('writel',0x904,'clear-request reg=904 value=1',1)
    read(0x908,0);check('writel',0x908,'write reg=908 value=1',1)
    read(0x908,1);read(0x904,0)
    for reg in (0x904,0x908):
        check('writel',reg,f'reject-data offset={reg-0x8fd} value=2',2)
    check('writel',0x904,'reject-data offset=7 value=0',0)
    for reg in (0x8fd,0x900,0x904,0x908):
        for kind,width in (('b',1),('w',2),('q',8),('l',4)):
            addr=reg+1 if kind=='l' else reg
            for op in ('read','write'):
                check(op+kind,addr,f'reject-{op} offset={addr-0x8fd} size={width}',0 if op=='write' else None)
    for reg in (0x800,0x808,0x90c):
        check('readl',reg,None);check('writel',reg,None,1)
    read(0x908,1);read(0x904,0)
    check('writel',0x908,'write reg=908 value=0',0);read(0x908,0)
    return dict(model_reset=0,physical_reset_known=False,irq=False,ready_or_ack=False,mask_readback=True)


def jpeg_word(cp, result, bank, base):
    # Keep the failing transaction even if record_check catches a content failure.
    tag='CP_'+bank.upper()
    log=cp.out/(cp.side+'.stderr')
    evidence=result[bank+'_evidence']=dict(window=[hex(base),4],model_reset=0,physical_reset_known=False,
        physical_compatible=False,ready_or_ack=False,irq=False,fresh_actual=False,transactions=[],negative=[])
    route=tag+'_PREFIX vacant_bytes=7 target_bytes=4 reject_only=1'
    need(log.read_text(errors='replace').splitlines().count(route)==1,'Missing '+tag+' pre-map occupancy check')
    evidence['route']=route
    def request(op,delta,value=None):
        command=f'{op} {base+delta:#x}'
        if value is not None:
            command+=f' {value:#x}'
        start=log.stat().st_size
        reply=cp.qtest(command)
        events=[]
        for line in log.read_bytes()[start:].decode(errors='replace').splitlines():
            if line.startswith('CP_F55'):
                need(line.startswith(tag+' '),'Unexpected other JPEG bank callback')
                fields=dict(field.split('=',1) for field in line.split()[1:])
                events.append([fields['op'],int(fields['offset'],16),int(fields['size']),int(fields['value'],16)])
        callbacks=[row for row in events if row[0] in ('read','write')]
        tx=dict(command=command,reply=reply,events=events,callback_count=len(callbacks))
        evidence['transactions'].append(tx)
        return tx
    def lanes():
        values=[None]*4
        for i in (1,0,2,3):
            tx=request('readb',i)
            need(len(tx['reply'])==1 and re.fullmatch(r'0x[0-9a-fA-F]+',tx['reply'][0]),'Malformed byte read')
            values[i]=int(tx['reply'][0],16)
            need(tx['events']==[['read',i,1,values[i]]] and values[i]<=255,'Expected one byte callback: '+repr(tx))
        return values
    def write(value):
        tx=request('writel',0,value)
        need(tx['events']==[['write',0,4,value]],'Expected one word callback: '+repr(tx))
    need(lanes()==[0]*4,'Experimental reset differs')
    evidence['sequences']=[]
    for sample in (0xa55a00c3,0x1357ff02):
        write(sample)
        before=lanes()
        x=int.from_bytes(bytes(before),'little')
        need(x==sample,'Probe did not preserve all four lanes')
        write(x|0x100)  # Firmware operation, not a model side effect.
        after=lanes()
        evidence['sequences'].append(dict(x=hex(x),before=before,written=hex(x|0x100),after=after))
        need(int.from_bytes(bytes(after),'little')==x|0x100,'Firmware-style RMW readback differs')
    sentinel=0xa55a00c3
    write(sentinel)
    # Include both sides and every possible overlapping start for whole 1/2/4/8-byte operations.
    cases=[(op,d) for d in (-12,-8,*range(-7,4),4,8)
           for op in ('readb','writeb','readw','writew','readl','writel','readq','writeq')]
    evidence['positive']=[]
    evidence['outer_read_fragments']=[]
    for op,delta in cases:
        before=lanes()
        need(before==[0xc3,0,0x5a,0xa5],'Sentinel changed before '+op)
        data={'writeb':0x96,'writew':0x5eed,'writel':0x8badf00d,'writeq':0x123456788badf00d}.get(op)
        index=len(evidence['transactions'])
        tx=request(op,delta,data)
        after=lanes()
        unchanged=before==after
        row=dict(index=index,command=tx['command'],delta=delta,before=before,after=after,
                 callback_count=tx['callback_count'],unchanged=unchanged)
        if op=='readb' and 0<=delta<4:
            evidence['positive'].append(row)
            need(unchanged and tx['events']==[['read',delta,1,before[delta]]] and
                 len(tx['reply'])==1 and int(tx['reply'][0],16)==before[delta],'R8 matrix differs')
            continue
        if op=='writel' and delta==0:
            evidence['positive'].append(row)
            need(tx['events']==[['write',0,4,data]] and after==list(data.to_bytes(4,'little')),'W32 matrix differs')
            write(sentinel)
            continue
        evidence['negative'].append(row)
        need(unchanged and not any(event[0]=='write' for event in tx['events']),
             f'Unexpected partial write: {tx!r} lanes {before} -> {after}')
        if delta < -7 and op.startswith('read') and tx['callback_count']:
            evidence['outer_read_fragments'].append(index)
        else:
            need(not tx['callback_count'],'Invalid access reached target: '+repr(tx))
        if -7<=delta<4:
            width={'b':1,'w':2,'l':4,'q':8}[op[-1]]
            direction='write' if op.startswith('write') else 'read'
            event=['prefix-'+direction,delta+7,width,0] if delta<0 else ['reject-'+direction,delta,width,0]
            need(tx['events']==[event],'Invalid request split or unobserved: '+repr(tx))
    need(not evidence['outer_read_fragments'],'Outer read fragments reached the target: '+repr(evidence['outer_read_fragments']))
    return write,lanes


def f55a_word(cp, result):
    banks=[jpeg_word(cp,result,f'f55{letter}',0xf55a1214+i*0x10000) for i,letter in enumerate('abcde')]
    values=(0xa012347e,0x42dc31ae,0x9e52b60c,0x715ac8f3,0xec410b85)
    for (write,_),value in zip(banks,values):
        write(value)
    observed=[lanes() for _,lanes in banks]
    need(observed==[list(v.to_bytes(4,'little')) for v in values],'JPEG_R bank isolation differs')
    result['jpeg_isolation']=observed
    return dict(device='a7c2-cp-f55a-word',all_negative_unchanged=True,model_reset=0,physical_reset_known=False,
                ready_or_ack=False,physical_compatible=False,irq=False,side_effects=False)


def f493_counter(cp):
    """r105: experimental F493 bank +0xe0 read-only virtual-time counter candidate.
    Three exact 4-byte windows share one arbitrary VM-start epoch (never physical calibration).
    QEMU qtest is started with -S, so virtual time advances only through clock_step:
    clock_step 1000ns must advance exactly 2 ticks in this no-wrap interval. Zero is an ordinary counter value."""
    banks=(0xf48300e0,0xf48400e0,0xf48500e0)
    logfile=cp.out/(cp.side+'.stderr')
    def lines(start):
        return [x for x in logfile.read_bytes()[start:].decode(errors='replace').splitlines() if x.startswith('CP_F493_COUNTER')]
    start=logfile.stat().st_size
    first=[cp.read(b) for b in banks]
    cp.qtest('clock_step 1000')
    second=[cp.read(b) for b in banks]
    third=[cp.read(b) for b in banks]
    need(all((second[i]-first[i])&0xffffffff == 2 for i in range(3)),
         'clock_step 1000ns did not advance exactly 2 counter ticks: %r -> %r'%(first,second))
    need(all(second[i]>=first[i] and third[i]>=second[i] for i in range(3)),
         'counter decreased in the no-wrap interval: %r %r %r'%(first,second,third))
    shared=first[0]==first[1]==first[2] and second[0]==second[1]==second[2] and third[0]==third[1]==third[2]
    need(shared,'three windows did not sample the same virtual-time value: %r %r %r'%(first,second,third))
    accepted=lines(start)
    need(all('result=0' in x for x in accepted),'accepted counter read was rejected: '+repr(accepted))
    rejected_writes=[rejected_write(cp,b,0xdeadbeef,'CP_F493_COUNTER') for b in banks]
    subword=[]
    for b in banks:
        start=logfile.stat().st_size
        cp.qtest('writeb %#x 0xff'%b);cp.qtest('writew %#x 0xff00'%b)
        cp.qtest('readb %#x'%b);cp.qtest('readw %#x'%b)
        got=lines(start)
        need(len(got)==4 and all('result=-1' in x for x in got),'subword access was not rejected: '+repr(got))
        subword.append(dict(bank=hex(b),lines=got))
    unaligned=[]
    for b in banks:
        start=logfile.stat().st_size
        cp.qtest('writel %#x 0xdeadbeef'%(b+2));cp.qtest('readl %#x'%(b+2))
        got=lines(start)
        need(len(got)==2 and all('result=-1' in x for x in got),'unaligned access was not rejected: '+repr(got))
        unaligned.append(dict(bank=hex(b+2),lines=got))
    neighbors=[]
    for b in banks:
        start=logfile.stat().st_size
        for addr in (b-4,b+4):
            cp.qtest('readl %#x'%addr)
        got=lines(start)
        need(not got,'an unmapped neighbour produced a counter device access: '+repr(got))
        neighbors.append(dict(bank=hex(b),addresses=[hex(b-4),hex(b+4)],device_log=False))
    final=[cp.read(b) for b in banks]
    need(all(final[i]>=third[i] for i in range(3)),'rejected accesses changed the counter value')
    return dict(device='a7c2-cp-f493-counter',windows=[hex(b) for b in banks],read_only=True,
                value='(uint32_t)(qemu_clock_get_ns(QEMU_CLOCK_VIRTUAL)/500)',ticks_per_microsecond=2,
                epoch='arbitrary experimental VM-start epoch',fresh_actual=False,physical_calibration=False,
                physical_reset_known=False,free_running_hardware_proven=False,zero_is_ready=False,
                zero_is_ordinary_counter_value=True,monotonic_no_wrap_only=True,
                first=[hex(v) for v in first],after_clock_step_1000ns=[hex(v) for v in second],third=[hex(v) for v in third],
                delta_after_clock_step_1000ns=[(second[i]-first[i])&0xffffffff for i in range(3)],
                shared_timebase_value=shared,monotonic_no_wrap=True,
                rejected_writes=rejected_writes,subword=subword,unaligned=unaligned,neighbors=neighbors,
                final=[hex(v) for v in final],accepted_transactions=len(accepted),
                irq=False,timer=False,pending=False,ready=False,clock=False,reset=False,dmmcfg_side_effect=False,
                side_effects=False,physical_compatible=False)


def scu_i2c(cp):
    need(cp.read(0xf1388150)==0,'SCU clock21 DATA reset/readback differs')
    cp.write(0xf1388150,0x55);cp.write(0xf1388154,0x0a)
    need(cp.read(0xf1388154)==0x5f,'SCU clock21 SET readback differs')
    cp.write(0xf1388158,0x05)
    need(cp.read(0xf1388158)==0x5a,'SCU clock21 CLR readback differs')
    need(cp.read(0xf1388150)==0x5a,'SCU clock21 SET/CLR do not share the DATA latch')
    unknown_sub21=rejected(cp,0xf138815c,'CP_SCU')
    pll=pll_transactions(cp)
    need(cp.read(0xf138810c)==0,'SCU PLL3 reset/readback differs')
    cp.write(0xf138810c,0xdeadbeef)
    need(cp.read(0xf138810c)==0xdeadbeef,'SCU PLL3 full-word readback differs')
    cp.write(0xf138810c,0)
    pll3_unaligned=rejected(cp,0xf138810d,'CP_SCU')
    need(cp.read(0xf1388110)==0,'SCU PLL4 reset/readback differs')
    cp.write(0xf1388110,0x2468ace0)
    need(cp.read(0xf1388110)==0x2468ace0,'SCU PLL4 full-word readback differs')
    need(cp.read(0xf138810c)==0,'SCU PLL4 write aliased PLL3')
    cp.write(0xf138810c,0x13579bdf)
    need(cp.read(0xf1388110)==0x2468ace0,'SCU PLL3 write aliased PLL4')
    cp.write(0xf138810c,0)
    pll4_unaligned=rejected(cp,0xf1388111,'CP_SCU')
    pll5_unknown=rejected(cp,0xf1388114,'CP_SCU')
    # r61: 0xb715f6 writes 0x11 to SCU+0x124 (CXD900XX_PLL(9)) and reads it back;
    # the read-back only feeds a shadow, so plain storage with no status bit suffices.
    cp.write(0xf1388124,0x11)
    need(cp.read(0xf1388124)==0x11,'Original SCU PLL word 9 write/readback was not consumed')
    cp.write(0xf1388124,1);cp.write(0xf1388124,0)
    need(cp.read(0xf1388124)==0,'SCU PLL word 9 is not plain storage')
    cp.write(0xf1388124,0xffffffff)
    need(cp.read(0xf1388124)==0xffffffff,'SCU PLL word 9 is not a full 32-bit word')
    cp.write(0xf1388124,0x11)
    need(cp.read(0xf138810c)==0 and cp.read(0xf1388110)==0x2468ace0,
         'SCU PLL word 9 aliased PLL3 or PLL4')
    pll_word9_unaligned=rejected(cp,0xf1388125,'CP_SCU')
    logfile=cp.out/(cp.side+'.stderr');before=logfile.stat().st_size
    pll_word9_lower_neighbor=cp.read(0xf1388120)
    pll_word9_upper_neighbor=cp.read(0xf1388128)
    need('CP_SCU' not in logfile.read_bytes()[before:].decode(errors='replace'),
         'The PLL word 9 window leaked onto 0xf1388120 or 0xf1388128')
    cp.write(0xf1388204,0xcc10)
    need(cp.read(0xf1388204)==0xcc10,'Original SCU clock32 SET/readback was not consumed')
    cp.write(0xf1388208,0x10)
    need(cp.read(0xf1388208)==0xcc00,'SCU clock32 CLR readback differs')
    cp.write(0xf1388204,0x20)
    need(cp.read(0xf1388208)==0xcc20,'SCU clock32 SET/CLR semantics are not independent')
    unknown_sub32=rejected(cp,0xf138820c,'CP_SCU')
    cp.write(0xf1388004,0)
    need(cp.read(0xf1388000)==0,'Original SCU clock0 SET-zero transaction was not consumed')
    cp.write(0xf1388008,0x100)
    need(cp.read(0xf1388008)==0,'Original SCU clock0 CLR/readback was not consumed')
    cp.write(0xf1388000,0x10);cp.write(0xf1388004,0x20)
    need(cp.read(0xf1388004)==0x30,'SCU clock0 SET readback differs')
    cp.write(0xf1388008,0x10)
    need(cp.read(0xf1388008)==0x20,'SCU clock0 CLR readback differs')
    need(cp.read(0xf1388000)==0x20,'SCU clock0 SET/CLR do not share the DATA latch')
    clock1_set_read=rejected(cp,0xf1388014,'CP_SCU')
    clock1_clr_read=rejected(cp,0xf1388018,'CP_SCU')
    unknown_sub0=rejected(cp,0xf138800c,'CP_SCU')
    cp.write(0xf1388234,0)
    need(cp.read(0xf1388234)==0,'Original SCU clock35 SET-zero/readback was not consumed')
    cp.write(0xf1388238,0x30000)
    need(cp.read(0xf1388238)==0,'Original SCU clock35 CLR/readback was not consumed')
    cp.write(0xf1388230,0x10);cp.write(0xf1388234,0x20)
    need(cp.read(0xf1388234)==0x30,'SCU clock35 SET readback differs')
    cp.write(0xf1388238,0x10)
    need(cp.read(0xf1388230)==0x20,'SCU clock35 CLR companion differs')
    need(cp.read(0xf1388238)==0x20,'SCU clock35 CLR readback differs')
    cp.write(0xf1388234,0x08)
    need(cp.read(0xf1388238)==0x28,'SCU clock35 SET/CLR semantics are not independent')
    unknown_sub=rejected(cp,0xf138823c,'CP_SCU')
    # r60: the bit20 setter b742b2 (r0 = 0) writes SET 0, reads it back, then
    # writes CLR 0x100000 and reads that back; b71c38 then dumps DATA/SET/CLR.
    cp.write(0xf1388224,0)
    need(cp.read(0xf1388224)==0,'Original SCU clock34 SET-zero/readback was not consumed')
    cp.write(0xf1388228,0x100000)
    need(cp.read(0xf1388228)==0,'Original SCU clock34 CLR/readback was not consumed')
    need(cp.read(0xf1388220)==0,'SCU clock34 DATA readback differs')
    cp.write(0xf1388220,0x10);cp.write(0xf1388224,0x20)
    need(cp.read(0xf1388224)==0x30,'SCU clock34 SET readback differs')
    cp.write(0xf1388228,0x10)
    need(cp.read(0xf1388220)==0x20,'SCU clock34 CLR companion differs')
    need(cp.read(0xf1388228)==0x20,'SCU clock34 CLR readback differs')
    cp.write(0xf1388224,0x08)
    need(cp.read(0xf1388228)==0x28,'SCU clock34 SET/CLR semantics are not independent')
    unknown_sub34=rejected(cp,0xf138822c,'CP_SCU')
    clock34_unaligned=rejected(cp,0xf1388221,'CP_SCU')
    logfile=cp.out/(cp.side+'.stderr');before=logfile.stat().st_size
    clock33_unmapped=cp.read(0xf1388210)
    need('CP_SCU' not in logfile.read_bytes()[before:].decode(errors='replace'),
         'The ch34 window leaked onto the unmapped ch33 at 0xf1388210')
    need(cp.read(0xf1388230)==0x28,'SCU clock35 changed next to clock34')
    # r86: independent CLKSEL(5) group at SCU+0x250. Candidate and generic storage stay separate.
    base5=0xf1388250
    pattern5=re.compile(r'op=(read|write) bank=(-?\d+) offset=(0x[0-9a-f]+) value=(0x[0-9a-f]+) result=(-?[0-9]+)')
    def lines5(start):
        return ['op=%s bank=%s offset=%s value=%s result=%s'%m.groups()
                for m in pattern5.finditer(logfile.read_bytes()[start:].decode(errors='replace'))]
    c5=logfile.stat().st_size
    cp.write(base5+8,3);need(cp.read(base5)==0,'CLKSEL5 CLR=3 did not leave reset latch zero')
    cp.write(base5+4,1);need(cp.read(base5)==1,'CLKSEL5 SET=1 candidate readback differs')
    cp.write(base5+8,0xc);need(cp.read(base5)==1,'CLKSEL5 selector6 CLR=0xc candidate readback differs')
    cp.write(base5+4,4);need(cp.read(base5)==5,'CLKSEL5 selector6 SET=4 candidate readback differs')
    candidate5=lines5(c5)
    need(len(candidate5)==8,'CLKSEL5 candidate transaction count differs')
    g5=logfile.stat().st_size
    for address,value,expected in ((base5,0xdeadbeef,0xdeadbeef),(base5+4,0x11111111,0xdfbdbfff),
                                   (base5+8,0x22222222,0xdd9d9ddd),(base5,0,0),
                                   (base5+4,0x80000001,0x80000001),(base5+8,1,0x80000000)):
        cp.write(address,value)
        need(cp.read(base5)==expected,'CLKSEL5 generic DATA readback differs at '+hex(address))
    generic5=lines5(g5)
    need(len(generic5)==12,'CLKSEL5 generic transaction count differs')
    clksel5_set_read=rejected(cp,base5+4,'CP_SCU')
    clksel5_clr_read=rejected(cp,base5+8,'CP_SCU')
    clksel5_unknown_sub=rejected(cp,base5+0xc,'CP_SCU')
    clksel5_unaligned=rejected(cp,base5+1,'CP_SCU')
    before=logfile.stat().st_size
    cp.qtest('writeb %#x 0xff'%base5);cp.qtest('writew %#x 0xffff'%base5);cp.qtest('writel %#x 0xdeadbeef'%(base5+2))
    clksel5_subword_segment=logfile.read_bytes()[before:].decode(errors='replace')
    need(re.search(r'result=(?:[1-9][0-9]*|-[1-9][0-9]*)',clksel5_subword_segment) is not None,'CLKSEL5 sub-word access was not rejected')
    before=logfile.stat().st_size
    clksel5_neighbor_unmapped=cp.read(0xf1388260)
    need('CP_SCU' not in logfile.read_bytes()[before:].decode(errors='replace'),'CLKSEL5 leaked onto the neighboring group')
    clksel5_existing_groups_unchanged=cp.read(0xf1388220)==0x28 and cp.read(0xf1388230)==0x28
    # r90: independent port1-bit1 A state latch 0xf1388990 (#735/#736). Reset read and host state
    # injection are separate; neither 0 nor 0x08000000 is a normal/real hardware value.
    base_a=0xf1388990;mask_a=0x08000000
    pattern_a=re.compile(r'op=(read|write) offset=(0x[0-9a-f]+) value=(0x[0-9a-f]+) result=(-?[0-9]+)')
    def lines_a(start):
        text=logfile.read_bytes()[start:].decode(errors='replace')
        return ['op=%s offset=%s value=%s result=%s'%m.groups()
                for m in pattern_a.finditer(text) if 'word=bit1 ' in text[max(0,m.start()-120):m.start()]]
    ca=logfile.stat().st_size
    need(cp.read(base_a)==0,'SCU A model reset read is not zero')
    candidate_a=lines_a(ca);need(len(candidate_a)==1,'SCU A candidate transaction count differs')
    ga=logfile.stat().st_size
    injected_a=(0x08000000,1,0xffffffff,0xdeadbeef,0)
    for value in injected_a:
        cp.write(base_a,value);need(cp.read(base_a)==value,'SCU A host-injected readback differs at '+hex(value))
    generic_a=lines_a(ga);need(len(generic_a)==10,'SCU A generic transaction count differs')
    # A and CLKSEL5 are independent storage. Restore the old latch so the later SCU checks are unchanged.
    ia=logfile.stat().st_size;old_clksel5=cp.read(base5)
    cp.write(base_a,mask_a);need(cp.read(base5)==old_clksel5,'SCU A write aliased CLKSEL5')
    cp.write(base5,0x12345678);need(cp.read(base_a)==mask_a,'CLKSEL5 write aliased SCU A')
    cp.write(base5,old_clksel5);need(cp.read(base_a)==mask_a,'CLKSEL5 restore aliased SCU A')
    cp.write(base_a,0)
    isolation_a=lines_a(ia);need(len(isolation_a)==4,'SCU A isolation transaction count differs')
    # B, bit5 A/B, neighbours, unaligned and subword accesses stay rejected; there is no device log.
    before=logfile.stat().st_size
    a_unaligned_value=cp.read(base_a+1)
    cp.qtest('writeb %#x 0xff'%base_a);cp.qtest('writew %#x 0xffff'%base_a);cp.qtest('writel %#x 0xdeadbeef'%(base_a+2))
    need('CP_SCU_STATE_A' not in logfile.read_bytes()[before:].decode(errors='replace'),'SCU A unaligned/subword access reached the device')
    before=logfile.stat().st_size
    # r91: 0xf13889c0 is now the bit5 A window, so it leaves the rejection list (4 remain: two neighbours, B1, B5).
    scu_state_outside=[cp.read(base_a-4),cp.read(base_a+4),cp.read(0xf1388ae0),cp.read(0xf1388b10)]
    need('CP_SCU_STATE_A' not in logfile.read_bytes()[before:].decode(errors='replace'),'SCU A leaked onto B/neighbors')
    # Static host-only truth-table self-check (#735/#736), not guest execution or an MMIO read of B.
    def state_truth(a_value,b_value):
        if (a_value & mask_a) == 0:
            return -1,False
        return (1 if b_value else 0),True
    a_zero_result,a_zero_b_read=state_truth(0,None)
    a_one_b_zero_result,a_one_b_zero_read=state_truth(mask_a,0)
    a_one_b_one_result,a_one_b_one_read=state_truth(mask_a,1)
    need((a_zero_result,a_zero_b_read,a_one_b_zero_result,a_one_b_zero_read,a_one_b_one_result,a_one_b_one_read)==(-1,False,0,True,1,True),
         'SCU A/B host static truth table differs')
    # r91: independent port1-bit5 A state latch 0xf13889c0 (#735/#736: id10/off0x80/status bit1). Reset read and
    # host injection are separate; neither 0 nor 2 is a normal/real hardware value. Bit1 A stays untouched.
    base_5=0xf1388990+0x30;mask_5=0x00000002
    pattern_5=re.compile(r'op=(read|write) offset=(0x[0-9a-f]+) value=(0x[0-9a-f]+) result=(-?[0-9]+)')
    def lines_5(start):
        text=logfile.read_bytes()[start:].decode(errors='replace')
        return ['op=%s offset=%s value=%s result=%s'%m.groups()
                for m in pattern_5.finditer(text) if 'word=bit5 ' in text[max(0,m.start()-120):m.start()]]
    bit1_before=cp.read(base_a)
    c5a=logfile.stat().st_size
    need(cp.read(base_5)==0,'SCU bit5 A model reset read is not zero')
    candidate_5=lines_5(c5a);need(len(candidate_5)==1,'SCU bit5 A candidate transaction count differs')
    need(cp.read(base_a)==bit1_before,'bit5 A reset read aliased bit1 A')
    g5a=logfile.stat().st_size
    injected_5=(0x00000002,1,0xffffffff,0xdeadbeef,0)
    for value in injected_5:
        cp.write(base_5,value);need(cp.read(base_5)==value,'SCU bit5 A host-injected readback differs at '+hex(value))
    generic_5=lines_5(g5a);need(len(generic_5)==10,'SCU bit5 A generic transaction count differs')
    # bit5 and bit1 are independent storage; writing one never changes the other.
    i5a=logfile.stat().st_size
    cp.write(base_5,mask_5);need(cp.read(base_a)==bit1_before,'bit5 A write aliased bit1 A')
    cp.write(base_a,mask_a);need(cp.read(base_5)==mask_5,'bit1 A write aliased bit5 A')
    cp.write(base_a,0);need(cp.read(base_5)==mask_5 and cp.read(base_a)==0,'bit1/bit5 A isolation readback differs')
    cp.write(base_5,0);need(cp.read(base_5)==0 and cp.read(base_a)==0,'SCU A final reset-state readback differs')
    isolation_5=lines_5(i5a);need(len(isolation_5)==5,'SCU bit5 A isolation transaction count differs')
    before=logfile.stat().st_size
    a5_unaligned_value=cp.read(base_5+1)
    cp.qtest('writeb %#x 0xff'%base_5);cp.qtest('writew %#x 0xffff'%base_5);cp.qtest('writel %#x 0xdeadbeef'%(base_5+2))
    need('CP_SCU_STATE_A' not in logfile.read_bytes()[before:].decode(errors='replace'),'SCU bit5 A unaligned/subword access reached the device')
    need(cp.read(base_5)==0 and cp.read(base_a)==0,'SCU A latch changed by bit5 unaligned/sub-word access')
    # Static host-only truth table for bit5 (same helper; mask 2), not guest execution or an MMIO read of B5.
    def state_truth_5(a_value,b_value):
        if (a_value & mask_5) == 0:
            return -1,False
        return (1 if b_value else 0),True
    b5_zero_result,b5_zero_b_read=state_truth_5(0,None)
    b5_one_b_zero_result,b5_one_b_zero_read=state_truth_5(mask_5,0)
    b5_one_b_one_result,b5_one_b_one_read=state_truth_5(mask_5,1)
    need((b5_zero_result,b5_zero_b_read,b5_one_b_zero_result,b5_one_b_zero_read,b5_one_b_one_result,b5_one_b_one_read)==(-1,False,0,True,1,True),
         'SCU bit5 A/B host static truth table differs')
    cp.write(0xf1388220,0)
    cp.write(0xf1388078,0x400000)
    need(cp.read(0xf1388078)==0,'Original SCU clock7 CLR/readback was not consumed')
    cp.write(0xf1388070,0x10);cp.write(0xf1388074,0x20)
    need(cp.read(0xf1388074)==0x30,'SCU clock7 SET readback differs')
    cp.write(0xf1388078,0x10)
    need(cp.read(0xf1388078)==0x20,'SCU clock7 CLR readback differs')
    need(cp.read(0xf1388070)==0x20,'SCU clock7 SET/CLR do not share the DATA latch')
    clock6_set_read=rejected(cp,0xf1388064,'CP_SCU')
    clock6_clr_read=rejected(cp,0xf1388068,'CP_SCU')
    clock8_set_read=rejected(cp,0xf1388084,'CP_SCU')
    clock8_clr_read=rejected(cp,0xf1388088,'CP_SCU')
    unknown_sub7=rejected(cp,0xf138807c,'CP_SCU')
    cp.write(0xf1388070,0x80000001);cp.write(0xf1388074,0x10);cp.write(0xf1388078,1)
    need(cp.read(0xf1388070)==0x80000010,'SCU truncated full32bit latch');cp.write(0xf1388070,0)
    rows=[]
    for bank in range(5):
        base=0xf1012000+bank*0x1000;clock=1<<(18+bank);reset=1<<(24+bank);number=429+bank
        cp.write(0xf1388054,clock)
        need(cp.read(base+0xfc)==0x44570140,'Upstream I2C component type differs')
        setup_irq(cp,number)
        cp.write(base+0x30,0);cp.write(base,0x65);cp.write(base+4,0x50)
        cp.write(base+0x6c,1);need(cp.read(base+0x9c)&1,'I2C enable not consumed')
        cp.write(base+0x30,1<<6);cp.write(base+0x10,0xab)
        need(cp.read(base+0x34)&(1<<6) and cp.read(base+0x80),'Empty I2C bus did not return actual NACK/abort')
        need(irq(cp,number),'I2C abort did not reach its real IRQ')
        cp.read(base+0x54);need(not irq(cp,number),'I2C actual clear did not release IRQ')
        cp.write(base+0x6c,0);need(cp.read(base+0x9c)==0,'I2C disable status remained enabled')
        cp.write(base+0x6c,1);cp.write(0xf1388354,reset)
        held=rejected(cp,base+0x9c,'CP_SCU');cp.write(0xf1388358,reset)
        need(cp.read(base+0x9c)==0,'I2C reset did not clear actual engine')
        cp.write(0xf1388058,clock);gated=rejected(cp,base+0xfc,'CP_SCU')
        cp.write(0xf1388054,clock)
        rows.append(dict(bank=bank,intid=number,nack=True,reset_rejection=held,clock_rejection=gated))
    dfs_transactions(cp)
    return dict(full_32bit_latch=True,original_clock0_set_zero_consumed=True,
                original_clock0_clr_zero_readback_consumed=True,
                clock0_data_set_clr_readback=True,
                clock1_set_read_rejected=clock1_set_read,
                clock1_clr_read_rejected=clock1_clr_read,
                clock0_unknown_sub_rejected=unknown_sub0,
                clock21_data_set_clr_readback=True,
                clock21_unknown_sub_rejected=unknown_sub21,
                pll_family=pll,
                pll3_full_word_readback=True,
                pll3_unaligned_rejected=pll3_unaligned,
                pll4_full_word_readback=True,
                pll3_pll4_independent=True,
                pll4_unaligned_rejected=pll4_unaligned,
                pll5_unknown_rejected=pll5_unknown,
                original_pll_word9_write_readback_consumed=True,
                pll_word9_plain_storage=True,
                pll_word9_unaligned_rejected=pll_word9_unaligned,
                pll_word9_lower_neighbor_unmapped=pll_word9_lower_neighbor,
                pll_word9_upper_neighbor_unmapped=pll_word9_upper_neighbor,
                original_clock32_set_readback_consumed=True,
                clock32_unknown_sub_rejected=unknown_sub32,
                original_clock35_set_zero_readback_consumed=True,
                original_clock35_clr_zero_readback_consumed=True,
                clock35_unknown_sub_rejected=unknown_sub,
                original_clock34_set_zero_readback_consumed=True,
                original_clock34_clr_readback_consumed=True,
                clock34_data_set_clr_readback=True,
                clock34_unknown_sub_rejected=unknown_sub34,
                clock34_unaligned_rejected=clock34_unaligned,
                clock33_unmapped=clock33_unmapped,
                clock35_unchanged_next_to_clock34=True,
                clksel5=dict(candidate=dict(path='r85b CLKSEL5 CLR=3; static SET=1 and selector6 CLR=0xc/SET=4',fresh_actual=False,transactions=candidate5),
                             generic=dict(claims_original_values=False,transactions=generic5),
                             data_read_write=True,set_clr_read_rejected=True,set_read_rejected=clksel5_set_read,clr_read_rejected=clksel5_clr_read,
                             unknown_sub_rejected=clksel5_unknown_sub,unaligned_rejected=clksel5_unaligned,subword_rejected=True,
                             neighbor_unmapped=clksel5_neighbor_unmapped,existing_groups_unchanged=clksel5_existing_groups_unchanged,
                             physical_reset_known=False,side_effects=False,ready_or_ack=False,irq=False,clock_reset=False,
                             dmmcfg_side_effect=False,physical_compatible=False),
                scu_state_a=dict(device='a7c2-cp-scu-state-a',address=hex(base_a),bytes=4,model_reset=0,physical_reset_known=False,
                                 descriptor_offset=0x50,status_bit=27,status_mask=mask_a,conditional_b='0xf1388ae0',
                                 candidate=dict(path='model reset read 0 only',fresh_actual=False,transactions=candidate_a,normal_value_claimed=False),
                                 generic=dict(path='host-only synthetic state injection/readback',fresh_actual=False,claims_original_values=False,
                                              injected_values=[hex(v) for v in injected_a],transactions=generic_a,normal_value_claimed=False),
                                 clksel5_isolation=dict(transactions=isolation_a,old_clksel5_restored=True),
                                 static_truth_table=dict(host_only=True,guest_execution=False,mmio_transactions=False,
                                                         a_zero=dict(wrapper_result=a_zero_result,b_read=a_zero_b_read),
                                                         a_one_b_zero=dict(result=a_one_b_zero_result,b_read=a_one_b_zero_read),
                                                         a_one_b_one=dict(result=a_one_b_one_result,b_read=a_one_b_one_read)),
                                 unaligned_rejected=dict(address=hex(base_a+1),value=a_unaligned_value,device_log=False),
                                 subword_rejected=True,outside_rejected=scu_state_outside,b_rejected=True,bit5_a_mapped=True,
                                 bit5=dict(address=hex(base_5),bytes=4,model_reset=0,physical_reset_known=False,
                                           descriptor_offset=0x80,status_bit=1,status_mask=mask_5,conditional_b='0xf1388b10',
                                           candidate=dict(path='model reset read 0 only',fresh_actual=False,transactions=candidate_5,normal_value_claimed=False),
                                           generic=dict(path='host-only synthetic state injection/readback',fresh_actual=False,claims_original_values=False,
                                                        injected_values=[hex(v) for v in injected_5],transactions=generic_5,normal_value_claimed=False),
                                           bit1_isolation=dict(transactions=isolation_5,bit1_unchanged_by_reset_read=True),
                                           static_truth_table=dict(host_only=True,guest_execution=False,mmio_transactions=False,
                                                                   a_zero=dict(wrapper_result=b5_zero_result,b_read=b5_zero_b_read),
                                                                   a_one_b_zero=dict(result=b5_one_b_zero_result,b_read=b5_one_b_zero_read),
                                                                   a_one_b_one=dict(result=b5_one_b_one_result,b_read=b5_one_b_one_read)),
                                           unaligned_rejected=dict(address=hex(base_5+1),value=a5_unaligned_value,device_log=False),
                                           subword_rejected=True,b_rejected=True,read_returns_latch=True,side_effects=False,
                                           ready_or_ack=False,irq=False,clock=False,reset=False,dmmcfg_side_effect=False,physical_compatible=False),
                                 read_returns_latch=True,side_effects=False,ready_or_ack=False,irq=False,clock=False,reset=False,
                                 dmmcfg_side_effect=False,physical_compatible=False),
                original_clock7_clr_zero_readback_consumed=True,
                clock7_data_set_clr_readback=True,
                clock6_set_read_rejected=clock6_set_read,
                clock6_clr_read_rejected=clock6_clr_read,
                clock8_set_read_rejected=clock8_set_read,
                clock8_clr_read_rejected=clock8_clr_read,
                clock7_unknown_sub_rejected=unknown_sub7,
                banks=rows,forced_slave_ack=False,
                cp_dfs_sync_and_async_virtual=True,cp_dfs_physical_compatible=False)


def tpu_watchdog(cp):
    cp.write(0xf13883a0,1);cp.write(0xf1052004,0xff);cp.write(0xf1052000,1)
    need(cp.read(0xf1052000)==1,'Original watchdog did not enable')
    before=cp.read(0xf1052008);rows=[]
    for bank in range(6):
        base=0xf100b000+bank*0x1000;bit=1<<(20+bank)
        cp.write(0xf1388044,1<<bank)
        cp.qtest(f'writew {base+0x18:#x} {0x200+bank:#x}')
        need(cp.read(base+0x18)==0x200+bank,'TPU configuration not stored')
        cp.write(0xf1388344,bit);held=rejected(cp,base+0x18,'CP_TPU')
        need(cp.read(0xf1052000)==1 and cp.read(0xf1052004)==0xff,'TPU reset changed watchdog registers')
        cp.write(0xf1388348,bit);need(cp.read(base+0x18)==0,'TPU reset did not clear own configuration')
        cp.qtest('clock_step 1000000')
        rows.append(dict(bank=bank,reset_rejection=held))
    after=cp.read(0xf1052008)
    need(0<after<before,'TPU reset stopped or reset the original watchdog counter')
    cp.qtest('writew 0xf100b02c 0x1');runtime=rejected(cp,0xf100b010,'CP_TPU')
    cp.write(0xf1388344,1<<18)
    need(cp.read(0xf1052000)==0 and cp.read(0xf1052004)==0,'Original WDT reset bit18 was not delegated')
    cp.write(0xf1388348,1<<18);need(cp.read(0xf13883a0)==1,'WDT_MISC original state was shadowed')
    return dict(tpu=rows,watchdog_count_before=before,watchdog_count_after=after,
                watchdog_semantics_preserved=True,active_tpu_status_rejected=runtime,tpu_runtime_supported=False)


def pl080(cp):
    rows=[]
    for controller in range(2):
        base=0xf1058000+controller*0x1000
        cp.write(base+0x30,1);cp.write(base+0x34,0)
        for channel in range(8):
            source=0x40000+controller*0x4000+channel*0x100;destination=source+0x8000
            payload=bytes((i*17+controller*41+channel)&255 for i in range(64))
            blob(cp,source,payload);blob(cp,destination-16,b'\x9a'*96)
            number=378+controller*8+channel;setup_irq(cp,number)
            c=base+0x100+channel*0x20
            cp.write(c,source);cp.write(c+4,destination);cp.write(c+8,0)
            cp.write(c+12,16|(2<<18)|(2<<21)|(1<<26)|(1<<27)|(1<<31))
            cp.write(c+16,1|(1<<14)|(1<<15))
            need(bytes_at(cp,destination-16,96)==b'\x9a'*16+payload+b'\x9a'*16,'PL080 actual bytes/guard differ')
            need(cp.read(base+4)&(1<<channel) and irq(cp,number),'PL080 per-channel TC/IRQ missing')
            cp.write(base+8,1<<channel);need(not irq(cp,number),'PL080 real TC clear did not release channel IRQ')
            rows.append(dict(controller=controller,channel=channel,intid=number,sha256=hashlib.sha256(payload).hexdigest()))
    return dict(channels=rows,scu_reset_route_verified=False,peripheral_handshake_verified=False,bus_error_irq_verified=False)


def peer_low_alias(ap,cp):
    """r77 experimental candidate (physical=false): CP CPU-visible low window 0x09000000..0x10000000
    on the same peer backing as the eDMA PCI aliases. The proof uses the pair's own synthetic backing
    files: low write -> ap-ram.bin read (AP DDR view offset 15GiB + X) and ap-ram.bin write -> low read.
    The PCI-side aliases (0x400000000/0x800000000, eDMA container) are not CPU/qtest addressable; their
    identity with the low window (low X = peer offset X = PCI 0x800000000+X) is by construction and is
    asserted statically, not exercised here."""
    base,size=0x09000000,0x07000000;peer_offset=15*1024**3
    peer_file=cp.pair/'ap-ram.bin';local_file=cp.pair/'cp-ram.bin';oom_file=cp.pair/'cp-oom.bin'
    need(peer_file.is_file() and local_file.is_file() and oom_file.is_file(),'native pair backing files missing')
    def file_words(path,offset,count):
        with path.open('rb') as stream:
            stream.seek(offset);return list(struct.unpack('<%dI'%count,stream.read(4*count)))
    def file_put(path,offset,words):
        with path.open('r+b') as stream:
            stream.seek(offset);stream.write(struct.pack('<%dI'%len(words),*words));stream.flush();os.fsync(stream.fileno())
    rows=[]
    # 0x0ca21000..0x0cb22000 is the CP OOM region (priority 0) inside the window: probe the alias on both sides of it.
    points=[('window_start',base),('dmmcfg_base',0x09a08e00),('oom_edge_minus8',0x0ca20ff8),('oom_end',0x0cb22000),('window_end_minus8',base+size-8)]
    for name,address in points:
        pattern=[(0x5a000000|address)&0xffffffff,((0xa5000000|address)>>1)&0xffffffff]
        cp.write(address,pattern[0]);cp.write(address+4,pattern[1])
        need(file_words(peer_file,peer_offset+address,2)==pattern,'low alias write did not reach the peer backing at '+name)
        rows.append(dict(point=name,address=hex(address),low_write_peer_read=[hex(v) for v in pattern]))
    address=0x09a08f00;back=[0x13572468,0x86427531];file_put(peer_file,peer_offset+address,back)
    need([cp.read(address),cp.read(address+4)]==back,'peer backing write was not visible through the low alias')
    local_top=0x07fffff8;cp.write(local_top,0x11223344);cp.write(local_top+4,0x55667788)
    need(file_words(local_file,local_top,2)==[0x11223344,0x55667788] and file_words(peer_file,peer_offset+local_top,2)!=[0x11223344,0x55667788],
         'CP local RAM write leaked into the peer backing')
    gap=0x08fffff8;before=file_words(peer_file,peer_offset+gap,2);cp.write(gap,0x0badf00d);cp.write(gap+4,0x0badcafe)
    need(file_words(peer_file,peer_offset+gap,2)==before,'write in the unmapped gap below the window reached the peer')
    above=0x10000000;before=file_words(peer_file,peer_offset+above,2);cp.write(above+0x100000000,0xdeadbeef);cp.write(above+0x100000004,0xfeedface)
    need(file_words(peer_file,peer_offset+above,2)==before,'write above the window reached the peer')
    oom=0x0ca21000;had=[file_words(oom_file,0,1)[0],file_words(peer_file,peer_offset+oom,1)[0]];cp.write(oom,0x0cafebabe)
    need(file_words(oom_file,0,1)==[0x0cafebabe] and file_words(peer_file,peer_offset+oom,1)==[had[1]],
         'CP OOM region lost priority inside the low window')
    cp.write(oom,had[0])
    for _,address in points+[('peer_write',address)]:file_put(peer_file,peer_offset+address,[0,0])
    return dict(profile='experimental-native-cp-low-peer-alias-v1',window=[hex(base),hex(base+size)],
                peer_backing='ap-ram.bin AP DDR view (offset 15GiB): low X = peer offset X = PCI 0x800000000+X by construction',
                points=rows,peer_write_low_read=dict(address=hex(address),words=[hex(v) for v in back]),
                local_ram_top_untouched=hex(local_top),gap_below_unmapped=hex(gap),above_window_unmapped='0x100000000',
                oom_priority_kept=True,pci_side_high_alias_runtime_tested=False,physical_compatible=False,
                original_ap_consumption_verified=False,original_cp_consumption_verified=False)


def f493_config(cp):
    """r81 independent F493 0xec word: model reset=0, physical_reset_known=false; no side effects."""
    ec=0xf49300ec
    logfile=cp.out/(cp.side+'.stderr')
    pattern=re.compile(r'op=(read|write) offset=(0x[0-9a-f]+) value=(0x[0-9a-f]+) result=(-?[0-9]+)')
    def lines(start):
        return ['op=%s offset=%s value=%s result=%s'%m.groups()
                for m in pattern.finditer(logfile.read_bytes()[start:].decode(errors='replace'))]
    # Candidate: reset state plus the exact 7a7262 write-zero path (read-back is model storage only).
    s0=logfile.stat().st_size
    need(cp.read(ec)==0,'F493 model reset is not zero')
    cp.write(ec,0);need(cp.read(ec)==0,'F493 candidate write-zero read-back differs')
    candidate=lines(s0)
    need(candidate==['op=read offset=0x0 value=0x0 result=0','op=write offset=0x0 value=0x0 result=0',
                    'op=read offset=0x0 value=0x0 result=0'],'F493 candidate transactions differ: '+repr(candidate))
    # r82 candidates are separate from generic storage: e4=0 and the static e8=0x17 value.
    c4=logfile.stat().st_size
    need(cp.read(0xf49300e4)==0,'F493 e4 reset is not zero')
    cp.write(0xf49300e4,0);need(cp.read(0xf49300e4)==0,'F493 e4 write-zero read-back differs')
    candidate_e4=lines(c4)
    need(len(candidate_e4)==3,'F493 e4 candidate transaction count differs')
    c8=logfile.stat().st_size
    need(cp.read(0xf49300e8)==0,'F493 e8 reset is not zero')
    cp.write(0xf49300e8,0x17);need(cp.read(0xf49300e8)==0x17,'F493 e8 candidate 0x17 read-back differs')
    candidate_e8=lines(c8)
    need(len(candidate_e8)==3,'F493 e8 candidate transaction count differs')
    # Generic full-width storage for ec/e4/e8, including 1 then 0; no original hardware values are claimed.
    g0=logfile.stat().st_size
    for v in (0,1,0xffffffff,0xdeadbeef,1,0):
        cp.write(ec,v);need(cp.read(ec)==v,'F493 generic read-back differs at '+hex(v))
    generic=lines(g0)
    need(len(generic)==12,'F493 generic transaction count differs')
    g4=logfile.stat().st_size
    for v in (0,1,0xffffffff,0xdeadbeef,1,0):
        cp.write(0xf49300e4,v);need(cp.read(0xf49300e4)==v,'F493 e4 generic read-back differs at '+hex(v))
    generic_e4=lines(g4)
    need(len(generic_e4)==12,'F493 e4 generic transaction count differs')
    g8=logfile.stat().st_size
    for v in (0,1,0xffffffff,0xdeadbeef,1,0):
        cp.write(0xf49300e8,v);need(cp.read(0xf49300e8)==v,'F493 e8 generic read-back differs at '+hex(v))
    generic_e8=lines(g8)
    need(len(generic_e8)==12,'F493 e8 generic transaction count differs')
    # r83/r84: bank0/bank1 +0x100/+0xf8. Candidates remain separate from generic storage; bank2 is rejected.
    b100=0xf4830100;bf8=0xf48300f8
    c100=logfile.stat().st_size
    need(cp.read(b100)==0,'F493 bank0 +0x100 reset is not zero')
    cp.write(b100,0);need(cp.read(b100)==0,'F493 bank0 +0x100 write-zero read-back differs')
    candidate_bank0_100=lines(c100)
    need(len(candidate_bank0_100)==3,'F493 bank0 +0x100 candidate transaction count differs')
    cf8=logfile.stat().st_size
    need(cp.read(bf8)==0,'F493 bank0 +0xf8 reset is not zero')
    cp.write(bf8,0x3ff);need(cp.read(bf8)==0x3ff,'F493 bank0 +0xf8 candidate read-back differs')
    candidate_bank0_f8=lines(cf8)
    need(len(candidate_bank0_f8)==3,'F493 bank0 +0xf8 candidate transaction count differs')
    g100=logfile.stat().st_size
    for v in (0,1,0xffffffff,0xdeadbeef,1,0):
        cp.write(b100,v);need(cp.read(b100)==v,'F493 bank0 +0x100 generic read-back differs at '+hex(v))
    generic_bank0_100=lines(g100)
    need(len(generic_bank0_100)==12,'F493 bank0 +0x100 generic transaction count differs')
    gf8=logfile.stat().st_size
    for v in (0,1,0xffffffff,0xdeadbeef,1,0):
        cp.write(bf8,v);need(cp.read(bf8)==v,'F493 bank0 +0xf8 generic read-back differs at '+hex(v))
    generic_bank0_f8=lines(gf8)
    need(len(generic_bank0_f8)==12,'F493 bank0 +0xf8 generic transaction count differs')
    b1_100=0xf4840100;b1_f8=0xf48400f8
    c1_100=logfile.stat().st_size
    need(cp.read(b1_100)==0,'F493 bank1 +0x100 reset is not zero')
    cp.write(b1_100,0);need(cp.read(b1_100)==0,'F493 bank1 +0x100 write-zero read-back differs')
    candidate_bank1_100=lines(c1_100)
    need(len(candidate_bank1_100)==3,'F493 bank1 +0x100 candidate transaction count differs')
    c1_f8=logfile.stat().st_size
    need(cp.read(b1_f8)==0,'F493 bank1 +0xf8 reset is not zero')
    cp.write(b1_f8,0x3ff);need(cp.read(b1_f8)==0x3ff,'F493 bank1 +0xf8 candidate read-back differs')
    candidate_bank1_f8=lines(c1_f8)
    need(len(candidate_bank1_f8)==3,'F493 bank1 +0xf8 candidate transaction count differs')
    g1_100=logfile.stat().st_size
    for v in (0,1,0xffffffff,0xdeadbeef,1,0):
        cp.write(b1_100,v);need(cp.read(b1_100)==v,'F493 bank1 +0x100 generic read-back differs at '+hex(v))
    generic_bank1_100=lines(g1_100)
    need(len(generic_bank1_100)==12,'F493 bank1 +0x100 generic transaction count differs')
    g1_f8=logfile.stat().st_size
    for v in (0,1,0xffffffff,0xdeadbeef,1,0):
        cp.write(b1_f8,v);need(cp.read(b1_f8)==v,'F493 bank1 +0xf8 generic read-back differs at '+hex(v))
    generic_bank1_f8=lines(g1_f8)
    need(len(generic_bank1_f8)==12,'F493 bank1 +0xf8 generic transaction count differs')
    # Bank0 must not be changed by bank1 generic storage.
    need(cp.read(b100)==0 and cp.read(bf8)==0,'F493 bank0 changed by bank1 generic storage')
    bank0_isolation=dict(bank0_100=0,bank0_f8=0,verified_after_bank1_generic=True)
    b2_100=0xf4850100;b2_f8=0xf48500f8
    c2_100=logfile.stat().st_size
    need(cp.read(b2_100)==0,'F493 bank2 +0x100 reset is not zero')
    cp.write(b2_100,0);need(cp.read(b2_100)==0,'F493 bank2 +0x100 write-zero read-back differs')
    candidate_bank2_100=lines(c2_100)
    need(len(candidate_bank2_100)==3,'F493 bank2 +0x100 candidate transaction count differs')
    c2_f8=logfile.stat().st_size
    need(cp.read(b2_f8)==0,'F493 bank2 +0xf8 reset is not zero')
    cp.write(b2_f8,0x3ff);need(cp.read(b2_f8)==0x3ff,'F493 bank2 +0xf8 candidate read-back differs')
    candidate_bank2_f8=lines(c2_f8)
    need(len(candidate_bank2_f8)==3,'F493 bank2 +0xf8 candidate transaction count differs')
    g2_100=logfile.stat().st_size
    for v in (0,1,0xffffffff,0xdeadbeef,1,0):
        cp.write(b2_100,v);need(cp.read(b2_100)==v,'F493 bank2 +0x100 generic read-back differs at '+hex(v))
    generic_bank2_100=lines(g2_100)
    need(len(generic_bank2_100)==12,'F493 bank2 +0x100 generic transaction count differs')
    g2_f8=logfile.stat().st_size
    for v in (0,1,0xffffffff,0xdeadbeef,1,0):
        cp.write(b2_f8,v);need(cp.read(b2_f8)==v,'F493 bank2 +0xf8 generic read-back differs at '+hex(v))
    generic_bank2_f8=lines(g2_f8)
    need(len(generic_bank2_f8)==12,'F493 bank2 +0xf8 generic transaction count differs')
    # All three banks remain independent after bank2 generic storage.
    need(cp.read(b100)==0 and cp.read(bf8)==0 and cp.read(b1_100)==0 and cp.read(b1_f8)==0,
         'F493 bank0/bank1 changed by bank2 generic storage')
    three_bank_isolation=dict(bank0_100=0,bank0_f8=0,bank1_100=0,bank1_f8=0,verified_after_bank2_generic=True)
    # r106: bank0 B-channel7 high/low opaque last-write words. Candidate values are separate from generic storage;
    # +0x14c=0x12647a and +0x148=0x10 are not a timer/compare or an actual completion proof.
    high=0xf483014c;low=0xf4830148
    ch=logfile.stat().st_size
    need(cp.read(high)==0,'r106 high reset is not zero')
    cp.write(high,0x12647a);need(cp.read(high)==0x12647a,'r106 high candidate read-back differs')
    candidate_14c=lines(ch)
    need(len(candidate_14c)==3,'r106 high candidate transaction count differs')
    cl=logfile.stat().st_size
    need(cp.read(low)==0,'r106 low reset is not zero')
    cp.write(low,0x10);need(cp.read(low)==0x10,'r106 low candidate read-back differs')
    candidate_148=lines(cl)
    need(len(candidate_148)==3,'r106 low candidate transaction count differs')
    gh=logfile.stat().st_size
    for v in (0,1,0xffffffff,0xdeadbeef,1,0):
        cp.write(high,v);need(cp.read(high)==v,'r106 high generic read-back differs at '+hex(v))
    generic_14c=lines(gh)
    need(len(generic_14c)==12,'r106 high generic transaction count differs')
    gl=logfile.stat().st_size
    for v in (0,1,0xffffffff,0xdeadbeef,1,0):
        cp.write(low,v);need(cp.read(low)==v,'r106 low generic read-back differs at '+hex(v))
    generic_148=lines(gl)
    need(len(generic_148)==12,'r106 low generic transaction count differs')
    # Independence and reset of the two words (generic values end at zero; the high/low states are independent).
    cp.write(high,0x12345678);need(cp.read(low)==0,'r106 high write changed low word')
    cp.write(low,0x87654321);need(cp.read(high)==0x12345678,'r106 low write changed high word')
    cp.write(high,0);cp.write(low,0)
    need(cp.read(high)==0 and cp.read(low)==0,'r106 reset did not clear both words')
    r106_pair=dict(high_candidate='0x12647a',low_candidate='0x10',high_fresh_actual=False,low_fresh_actual=False,
                   independent=True,bank_stride=0x140,timer_compare=False,auto_clear=False,pending=False,irq=False,ready=False,
                   candidate_14c=candidate_14c,candidate_148=candidate_148,generic_14c=generic_14c,generic_148=generic_148)
    # Other neighbours/out-of-window or sub-word accesses must not reach the device.
    before=logfile.stat().st_size
    outside=[cp.read(ec+4),cp.read(ec+1),cp.read(ec+2),
             cp.read(0xf49300e0),cp.read(0xf49300f0),cp.read(0xf49300f4),
             cp.read(0xf4860100),cp.read(0xf48600f8)]  # bank2 is now valid; bank3 is outside
    cp.write(0xf49300e0,0xdeadbeef);cp.write(ec+4,0xdeadbeef)  # ec-4 is the valid e8 window, not an outside neighbour
    cp.write(0xf49300e0,1);cp.write(0xf49300f0,1);cp.write(0xf49300f4,1)
    cp.write(0xf4860100,0xdeadbeef);cp.write(0xf48600f8,0xdeadbeef)  # bank3 remains unmapped
    cp.qtest('writeb %#x 0xff'%b100);cp.qtest('writew %#x 0xffff'%b100);cp.qtest('writel %#x 0xdeadbeef'%(b100+2))
    cp.qtest('writeb %#x 0xff'%bf8);cp.qtest('writew %#x 0xffff'%bf8);cp.qtest('writel %#x 0xdeadbeef'%(bf8+2))
    cp.qtest('writeb %#x 0xff'%b1_100);cp.qtest('writew %#x 0xffff'%b1_100);cp.qtest('writel %#x 0xdeadbeef'%(b1_100+2))
    cp.qtest('writeb %#x 0xff'%b1_f8);cp.qtest('writew %#x 0xffff'%b1_f8);cp.qtest('writel %#x 0xdeadbeef'%(b1_f8+2))
    cp.qtest('writeb %#x 0xff'%b2_100);cp.qtest('writew %#x 0xffff'%b2_100);cp.qtest('writel %#x 0xdeadbeef'%(b2_100+2))
    cp.qtest('writeb %#x 0xff'%b2_f8);cp.qtest('writew %#x 0xffff'%b2_f8);cp.qtest('writel %#x 0xdeadbeef'%(b2_f8+2))
    cp.qtest('writeb %#x 0xff'%ec);cp.qtest('writew %#x 0xffff'%ec)
    cp.qtest('writeb %#x 0xff'%(ec+1));cp.qtest('writew %#x 0xffff'%(ec+2));cp.qtest('writel %#x 0xdeadbeef'%(ec+2))
    after_reject=logfile.stat().st_size
    need(cp.read(ec)==0 and cp.read(0xf49300e4)==0 and cp.read(0xf49300e8)==0 and
         cp.read(b100)==0 and cp.read(bf8)==0 and cp.read(b1_100)==0 and cp.read(b1_f8)==0 and
         cp.read(b2_100)==0 and cp.read(b2_f8)==0,'F493 rejected access changed a stored word')
    # The final read-backs are valid evidence, not rejected accesses; exclude them from the rejection segment.
    rejected_segment=logfile.read_bytes()[before:after_reject].decode(errors='replace')
    need('CP_F493_CONFIG' not in rejected_segment,'F493 rejected access reached the independent device')
    # The qtest wire exposes data, not MemTxResult. Verify callbacks and reject read leakage separately.
    r115_a3=dict(words={},write_only=True,aligned_w32_only=True,prefix_bytes=7,mmio_readback_used=False,
                 memtx_status_observed=False,irq=False,status=False,ready_or_ack=False,fresh_actual=False,physical_compatible=False)
    shared_peers=dict(bank0_a3_select=('bank0_054',8),bank0_054=('bank0_a3_select',-8))
    def probe(word,base,op,delta,value=None):
        command=f'{op} {base+delta:#x}'+('' if value is None else f' {value:#x}')
        start=logfile.stat().st_size
        reply=cp.qtest(command)
        events=[line for line in logfile.read_bytes()[start:].decode(errors='replace').splitlines()
                if 'CP_F493_CONFIG' in line]
        current_accepted=op=='writel' and delta==0
        peer_word,peer_delta=shared_peers.get(word,(None,None))
        peer_accepted=op=='writel' and delta==peer_delta
        def expected_event(event_word):
            return (f'CP_F493_CONFIG profile=virtual-cp-f493-config-v1 word={event_word} op=write offset=0x0 '
                    f'value={value:#x} result=0 physical_reset_known=0 side_effects=0 physical_compatible=0')
        expected=([expected_event(word)] if current_accepted else [])+([expected_event(peer_word)] if peer_accepted else [])
        tx=dict(command=command,delta=delta,reply=reply,events=events,accepted=current_accepted)
        if peer_accepted:
            tx['shared_peer_word']=peer_word
        r115_a3['words'][word]['transactions'].append(tx)
        need(events==expected,'Unexpected or partial F493 callback: '+repr(tx))
        if op.startswith('read'):
            need(len(reply)==1 and re.fullmatch(r'0x0{1,16}',reply[0]),'Unexpected A3 read data: '+repr(tx))
    for word,base,actual,sentinel in (('bank2_a3_select',0xf485004c,0x14,0xa55a31c7),
                                     ('bank2_input20_config',0xf48500b0,1,0x5aa5ce38),
                                     ('bank0_a3_select',0xf483004c,0x15,0x1234abce),
                                     ('bank0_input21_config',0xf48300b4,1,0x7ee755aa),
                                     ('bank1_058',0xf4840058,0x1e,0x6a140058),
                                     ('bank1_0d8',0xf48400d8,1,0x6a1500d8),
                                     ('bank0_054',0xf4830054,0x1d,0x6a150054)):
        r115_a3['words'][word]=dict(address=hex(base),actual=hex(actual),sentinel=hex(sentinel),transactions=[])
        probe(word,base,'writel',0,actual)
        # One qtest command per whole access, including every overlapping start and both neighbours.
        for delta in (-12,-8,*range(-7,4),4,8):
            for kind,value in (('b',0x96),('w',0x5eed),('l',sentinel),('q',0x123456788badf00d)):
                probe(word,base,'read'+kind,delta)
                probe(word,base,'write'+kind,delta,value)
    # r140: bank1 i=6 single write-only word; keep it separate from the r115 four-word evidence.
    r140_a6=r115_a3['words'].pop('bank1_058')
    # r150: second-family bank1 i=30 single write-only word; other TBH entries stay unmapped.
    r150_d8=r115_a3['words'].pop('bank1_0d8')
    # r155: first-family bank0 i=5 single write-only word; other TBH entries stay unmapped.
    r155_054=r115_a3['words'].pop('bank0_054')
    # r122: per-bank control/status last-written-intent test shim at +0x04/+0x08/+0x0c/+0x10/+0xf4/+0xfc.
    bank_events_start=logfile.stat().st_size
    bankctl_banks=(0xf4830000,0xf4840000,0xf4850000)
    bankctl_offsets=(0x04,0x08,0x0c,0x10,0xf4,0xfc)
    bank_rows=[]
    for bank,base in enumerate(bankctl_banks):
        for word,off in enumerate(bankctl_offsets):
            addr=base+off
            need(cp.read(addr)==0,'F493 bankctl reset is not zero at '+hex(addr))
            for v in (0x1,0xdeadbeef,0):
                cp.write(addr,v);need(cp.read(addr)==v,'F493 bankctl read-back differs at '+hex(addr))
            bank_rows.append(dict(bank=bank,offset=hex(off),address=hex(addr)))
    for base in bankctl_banks:
        cp.qtest('readb %#x'%(base+0x0c))
        cp.qtest('writeb %#x 0xff'%(base+0x0c))
    for base in bankctl_banks:
        need(cp.read(base+0x0c)==0,'F493 bankctl rejected shape changed state at '+hex(base+0x0c))
    bankctl_events=[line for line in logfile.read_bytes()[bank_events_start:].decode(errors='replace').splitlines()
                    if line.startswith('CP_F493_BANKCTL ')]
    need(len(bank_rows)==18 and len(bankctl_events)==135,'F493 bankctl callback count differs: '+str(len(bankctl_events)))
    need(sum(' op=reject-shape ' in line for line in bankctl_events)==6,'F493 bankctl rejection count differs')
    need(all('profile=virtual-cp-f493-bankctl-intent-v1' in line and 'readback_model=last-written-intent-test-shim' in line and
             'read_response_known=0' in line and 'physical_reset_known=0' in line and
             'irq_generated=0' in line and 'physical_compatible=0' in line for line in bankctl_events),
         'F493 bankctl evidence flags differ')
    bankctl_evidence=dict(profile='virtual-cp-f493-bankctl-intent-v1',addresses=[row['address'] for row in bank_rows],
                          windows=[[hex(addr),4] for addr in (base+off for base in bankctl_banks for off in bankctl_offsets)],
                          readback_model='last-written-intent-test-shim',read_response_known=False,
                          physical_reset_known=False,irq_generated=False,physical_compatible=False,
                          accepted_transactions=129,rejected_accesses=6,total_callbacks=135,
                          model_reset=0,rows=bank_rows)
    return dict(profile='virtual-cp-f493-config-v1',address=hex(ec),bytes=4,model_reset=0,physical_reset_known=False,
                candidate=dict(path='7a7262 write 0 completes',fresh_actual=False,transactions=candidate),
                candidate_e4=dict(path='7a7240 write 0 completes',fresh_actual=False,transactions=candidate_e4),
                candidate_e8=dict(path='7a724a write 0x17 (static candidate only)',fresh_actual=False,transactions=candidate_e8),
                generic=dict(claims_original_values=False,transactions=generic),
                generic_e4=dict(claims_original_values=False,transactions=generic_e4),
                generic_e8=dict(claims_original_values=False,transactions=generic_e8),
                candidate_bank0_100=dict(path='7a72e8 write 0 at bank0 +0x100',fresh_actual=False,transactions=candidate_bank0_100),
                candidate_bank0_f8=dict(path='7a72f0 write 0x3ff at bank0 +0xf8 (static candidate only)',fresh_actual=False,transactions=candidate_bank0_f8),
                generic_bank0_100=dict(claims_original_values=False,transactions=generic_bank0_100),
                generic_bank0_f8=dict(claims_original_values=False,transactions=generic_bank0_f8),
                candidate_bank1_100=dict(path='7a72e8 write 0 at bank1 +0x100',fresh_actual=False,transactions=candidate_bank1_100),
                candidate_bank1_f8=dict(path='7a72f0 write 0x3ff at bank1 +0xf8 (static candidate only)',fresh_actual=False,transactions=candidate_bank1_f8),
                generic_bank1_100=dict(claims_original_values=False,transactions=generic_bank1_100),
                generic_bank1_f8=dict(claims_original_values=False,transactions=generic_bank1_f8),
                bank0_isolation=bank0_isolation,
                candidate_bank2_100=dict(path='7a72e8 write 0 at bank2 +0x100',fresh_actual=False,transactions=candidate_bank2_100),
                candidate_bank2_f8=dict(path='7a72f0 write 0x3ff at bank2 +0xf8 (static candidate only)',fresh_actual=False,transactions=candidate_bank2_f8),
                generic_bank2_100=dict(claims_original_values=False,transactions=generic_bank2_100),
                generic_bank2_f8=dict(claims_original_values=False,transactions=generic_bank2_f8),
                three_bank_isolation=three_bank_isolation,
                r106_bch7_pair=r106_pair,r115_a3=r115_a3,r140_a6=r140_a6,r150_d8=r150_d8,r155_054=r155_054,
                descriptor_layout=dict(bytes_per_record=0x20,records_per_bank=10,bank_stride=0x140,
                                       bank0_first_ram=0x17a8868,bank1_first_ram=0x17a89a8,bank2_first_ram=0x17a8ae8,
                                       descriptor36_bytes=0x24,descriptor36_records_per_bank=8,descriptor36_bank_stride=0x120,
                                       descriptor36_bank0_first_ram=0x17a8508,descriptor36_bank1_first_ram=0x17a8628,descriptor36_bank2_first_ram=0x17a8748,
                                       registration_ids=[0x26,0x28,0x2a,0x25,0x27,0x29],registration_not_irq=True,ec1_static_candidate=True,
                                       note='static layout metadata only; ordinary CP RAM descriptors are not a device model'),
                outside_window=dict(values=outside,rejected_without_device_log=True,other_offsets_remain_rejected=True,bank3_rejected=True,bank1_mapped=True,bank2_mapped=True,bank3_mapped=False),
                subword_unaligned_rejected=True,side_effects=False,ready_or_ack=False,irq=False,clock=False,reset=False,
                dmmcfg_side_effect=False,physical_compatible=False,bank1_mapped=True,bank2_mapped=True,bank3_mapped=False,
                f493_bankctl=bankctl_evidence)


def gpio1_func(cp):
    """r87: one aligned 4-byte opaque latch at GPIO1_FUNC 0xf101e030; synthetic values only."""
    base=0xf101e030;dir_base=0xf101e000;inen_base=0xf101e020
    logfile=cp.out/(cp.side+'.stderr')
    pattern=re.compile(r'op=(read|write) offset=(0x[0-9a-f]+) value=(0x[0-9a-f]+) result=(-?[0-9]+)')
    def lines(start,word='func'):
        text=logfile.read_bytes()[start:].decode(errors='replace')
        return ['op=%s offset=%s value=%s result=%s'%m.groups()
                for m in pattern.finditer(text) if ('word='+word+' ') in text[max(0,m.start()-160):m.start()]]
    # r88: DIR candidate reset read 0 and generic synthetic write/read are separate; 0 is not a normal direction.
    cd=logfile.stat().st_size
    need(cp.read(dir_base)==0,'GPIO1_DIR model reset read is not zero')
    candidate_dir=lines(cd,'dir')
    need(len(candidate_dir)==1,'GPIO1_DIR candidate transaction count differs')
    gd=logfile.stat().st_size
    for v in (1,0xffffffff,0xdeadbeef,0):
        cp.write(dir_base,v);need(cp.read(dir_base)==v,'GPIO1_DIR generic readback differs at '+hex(v))
    generic_dir=lines(gd,'dir')
    need(len(generic_dir)==8,'GPIO1_DIR generic transaction count differs')
    # r89: INEN candidate reset read 0 and generic synthetic write/read are separate; 0 is not a normal enable value.
    ci=logfile.stat().st_size
    need(cp.read(inen_base)==0,'GPIO1_INEN model reset read is not zero')
    candidate_inen=lines(ci,'inen')
    need(len(candidate_inen)==1,'GPIO1_INEN candidate transaction count differs')
    gi=logfile.stat().st_size
    for v in (1,0xffffffff,0xdeadbeef,0):
        cp.write(inen_base,v);need(cp.read(inen_base)==v,'GPIO1_INEN generic readback differs at '+hex(v))
    generic_inen=lines(gi,'inen')
    need(len(generic_inen)==8,'GPIO1_INEN generic transaction count differs')
    # Candidate: reset read 0, then synthetic 0 and 2 writes/reads. These are model inputs only; the real FUNC
    # value and the bit-1 requirement are UNKNOWN, and neither 0 nor 2 is called a normal value.
    c0=logfile.stat().st_size
    need(cp.read(base)==0,'GPIO1_FUNC model reset read is not zero')
    for v in (0,2):
        cp.write(base,v);need(cp.read(base)==v,'GPIO1_FUNC candidate write/read differs at '+str(v))
    candidate=lines(c0)
    need(len(candidate)==5,'GPIO1_FUNC candidate transaction count differs')
    # Generic storage: full 32-bit words, still synthetic and not original hardware values.
    g0=logfile.stat().st_size
    for v in (0xffffffff,0xdeadbeef,0):
        cp.write(base,v);need(cp.read(base)==v,'GPIO1_FUNC generic readback differs at '+hex(v))
    generic=lines(g0)
    need(len(generic)==6,'GPIO1_FUNC generic transaction count differs')
    need(cp.read(base)==0,'GPIO1_FUNC final generic readback differs')
    # Unaligned/sub-word accesses inside the 4-byte region are refused before the model is called:
    # no CP_GPIO1_FUNC log line may appear and the latch must stay unchanged. This is a transport-level
    # rejection, so the device-marker based rejected() helper is intentionally not used here.
    before=logfile.stat().st_size
    unaligned_value=cp.read(base+1);subword_low_value=cp.read(base+2)
    cp.qtest('writeb %#x 0xff'%base);cp.qtest('writew %#x 0xffff'%base);cp.qtest('writel %#x 0xdeadbeef'%(base+2))
    cp.qtest('writeb %#x 0xff'%(base+1));cp.qtest('writew %#x 0xffff'%(base+2))
    cp.qtest('readb %#x'%base);cp.qtest('readw %#x'%(base+2))
    segment=logfile.read_bytes()[before:].decode(errors='replace')
    need('CP_GPIO1' not in segment,'GPIO1 unaligned/sub-word access reached the device')
    need(cp.read(base)==0 and cp.read(dir_base)==0,'GPIO1 latch changed by unaligned/sub-word access')
    unaligned=dict(address=hex(base+1),value=unaligned_value,device_log=False)
    subword_low=dict(address=hex(base+2),value=subword_low_value,device_log=False)
    # +0x34/+0x38 and other GPIO ports are unmapped: the access never reaches this device, so the
    # marker-based rejected() helper cannot apply. Record values and prove no device log appeared.
    before=logfile.stat().st_size
    lower_value=cp.read(0xf101e034);upper_value=cp.read(0xf101e038)
    lower=dict(address='0xf101e034',value=lower_value,device_log=False);upper=dict(address='0xf101e038',value=upper_value,device_log=False)
    before=logfile.stat().st_size
    # r89: INEN 0xf101e020 is now a mapped word, so it leaves the rejected list (7 remain: +4/+8/RDATA/+0x34/+0x38/WDATA/other port).
    other=[cp.read(0xf101e004),cp.read(0xf101e008),cp.read(0xf101e010),cp.read(0xf101e034),cp.read(0xf101e038),cp.read(0xf101e040),cp.read(0xf101e100)]
    need('CP_GPIO1' not in logfile.read_bytes()[before:].decode(errors='replace'),'GPIO1 window leaked onto RDATA/WDATA/other registers/ports')
    need(cp.read(base)==0 and cp.read(dir_base)==0,'GPIO1 latch changed during rejection checks')
    # DIR/FUNC isolation: writing one word never changes the other.
    cp.write(dir_base,0x5a5a5a5a);need(cp.read(base)==0,'DIR write aliased FUNC')
    cp.write(base,0xa5a5a5a5);need(cp.read(dir_base)==0x5a5a5a5a,'FUNC write aliased DIR')
    cp.write(base,0);cp.write(dir_base,0)
    need(cp.read(base)==0 and cp.read(dir_base)==0,'GPIO1 final reset-state readback differs')
    # r89: INEN is an independent third word; DIR/FUNC writes never alias INEN.
    cp.write(inen_base,0x5a5a5a5a)
    need(cp.read(dir_base)==0 and cp.read(base)==0,'INEN write aliased DIR/FUNC')
    cp.write(dir_base,0x11111111)
    need(cp.read(inen_base)==0x5a5a5a5a,'DIR write aliased INEN')
    cp.write(base,0xa5a5a5a5)
    need(cp.read(inen_base)==0x5a5a5a5a,'FUNC write aliased INEN')
    cp.write(inen_base,0)
    need(cp.read(dir_base)==0x11111111 and cp.read(base)==0xa5a5a5a5 and cp.read(inen_base)==0,
         'GPIO1 INEN final reset-state readback differs')
    return dict(profile='virtual-cp-gpio1-func-v1',address=hex(base),bytes=4,model_reset=0,physical_reset_known=False,
                candidate=dict(path='reset read 0; synthetic 0 and 2 write/read',fresh_actual=False,transactions=candidate,real_bit1_value='UNKNOWN',normal_value_claimed=False),
                generic=dict(claims_original_values=False,transactions=generic),
                unaligned_rejected=unaligned,subword_low_rejected=subword_low,subword_rejected=True,lower_neighbor_rejected=lower,upper_neighbor_rejected=upper,
                other_gpio_unmapped=other,pin_direction=False,function_switch=False,irq=False,ready=False,clock=False,reset=False,dmmcfg_side_effect=False,
                gpio18_state_copied=False,side_effects=False,physical_compatible=False,
                dir=dict(address=hex(dir_base),bytes=4,model_reset=0,physical_reset_known=False,
                         candidate=dict(path='reset read 0 (synthetic model input)',fresh_actual=False,transactions=candidate_dir,real_direction='UNKNOWN',normal_value_claimed=False),
                         generic=dict(claims_original_values=False,transactions=generic_dir),
                         rdata_wdata_rejected=True,set_clr_companions_rejected=True,func_isolated=True,pin_direction=False,irq=False,ready=False,
                         clock=False,reset=False,dmmcfg_side_effect=False,gpio18_state_copied=False,side_effects=False,physical_compatible=False),
                inen=dict(address=hex(inen_base),bytes=4,model_reset=0,physical_reset_known=False,
                          candidate=dict(path='reset read 0 (synthetic model input)',fresh_actual=False,transactions=candidate_inen,real_input_enable='UNKNOWN',normal_value_claimed=False),
                          generic=dict(claims_original_values=False,transactions=generic_inen),
                          rdata_wdata_rejected=True,set_clr_companions_rejected=True,dir_func_isolated=True,pin_direction=False,irq=False,ready=False,
                          clock=False,reset=False,dmmcfg_side_effect=False,gpio18_state_copied=False,side_effects=False,physical_compatible=False))


def srst_misc_clr(cp):
    """r92: write-only SRST_MISC CLR 0xf1388368; no MMIO read-back is used to prove a value."""
    base=0xf1388368
    logfile=cp.out/(cp.side+'.stderr')
    pattern=re.compile(r'op=(read|write) offset=(0x[0-9a-f]+) value=(0x[0-9a-f]+) result=(-?[0-9]+)')
    def lines(start):
        text=logfile.read_bytes()[start:].decode(errors='replace')
        return ['op=%s offset=%s value=%s result=%s'%m.groups()
                for m in pattern.finditer(text) if 'CP_SRST_MISC_CLR ' in text[max(0,m.start()-140):m.start()]]
    # Candidate and generic host write transactions are separate; no read-back follows either group.
    c0=logfile.stat().st_size
    cp.write(base,0x00100000)
    candidate=lines(c0)
    need(len(candidate)==1 and candidate[0].startswith('op=write ') and candidate[0].endswith('result=0'),
         'SRST_MISC CLR candidate write transaction differs')
    g0=logfile.stat().st_size
    for value in (0,0xffffffff,0xdeadbeef):
        cp.write(base,value)
    generic=lines(g0)
    need(len(generic)==3 and all(x.startswith('op=write ') and x.endswith('result=0') for x in generic),
         'SRST_MISC CLR generic write transactions differ')
    # The only read issued here proves rejection, not a stored value or a physical reset state.
    r0=logfile.stat().st_size
    rejected_read_value=cp.read(base)
    read_rejections=lines(r0)
    need(len(read_rejections)==1 and read_rejections[0].startswith('op=read ') and not read_rejections[0].endswith('result=0'),
         'SRST_MISC CLR guest read was not rejected')
    # DATA/SET/+0x36c/LOGIC/SERIAL neighbours and unaligned/sub-word accesses are not this device.
    before=logfile.stat().st_size
    neighbor_values=[cp.read(0xf1388360),cp.read(0xf1388364),cp.read(0xf138836c),cp.read(0xf1388370),
                     cp.read(0xf1388374),cp.read(0xf1388378),cp.read(0xf1388358)]
    need('CP_SRST_MISC_CLR' not in logfile.read_bytes()[before:].decode(errors='replace'),
         'SRST_MISC CLR leaked onto DATA/SET/LOGIC/SERIAL')
    before=logfile.stat().st_size
    unaligned_value=cp.read(base+1)
    cp.qtest('writeb %#x 0xff'%base);cp.qtest('writew %#x 0xffff'%base);cp.qtest('writel %#x 0xdeadbeef'%(base+2))
    need('CP_SRST_MISC_CLR' not in logfile.read_bytes()[before:].decode(errors='replace'),
         'SRST_MISC CLR unaligned/sub-word access reached the device')
    return dict(device='a7c2-cp-srst-misc-clr',address=hex(base),bytes=4,write_only=True,physical_reset_known=False,
                candidate=dict(value='0x00100000',fresh_actual=False,normal_value_claimed=False,transactions=candidate),
                generic=dict(values=['0x0','0xffffffff','0xdeadbeef'],fresh_actual=False,claims_original_values=False,transactions=generic),
                guest_read_rejected=dict(value=rejected_read_value,transactions=read_rejections,mmio_readback_used=False),
                diagnostic_last_write='host core selftest only; never exposed as physical reset or guest read-back',
                bit20_static_adc0_only=True,dynamic_caller='UNKNOWN',bit20_cleared_claimed=False,adc_reset_claimed=False,
                neighbors_rejected=neighbor_values,unaligned_rejected=dict(address=hex(base+1),value=unaligned_value,device_log=False),
                subword_rejected=True,side_effects=False,ready_or_ack=False,irq=False,clock=False,reset=False,
                dmmcfg_side_effect=False,physical_compatible=False)


def adc_clkctl_bank(cp, bank, shift):
    """r103: one independent ADC CLKCTL page (bank selected by the caller); all RMW is host-only."""
    base00=0xf1040000+shift;base04=0xf1040004+shift;base08=0xf1040008+shift;base0c=0xf104000c+shift;base44=0xf1040044+shift;base48=0xf1040048+shift;base4c=0xf104004c+shift;base50=0xf1040050+shift
    logfile=cp.out/(cp.side+'.stderr')
    pattern=re.compile(r'op=(read|write) offset=(0x[0-9a-f]+) value=(0x[0-9a-f]+) result=(-?[0-9]+)')
    def lines(start,word):
        text=logfile.read_bytes()[start:].decode(errors='replace')
        return ['op=%s offset=%s value=%s result=%s'%m.groups()
                for line in text.splitlines() if line.startswith('CP_ADC_CLKCTL ') and ('bank=%d '%bank) in line and ('word=%s '%word) in line
                for m in pattern.finditer(line)]
    def half(address):
        # QEMU qtest 16-bit access is readw/writew (there is no readh/writeh command).
        reply=cp.qtest('readw %#x'%address)
        value=int(reply[0],16) if len(reply)==1 and re.fullmatch(r'0x[0-9a-fA-F]{1,16}',reply[0] or '') else None
        need(value is not None and value<=0xffff,'Malformed qtest readw response: '+repr(reply))
        return value
    def put(address,value):
        cp.qtest('writew %#x %#x'%(address,value))
    def rmw(base,word,mask,rows,expected):
        result=[]
        for start,low in rows:
            put(base,start)
            old=half(base)
            new=(old&(0xffff^mask))|(low&mask)
            put(base,new)
            back=half(base)
            need(back==new and (back&mask)==(low&mask) and (back&(0xffff^mask))==(start&(0xffff^mask)),
                 'ADC CLKCTL host RMW differs at '+hex(base))
            result.append(dict(start=hex(start),low=low,old=hex(old),written=hex(new),read_back=hex(back)))
        need([r['read_back'] for r in result]==expected,'ADC CLKCTL host RMW expected values differ at '+hex(base))
        return result
    # Independent candidate reset reads. Zero is only the model configuration reset, never a normal value.
    c48=logfile.stat().st_size
    need(half(base48)==0,'ADC CLKCTL 48 model reset read is not zero')
    candidate48=lines(c48,'48');need(len(candidate48)==1,'ADC CLKCTL 48 candidate transaction count differs')
    c4c=logfile.stat().st_size
    need(half(base4c)==0,'ADC CLKCTL 4c model reset read is not zero')
    candidate4c=lines(c4c,'4c');need(len(candidate4c)==1,'ADC CLKCTL 4c candidate transaction count differs')
    c44=logfile.stat().st_size
    need(half(base44)==0,'ADC CLKCTL 44 model reset read is not zero')
    candidate44=lines(c44,'44');need(len(candidate44)==1,'ADC CLKCTL 44 candidate transaction count differs')
    c0c=logfile.stat().st_size
    need(half(base0c)==0,'ADC CLKCTL 0c model reset read is not zero')
    candidate0c=lines(c0c,'0c');need(len(candidate0c)==1,'ADC CLKCTL 0c candidate transaction count differs')
    c50=logfile.stat().st_size
    need(half(base50)==0,'ADC CLKCTL 50 model reset read is not zero')
    candidate50=lines(c50,'50');need(len(candidate50)==1,'ADC CLKCTL 50 candidate transaction count differs')
    c00=logfile.stat().st_size
    need(half(base00)==0,'ADC CLKCTL 00 model reset read is not zero')
    candidate00=lines(c00,'00');need(len(candidate00)==1,'ADC CLKCTL 00 candidate transaction count differs')
    c04=logfile.stat().st_size
    need(half(base04)==0,'ADC CLKCTL 04 model reset read is not zero')
    candidate04=lines(c04,'04');need(len(candidate04)==1,'ADC CLKCTL 04 candidate transaction count differs')
    c08=logfile.stat().st_size
    need(half(base08)==0,'ADC CLKCTL 08 model reset read is not zero')
    candidate08=lines(c08,'08');need(len(candidate08)==1,'ADC CLKCTL 08 candidate transaction count differs')
    # Generic host write/read of complete 16-bit values, independently for each word.
    g48=logfile.stat().st_size
    for value in (0,2,7,0xffff,0x1234):
        put(base48,value);need(half(base48)==value,'ADC CLKCTL 48 generic readback differs at '+hex(value))
    generic48=lines(g48,'48');need(len(generic48)==10,'ADC CLKCTL 48 generic transaction count differs')
    g4c=logfile.stat().st_size
    for value in (0,2,7,0xffff,0x1234):
        put(base4c,value);need(half(base4c)==value,'ADC CLKCTL 4c generic readback differs at '+hex(value))
    generic4c=lines(g4c,'4c');need(len(generic4c)==10,'ADC CLKCTL 4c generic transaction count differs')
    g44=logfile.stat().st_size
    for value in (0,1,3,0xffff,0x1234):
        put(base44,value);need(half(base44)==value,'ADC CLKCTL 44 generic readback differs at '+hex(value))
    generic44=lines(g44,'44');need(len(generic44)==10,'ADC CLKCTL 44 generic transaction count differs')
    g0c=logfile.stat().st_size
    for value in (0,0x10,0x110,0xffff,0x1234):
        put(base0c,value);need(half(base0c)==value,'ADC CLKCTL 0c generic readback differs at '+hex(value))
    generic0c=lines(g0c,'0c');need(len(generic0c)==10,'ADC CLKCTL 0c generic transaction count differs')
    g50=logfile.stat().st_size
    for value in (0,2,7,0xffff,0x1234):
        put(base50,value);need(half(base50)==value,'ADC CLKCTL 50 generic readback differs at '+hex(value))
    generic50=lines(g50,'50');need(len(generic50)==10,'ADC CLKCTL 50 generic transaction count differs')
    g00=logfile.stat().st_size
    for value in (0,1,0xffff,0x1234,0x8000):
        put(base00,value);need(half(base00)==value,'ADC CLKCTL 00 generic readback differs at '+hex(value))
    generic00=lines(g00,'00');need(len(generic00)==10,'ADC CLKCTL 00 generic transaction count differs')
    g04=logfile.stat().st_size
    for value in (0,1,0xffff,0x1234,0x8000):
        put(base04,value);need(half(base04)==value,'ADC CLKCTL 04 generic readback differs at '+hex(value))
    generic04=lines(g04,'04');need(len(generic04)==10,'ADC CLKCTL 04 generic transaction count differs')
    g08=logfile.stat().st_size
    for value in (0,2,3,0xffff,0x1234):
        put(base08,value);need(half(base08)==value,'ADC CLKCTL 08 generic readback differs at '+hex(value))
    generic08=lines(g08,'08');need(len(generic08)==10,'ADC CLKCTL 08 generic transaction count differs')
    # bit0 is storage only: a bit0 write/read never proves conversion/power/ready (mixed-word guard).
    b0=logfile.stat().st_size
    put(base0c,1);bit0_value=half(base0c);need(bit0_value==1,'ADC CLKCTL 0c bit0 storage readback differs')
    bit0=lines(b0,'0c');need(len(bit0)==2,'ADC CLKCTL 0c bit0 storage transaction count differs')
    # Host-only RMW helpers mirror the CP low-3 and low-4 configuration sequences; they are not guest execution.
    m48=logfile.stat().st_size
    rows48=rmw(base48,'48',0x7,[(0x1234,2),(0xabcd,7),(0xffff,0),(0x0000,5),(0x8001,3)],
               ['0x1232','0xabcf','0xfff8','0x5','0x8003'])
    log48=lines(m48,'48');need(len(log48)==20,'ADC CLKCTL 48 RMW transaction count differs')
    m4c=logfile.stat().st_size
    rows4c=rmw(base4c,'4c',0xf,[(0x1234,2),(0xabcd,7),(0xffff,0),(0x0000,5),(0x8001,3)],
               ['0x1232','0xabc7','0xfff0','0x5','0x8003'])
    log4c=lines(m4c,'4c');need(len(log4c)==20,'ADC CLKCTL 4c RMW transaction count differs')
    m44=logfile.stat().st_size
    rows44=rmw(base44,'44',0x1,[(0x1234,1),(0xabcd,0),(0xffff,0),(0x0000,1),(0x8000,1)],
               ['0x1235','0xabcc','0xfffe','0x1','0x8001'])
    log44=lines(m44,'44');need(len(log44)==20,'ADC CLKCTL 44 RMW transaction count differs')
    m08=logfile.stat().st_size
    rows08=rmw(base08,'08',0x3,[(0x1234,2),(0xabcd,3),(0xffff,0),(0x0000,1),(0x8001,3)],
               ['0x1236','0xabcf','0xfffc','0x1','0x8003'])
    log08=lines(m08,'08');need(len(log08)==20,'ADC CLKCTL 08 RMW transaction count differs')
    # 0x04 OR-bit0 configuration: the CP does old|1, then reads bit0 back. Upper bits preserved.
    o04=logfile.stat().st_size
    rows04=[]
    for start in (0x0000,0xabcc,0xabcd,0x8000,0x1234):
        put(base04,start)
        old=half(base04)
        put(base04,old|1)
        back=half(base04)
        need(back==(old|1) and (back&1)==1 and (back&0xfffe)==(start&0xfffe),'ADC CLKCTL 04 OR-bit0 differs at '+hex(start))
        rows04.append(dict(start=hex(start),old=hex(old),written=hex(old|1),read_back=hex(back),bit0=1))
    need([r['read_back'] for r in rows04]==['0x1','0xabcd','0xabcd','0x8001','0x1235'],'ADC CLKCTL 04 OR-bit0 expected values differ')
    log04=lines(o04,'04');need(len(log04)==20,'ADC CLKCTL 04 OR-bit0 transaction count differs')
    m50=logfile.stat().st_size
    rows50=rmw(base50,'50',0x7,[(0x1234,2),(0xabcd,7),(0xffff,0),(0x0000,5),(0x8001,3)],
               ['0x1232','0xabcf','0xfff8','0x5','0x8003'])
    log50=lines(m50,'50');need(len(log50)==20,'ADC CLKCTL 50 RMW transaction count differs')
    # OR-bit4 configuration: the CP does old|0x10, then reads bit4 back. Upper bits preserved, bit4 ends set.
    o0c=logfile.stat().st_size
    rows0c=[]
    for start in (0x0000,0xabcc,0xabcd,0x8000,0x1234):
        put(base0c,start)
        old=half(base0c)
        put(base0c,old|0x10)
        back=half(base0c)
        need(back==(old|0x10) and (back&0x10)==0x10 and (back&0xffef)==(start&0xffef),'ADC CLKCTL 0c OR-bit4 differs at '+hex(start))
        rows0c.append(dict(start=hex(start),old=hex(old),written=hex(old|0x10),read_back=hex(back),bit4=1))
    need([r['read_back'] for r in rows0c]==['0x10','0xabdc','0xabdd','0x8010','0x1234'],'ADC CLKCTL 0c OR-bit4 expected values differ')
    log0c=lines(o0c,'0c');need(len(log0c)==20,'ADC CLKCTL 0c OR-bit4 transaction count differs')
    # Odd addresses, byte and neighbour/status/bank1 accesses are rejected without a device line.
    before=logfile.stat().st_size
    odd_value=cp.read(base48+1)
    cp.qtest('readb %#x'%base48);cp.qtest('readb %#x'%(base48+1));cp.qtest('writeb %#x 0xff'%base48)
    cp.qtest('readw %#x'%(base48+2));cp.qtest('writew %#x 0xffff'%(base48+2))
    cp.qtest('readw %#x'%(0x4a+shift));cp.qtest('writew %#x 0xffff'%(0x4a+shift))
    segment=logfile.read_bytes()[before:].decode(errors='replace')
    need('CP_ADC_CLKCTL' not in segment,'ADC CLKCTL odd/byte/neighbour-halfword access reached the device')
    before=logfile.stat().st_size
    # Do not use a 32-bit read at 0x4a for the rejection list: it spans 0x4a/0x4c and QEMU can split it.
    # The halfword probes above already reject 0x4a itself. Use only aligned 32-bit neighbours here.
    outside=[cp.read(0xf1040040+shift),cp.read(0xf104003c+shift),cp.read(0xf1040058+shift),cp.read(0xf104000c+shift),cp.read(0xf1040010+shift),cp.read(0xf1042048),cp.read(0xf1040054+shift)]
    need('CP_ADC_CLKCTL' not in logfile.read_bytes()[before:].decode(errors='replace'),'ADC CLKCTL leaked onto neighbours/bank1/status words')
    # valid.max_access_size = 4 presents the original 32-bit access to accepts, which rejects it whole.
    # There must be no successful device transaction and no partial state change; a qtest cannot split it now.
    before=logfile.stat().st_size
    cp.qtest('readl %#x'%base48);cp.qtest('writel %#x 0xffffffff'%base48)
    cp.qtest('readl %#x'%base4c);cp.qtest('writel %#x 0xffffffff'%base4c)
    cp.qtest('readl %#x'%base44);cp.qtest('writel %#x 0xffffffff'%base44)
    cp.qtest('readl %#x'%base0c);cp.qtest('writel %#x 0xffffffff'%base0c)
    cp.qtest('readl %#x'%base50);cp.qtest('writel %#x 0xffffffff'%base50)
    cp.qtest('readl %#x'%base00);cp.qtest('writel %#x 0xffffffff'%base00)
    cp.qtest('readl %#x'%base04);cp.qtest('writel %#x 0xffffffff'%base04)
    cp.qtest('readl %#x'%base08);cp.qtest('writel %#x 0xffffffff'%base08)
    wide_reject_log=lines(before,'48')+lines(before,'4c')+lines(before,'44')+lines(before,'0c')+lines(before,'50')+lines(before,'00')+lines(before,'04')+lines(before,'08')
    need(not wide_reject_log,'ADC CLKCTL 32-bit access produced a successful device transaction')
    need(half(base48)==0x8003 and half(base4c)==0x8003 and half(base44)==0x8001 and half(base0c)==0x1234 and half(base50)==0x8003 and half(base00)==0x8000 and half(base08)==0x8003 and half(base04)==0x1235,'ADC CLKCTL 32-bit probe changed state')
    after_wide=lines(before,'48')+lines(before,'4c')+lines(before,'44')+lines(before,'0c')+lines(before,'50')+lines(before,'00')+lines(before,'08')+lines(before,'04')
    need(len(after_wide)==8,'ADC CLKCTL post-rejection state read-back differs')
    # Final reset-state writes and reads for the three words.
    f0=logfile.stat().st_size
    put(base48,0);need(half(base48)==0,'ADC CLKCTL 48 final reset-state readback differs')
    put(base4c,0);need(half(base4c)==0,'ADC CLKCTL 4c final reset-state readback differs')
    put(base44,0);need(half(base44)==0,'ADC CLKCTL 44 final reset-state readback differs')
    put(base0c,0);need(half(base0c)==0,'ADC CLKCTL 0c final reset-state readback differs')
    put(base50,0);need(half(base50)==0,'ADC CLKCTL 50 final reset-state readback differs')
    put(base00,0);need(half(base00)==0,'ADC CLKCTL 00 final reset-state readback differs')
    put(base08,0);need(half(base08)==0,'ADC CLKCTL 08 final reset-state readback differs')
    put(base04,0);need(half(base04)==0,'ADC CLKCTL 04 final reset-state readback differs')
    final=lines(f0,'48')+lines(f0,'4c')+lines(f0,'44')+lines(f0,'0c')+lines(f0,'50')+lines(f0,'00')+lines(f0,'08')+lines(f0,'04');need(len(final)==16,'ADC CLKCTL final transaction count differs')
    return dict(device='a7c2-cp-adc-clkctl',bank=bank,bank_base=hex(0xf1040000+shift),address00=hex(base00),address04=hex(base04),address08=hex(base08),address0c=hex(base0c),address44=hex(base44),address48=hex(base48),address4c=hex(base4c),address50=hex(base50),bytes=2,access='aligned-halfword',
                model_reset=0,physical_reset_known=False,valid_max_access_size=4,impl_max_access_size=4,
                candidate04=dict(path='model reset read 0 only',fresh_actual=False,normal_value_claimed=False,transactions=candidate04),
                candidate08=dict(path='model reset read 0 only',fresh_actual=False,normal_value_claimed=False,transactions=candidate08),
                candidate00=dict(path='model reset read 0 only',fresh_actual=False,normal_value_claimed=False,transactions=candidate00),
                candidate50=dict(path='model reset read 0 only',fresh_actual=False,normal_value_claimed=False,transactions=candidate50),
                candidate0c=dict(path='model reset read 0 only',fresh_actual=False,normal_value_claimed=False,transactions=candidate0c),
                candidate44=dict(path='model reset read 0 only',fresh_actual=False,normal_value_claimed=False,transactions=candidate44),
                candidate48=dict(path='model reset read 0 only',fresh_actual=False,normal_value_claimed=False,transactions=candidate48),
                candidate4c=dict(path='model reset read 0 only',fresh_actual=False,normal_value_claimed=False,transactions=candidate4c),
                generic04=dict(values=['0x0','0x1','0xffff','0x1234','0x8000'],fresh_actual=False,claims_original_values=False,transactions=generic04),
                generic08=dict(values=['0x0','0x2','0x3','0xffff','0x1234'],fresh_actual=False,claims_original_values=False,transactions=generic08),
                generic00=dict(values=['0x0','0x1','0xffff','0x1234','0x8000'],fresh_actual=False,claims_original_values=False,transactions=generic00),
                generic50=dict(values=['0x0','0x2','0x7','0xffff','0x1234'],fresh_actual=False,claims_original_values=False,transactions=generic50),
                generic0c=dict(values=['0x0','0x10','0x110','0xffff','0x1234'],fresh_actual=False,claims_original_values=False,transactions=generic0c),
                generic44=dict(values=['0x0','0x1','0x3','0xffff','0x1234'],fresh_actual=False,claims_original_values=False,transactions=generic44),
                generic48=dict(values=['0x0','0x2','0x7','0xffff','0x1234'],fresh_actual=False,claims_original_values=False,transactions=generic48),
                generic4c=dict(values=['0x0','0x2','0x7','0xffff','0x1234'],fresh_actual=False,claims_original_values=False,transactions=generic4c),
                host_rmw_low3=dict(rule='(old & ~7) | (value & 7)',host_only=True,guest_execution=False,rows=rows48,transactions=log48),
                host_rmw_low4=dict(rule='(old & ~0xf) | (value & 0xf)',host_only=True,guest_execution=False,rows=rows4c,transactions=log4c),
                host_or_04_bit0=dict(rule='old | 1, then bit0 read back',host_only=True,guest_execution=False,rows=rows04,transactions=log04),
                host_rmw_08_low2=dict(rule='(old & ~3) | (value & 3)',host_only=True,guest_execution=False,rows=rows08,transactions=log08),
                host_or_bit4=dict(rule='old | 0x10, then bit4 read back',host_only=True,guest_execution=False,rows=rows0c,transactions=log0c),
                bit0_storage_only=dict(value=bit0_value,transactions=bit0,status_producer=False,conversion_or_ready_proven=False,
                                       note='0c bit0 write/read is storage only; bf536e reads this same halfword bit0 as a status consumer and the address-level device cannot distinguish it'),
                host_rmw_50_low3=dict(rule='(old & ~7) | (value & 7)',host_only=True,guest_execution=False,rows=rows50,transactions=log50),
                host_rmw_low1=dict(rule='(old & ~1) | (value & 1)',host_only=True,guest_execution=False,rows=rows44,transactions=log44),
                odd_rejected=dict(address=hex(base48+1),value=odd_value,device_log=False),byte_rejected=True,
                outside_rejected=outside,neighbors=[0xf104003c+shift,0xf1040040+shift,0xf104004a+shift,0xf1040050+shift,0xf1040054+shift],
                bank2_rejected=True,bank1_mapped=True,status_words_rejected=[0xf1040010+shift,0xf1040058+shift],independent_00_control_latch=True,mixed_word_status_guard=dict(bank=bank,address=hex(0xf104000c+shift),bit0_status_consumer_pc='0xbf5376',config_helper_pc='0xbf537e',status_model_unimplemented_required=True,bus_cannot_distinguish=True,real_bit0_producer='UNKNOWN'),
                word32_qtest_observable=True,word32_whole_access_rejected=True,partial_success=0,
                word32_rejection_probe=wide_reject_log,word32_state_after=after_wide,
                word32_note='valid.max_access_size=4 lets a whole 32-bit access reach accepts and be rejected before any device callback; no successful transaction and no partial write',
                ready_or_complete=False,clock_switch=False,conversion=False,sampling=False,irq=False,pcie=False,clock=False,reset=False,
                dmmcfg_side_effect=False,side_effects=False,physical_compatible=False)


def adc_clkctl(cp):
    """r103: two independent ADC CLKCTL pages; bank0/bank1 state is never shared, bank2 rejected."""
    bank0 = adc_clkctl_bank(cp, 0, 0)
    def put_abs(address, value):
        cp.qtest('writew %#x %#x' % (address, value))
    def half_abs(address):
        reply = cp.qtest('readw %#x' % address)
        value = int(reply[0], 16) if len(reply) == 1 and re.fullmatch(r'0x[0-9a-fA-F]{1,16}', reply[0] or '') else None
        need(value is not None and value <= 0xffff, 'Malformed bank-isolation readw response: ' + repr(reply))
        return value
    # bank0 marker is written before bank1's sequence, but bank1's candidate reset reads must stay zero.
    put_abs(0xf1040048, 0x1234)
    need(half_abs(0xf1040048) == 0x1234, 'bank0 marker write/read differs')
    bank1 = adc_clkctl_bank(cp, 1, 0x1000)
    put_abs(0xf1041048, 0x5678)
    need(half_abs(0xf1041048) == 0x5678, 'bank1 marker write/read differs')
    after = half_abs(0xf1040048)
    need(after == 0x1234, 'bank1 qtest changed bank0 state')
    need(cp.read(0xf1042048) == 0, 'bank2 unexpectedly mapped')
    return dict(**bank0, bank1=bank1,
                isolation=dict(bank0_marker='0x1234', bank1_marker='0x5678', bank0_after='0x1234',
                               bank0_unchanged=True, independent_state=True, bank2_rejected=True,
                               log_decomposition='254 per page + 5 isolation accesses = 513'))


def pl330(cp):
    helper=runpy.run_path(str(HERE.parents[1]/'report/virtual-dma330/sony-pl330/test_hardware.py'))
    rows=[]
    for controller in range(2):
        base=0xf1056000+controller*0x1000;source=0x60000+controller*0x4000;destination=source+0x1000;code=source+0x2000
        payload=bytes((i*29+controller*71)&255 for i in range(256))
        for event in range(8):
            number=312+controller*33+event;setup_irq(cp,number)
            blob(cp,source,payload);blob(cp,destination-16,b'\xa5'*128);blob(cp,destination+112,b'\xa5'*128);blob(cp,destination+240,b'\xa5'*32)
            blob(cp,code,helper['microcode'](source,destination,event))
            cp.write(base+0x20,1<<event);cp.write(base+0xd08,0xa0<<16);cp.write(base+0xd0c,code);cp.write(base+0xd04,0)
            for _ in range(100):
                cp.qtest('clock_step 10000')
                if cp.read(base+0x28)&(1<<event) and cp.read(base+0x100)&15==0:break
            need(cp.read(base+0x100)&15==0 and cp.read(base+0x34)&1==0 and cp.read(base+0x40)==0 and cp.read(base+0x38)==0,
                 'PL330 program did not STOP without channel/manager fault')
            need(bytes_at(cp,source,256)==payload,'PL330 modified source bytes')
            need(bytes_at(cp,destination-16,256)==b'\xa5'*16+payload[:240] and bytes_at(cp,destination+240,32)==payload[240:]+b'\xa5'*16,
                 'PL330 actual program bytes/guards differ')
            need(cp.read(base+0x28)&(1<<event) and irq(cp,number),'PL330 program event/IRQ missing')
            cp.write(base+0x2c,1<<event)
            need(not irq(cp,number) and not cp.read(base+0x28)&(1<<event),'PL330 actual event clear did not lower status/IRQ')
            rows.append(dict(controller=controller,execution_channel=0,event=event,intid=number,bytes=256))
        reset_offsets=(0x20,0x400,0x404,0x408)
        before={hex(offset):cp.read(base+offset) for offset in reset_offsets}
        need(all(before.values()),'PL330 reset evidence requires nonzero actual configuration')
        cp.write(0xf1388334,1<<(14+controller));held=rejected(cp,base,'CP_SCU')
        cp.write(0xf1388338,1<<(14+controller))
        after={hex(offset):cp.read(base+offset) for offset in reset_offsets}
        need(not any(after.values()) and cp.read(base+0x100)&15==0,'PL330 reset did not clear actual channel/configuration')
        rows[-1].update(reset_rejection=held,reset_registers_before=before,reset_registers_after=after)
    return dict(events=rows,execution_channels=[0],abort_irq_verified=False,peripheral_handshake_verified=False,
                pending_irq_reset_verified=False)


def uart(cp,out):
    rows=[]
    for bank in range(5):
        base=0xf1000000+bank*0x1000;path=out/f'uart{bank}.log'
        cp.write(base+0x24,6);cp.write(base+0x28,32);cp.write(base+0x2c,0x70);cp.write(base+0x30,0x301)
        payload=f'CP-UART-{bank}\n'.encode('ascii')
        for value in payload:cp.write(base,value)
        cp.qtest('clock_step 100000')
        need(path.read_bytes()==payload and cp.read(base+0x18)&0x80,'PL011 data was not actually consumed')
        cp.write(base+0x30,1);cp.write(base,ord('Z'))
        # Stock PL011 warns but still writes with TXE=0; this is not physical gating.
        disabled=path.read_bytes()[len(payload):]
        need(disabled==b'Z','Stock PL011 disabled-TXE behavior differs from pinned source')
        rows.append(dict(bank=bank,bytes=len(payload),sha256=hashlib.sha256(payload).hexdigest(),
                         tx_disabled_consumed_bytes=len(disabled),txe_gating_supported=False))
    return dict(banks=rows,uart_irq_verified=False,physical_clock_calibrated=False,txe_gating_supported=False)


def record_check(result,name,operation):
    try:
        result['checks'][name]=operation()
    except ValueError as error:
        # Content failures can coexist; broken transport must still stop the run.
        result.setdefault('check_errors',{})[name]=dict(error=repr(error),traceback=traceback.format_exc())


def run(binary,output,only=None):
    need(only in (None,'scu_i2c','htp','peer_low_alias','f493_config','f493_counter','gpio1_func','srst_misc_clr','adc_clkctl','f55a_word','p2s_config','aif_clock'),'Unknown component selection')
    output=Path(output).absolute();binary=Path(binary).resolve(strict=True)
    need(not str(output).startswith('/tmp/') and not output.exists(),'Use a new project output directory')
    output.mkdir(mode=0o700);pair=output/'pair';devices=output/'devices';devices.mkdir(mode=0o700)
    link=runpy.run_path(str(HERE/'native-link.py'));endpoint=runpy.run_path(str(HERE/'native-qtest.py'))['NativeEndpoint']
    result=dict(schema='a7c2-native-device-batch-v3',verified=False,selected_checks_verified=False,
                selection=only or 'all',executed_checks=[],original_ap_consumption_verified=False,
                original_cp_consumption_verified=False,physical_compatible=False,capture_verified=False,
                software='Qtest acceleration with no original software; running state only for virtual-key events and DFS/PLL virtual timer completion',
                harness_sha256={name:hashlib.sha256((HERE/name).read_bytes()).hexdigest() for name in
                    ('check-native-qemu.py','native-qtest.py','component-gic-groups-qemu.c')},checks={},owners={})
    ap=cp=None;old=os.getcwd()
    try:
        result['admission']=link['prepare'](pair,binary)
        os.chdir(pair)
        ap=endpoint(binary,pair,devices,'ap',p1_spi_component=(only is None))
        cp=endpoint(binary,pair,devices,'cp',p2s_config=(only=='p2s_config'))
        # Explicit diagnostic secure bus master reaches only real IGROUPR.
        # GIC security stays enabled; no pending register is exposed here.
        group_words=result['secure_gic_group_words']=[]
        for word in range(16):
            address=0x0b020000+word*4;cp.write(address,0xffffffff)
            actual=cp.read(address)
            group_words.append(dict(address=address,written=0xffffffff,readback=actual))
            need(actual==0xffffffff,'Secure GIC group setup was not consumed')
        nonsecure=cp.read(CP_GIC+0x80)
        need(nonsecure==0,'Nonsecure IGROUPR view must remain RAZ with GIC security enabled')
        result['secure_gic_setup']=dict(profile='virtual-native-component-gic-groups-v1',register_bytes=64,
            nonsecure_group_view=nonsecure,all_words_match=all(row['written']==row['readback'] for row in group_words),
            pending_or_irq_synthesized=False,group1_is_component_test_prerequisite=True)
        if only=='p2s_config':
            result['executed_checks'].append(only)
            record_check(result,only,lambda:p2s_config(cp,result))
        for name,operation in (('gpio',lambda:gpio(ap,cp)),('keyboard',lambda:keyboard(cp)),
                               ('p1_spi_component',lambda:p1_spi_component(ap,cp)),('aif_clock',lambda:aif_clock(ap,cp)),('scu_i2c',lambda:scu_i2c(cp)),
                               ('htp',lambda:htp_reg5d4_transactions(cp)),('f493_config',lambda:f493_config(cp)),('f493_counter',lambda:f493_counter(cp)),('gpio1_func',lambda:gpio1_func(cp)),('srst_misc_clr',lambda:srst_misc_clr(cp)),('adc_clkctl',lambda:adc_clkctl(cp)),
                               ('tpu_watchdog',lambda:tpu_watchdog(cp)),('dma',lambda:dma(ap,cp)),
                               ('pl080',lambda:pl080(cp)),('pl330',lambda:pl330(cp)),('peer_low_alias',lambda:peer_low_alias(ap,cp)),('uart',lambda:uart(cp,devices)),
                               ('f55a_word',lambda:f55a_word(cp,result)),('keyboard_reset',lambda:keyboard_reset(cp))):
            if only is None or name==only:
                result['executed_checks'].append(name)
                record_check(result,name,operation)
        result['owners']['ap']=ap.close()
        if only is None:
            time.sleep(.02);result['executed_checks'].append('disconnect')
            record_check(result,'disconnect',lambda:rejected(cp,0xf102e010,'AP_CP_GPIO'))
        result['owners']['cp']=cp.close()
        need(all(owner.get('qmp_quit_confirmed') and owner.get('returncode')==0 and not owner.get('alive') for owner in result['owners'].values()),'Owners did not exit normally')
        need(not result.get('check_errors'),'Device content failures: '+', '.join(result.get('check_errors',{})))
        result['selected_checks_verified']=True
        result['verified']=only is None
    except BaseException as error:
        result['error']=repr(error);result['traceback']=traceback.format_exc()
    finally:
        for name,machine in (('cp',cp),('ap',ap)):
            if machine is not None and machine.process is not None:
                try:result['owners'][name]=machine.close()
                except BaseException as error:result.setdefault('cleanup_errors',[]).append(dict(side=name,error=repr(error)))
        for name in ('ap','cp'):
            owner_path=devices/(name+'-owner.json')
            if owner_path.is_file():
                result['owners'][name]=json.loads(owner_path.read_bytes())['shutdown']
        result['pair_lease_released']=False
        result['retention']='Synthetic RAM retained until parent verifies both owners and writes storage cleanup ledger'
        os.chdir(old)
        with (output/'result.json').open('x') as stream:json.dump(result,stream,indent=2);stream.write('\n')
    return result


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--binary',required=True,type=Path);parser.add_argument('--output',required=True,type=Path)
    parser.add_argument('--only',choices=('scu_i2c','htp','peer_low_alias','f493_config','f493_counter','gpio1_func','srst_misc_clr','adc_clkctl','f55a_word','p2s_config','aif_clock'),help='Run only the specified component group; not full-batch acceptance')
    args=parser.parse_args();result=run(args.binary,args.output,args.only)
    print(json.dumps(dict(verified=result['verified'],selected_checks_verified=result['selected_checks_verified'],output=str(args.output),error=result.get('error'))))
    raise SystemExit(0 if result['selected_checks_verified'] else 1)
