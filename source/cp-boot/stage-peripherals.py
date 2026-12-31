#!/usr/bin/env python3
"""Compose the SCU/5xDW-I2C boot batch over the exact accepted GPIO stage."""
import argparse
import hashlib
import json
import re
from pathlib import Path

HERE=Path(__file__).resolve().parent
PROFILE='virtual-cp-boot-peripherals-v1'
SCHEMA='a7c2-cp-peripherals-stage-v6'
PARENT_SHA='79041461b7b834ef3c1610bb98eff521574d567c5f789d5eb7d62b65b7d67c1e'
FRESH_PARENT_SHA='1efa461744f73cea3199f2dd14cd0b361608c9d0760e1e4b99069e732b618a14'
PARENT_SHAS=(PARENT_SHA,FRESH_PARENT_SHA)
BASES={
 'hw/core/null-machine.c':'9ddd3e6dc7eff63eb8a328be723d56f8202d61112fe9c4c63c098435eb51c5e0',
 'hw/arm/Kconfig':'75fb56926a49c78fa387ac8ac3813afb65bf471999db409d29eb30f88deef7fc',
 'hw/misc/meson.build':'9721ba5a49048114ed7e91b6297aee7bbf77c8bc4e1ac26d57aa8c11869882ad',
 'hw/arm/virt.c':'cfeaf610e44199db5d6076084933c8cda5ca506bdf7117ea478d44b18a72384e',
 'hw/gpio/notify-qemu.c':'a7f4031567c724700420259ac5bcc3170349ed5a15f5e55fcbca0dada03ecda4',
}
UPSTREAM={
 'hw/i2c/designware_i2c.c':'48035387864db59e0eb376447672174cc892d6a7ce46349a26abd37152d68785',
 'include/hw/i2c/designware_i2c.h':'1fd1c92862820002f324ce6bb394c3c456ff8c1e3aae10ec516c022f74145866',
 'hw/i2c/Kconfig':'64065413fe35e304b44c68f9fe71677ec14a5592552820b06be149717e9295c1',
 'hw/dma/pl330.c':'e34d68bd9a30854c8b616a3b6fc582ca6db8498a250096e11d0b61dd3f017cba',
 'hw/dma/pl080.c':'0a1a151fefe1e3b987dc760522970ef6257110aafbf7c396e13bfefab60832f4',
 'hw/char/pl011.c':'bd7961c4f1f9caaf85ed04f17fe6754ece40b957868b3ea896bdb23b9c9fabf9',
 'hw/ssi/pl022.c':'a98f4f14ccb322696f08341051d978f7524a72a68ac35d7d3041ad12081fec48',
 'include/hw/ssi/pl022.h':'5d0787394b1c2a12c74eb83be3ad6b772ce492d01be69600d4f94349a360f73e',
 'hw/ssi/ssi.c':'2b0e06eeca9d4566db5bb0e5e0bdfd9ed82e16c4db3ff4fb4ea26161f6ef7d73',
 'include/hw/char/pl011.h':'8b3ef84c7ccb26b35e2ee4386638572c03d34b06afd525b18ded90891c2f83f6',
 'ui/input.c':'619089241c78af002e296ce54627ae2a30cb3421dc8684e8d879471e3af43b83',
 'include/ui/input.h':'7ebddaca72c431b3fd91fd4b96fb5c23d2bdd99b416da655625339b8d515426f',
 'qapi/ui.json':'87ac10949caa0da383eaba3d0676f078915bed9ea96025a6c7fb1c08135548ba',
}
# r63: the ten isomorphic MTG groups g0..g9 (scu-ahead-r62.md section 5), named by the
# b83e08 binding sites of mtg-special-ahead-r63.md: IIF0, IIF1, CAMLV, CAM0_1, CAM0_2,
# CAM1_1, CAM1_2, DMYCAMLV, DMYCAM0, DMYCAM1. g0/g1 use 28-bit fields, g2..g9 26-bit fields; the
# FINV_1/ASYNC_1 columns are the single bits each group setter writes (None: none).
# The original wrappers pass zero to every g0..g9 FINV_1 field. Only the three
# nonzero ASYNC_1 values observed in the original code are opened.
MTG_GROUP_FINV_1_BITS=(None,None,None,None,None,None,None,None,None,None)
MTG_GROUP_ASYNC_1_BITS=(None,None,None,None,None,None,None,5,12,13)
HTP_MTG_GROUPS=[dict(sel_base=0xf5410118+8*g,sel_bytes=4,sel_mask=0x3000f,
    ofst_base=0xf541011c+8*g,ofst_bytes=4,ofst_mask=0x8fffffff if g<2 else 0x83ffffff,
    period_base=0xf5410858+16*g,period_bytes=4,period_mask=0x8fffffff if g<2 else 0x83ffffff,
    window_base=0xf541085c+16*g,window_bytes=4,window_mask=0x0fffffff if g<2 else 0x03ffffff,
    hsmode_base=0xf5410860+16*g,hsmode_bytes=4,hsmode_mask=0x3f003f,
    hsperiod_base=0xf5410864+16*g,hsperiod_bytes=4,hsperiod_mask=0x0fffffff if g<2 else 0x03ffffff,
    finv_1_bit=MTG_GROUP_FINV_1_BITS[g],async_1_bit=MTG_GROUP_ASYNC_1_BITS[g],functional_reset=0)
    for g in range(10)]
# r64: the two special groups are not on the regular groups' stride. Their OFST/
# HSPERIOD words that share an existing REGLT1 window are deliberately called out.
HTP_SPECIAL_GROUPS=[
 dict(name='MTG_LNZCV',sel_base=0xf5410228,ofst_base=0xf541022c,
      period_base=0xf5410a58,window_base=0xf5410a5c,
      sel_mask=0x3000f,ofst_mask=0x803fffff,period_mask=0x803fffff,window_mask=0x003fffff,
      async_2_bit=8,has_hsmode=False,ofst_through_reglt1_sel_window=False,
      hsperiod_through_reglt1_period_window=False),
 dict(name='ZPD',sel_base=0xf5410248,ofst_base=0xf541024c,
      period_base=0xf5410a88,window_base=0xf5410a8c,hsmode_base=0xf5410a90,
      hsperiod_base=0xf5410a94,sel_mask=0x3000f,ofst_mask=0x83ffffff,
      period_mask=0x83ffffff,window_mask=0x03ffffff,hsmode_mask=0x3f003f,
      hsperiod_mask=0x03ffffff,async_2_bit=16,has_hsmode=True,
      ofst_through_reglt1_sel_window=True,hsperiod_through_reglt1_period_window=True),
]
# r65: the unnamed bit-table words and the exact bits on the observed init path.
HTP_BIT_TABLE=[
 dict(name='0x828',base=0xf5410828,mask=0xff,actual_value=0xff),
 dict(name='0x82c',base=0xf541082c,mask=0x3,actual_value=3),
 dict(name='0x830',base=0xf5410830,mask=0x1f00001f,actual_value=0x1f),
 dict(name='0x834',base=0xf5410834,mask=0x1,actual_value=1),
]
# r67: VPH_PNL, DMYVBB1 and FCS. Only the observed fields are opened.
# r67b: the fresh pair writes FINV_0/ASYNC_0 as 0 and ASYNC_1 as 0x3020 for these groups,
# so no shared bit 8/21/28 is claimed (r67-groups-evidence-correction.md #589).
HTP_R67_GROUPS=[
 dict(name='VPH_PNL',sel_base=0xf54101b8,ofst_base=0xf54101bc,
      period_base=0xf54109a0,window_base=0xf54109a4,
      # r68: sel window 16 bytes (adds VPH_LINE 0x1c0/0x1c4), period window 16 bytes (adds 0x9a8/0x9ac)
      sel_mask=0xf,ofst_mask=0x803fffff,period_mask=0x83ffffff,window_mask=0x03ffffff,
      finv_0_bit=None,async_0_bit=None,async_1_bit=None),
 dict(name='DMYVBB1',sel_base=0xf5410170,ofst_base=0xf5410174,
      period_base=0xf5410910,window_base=0xf5410914,hsmode_base=0xf5410918,
      hsperiod_base=0xf541091c,sel_mask=0xf,ofst_mask=0x83ffffff,
      # r68: sel window 16 bytes (adds DMYVBB2 0x178/0x17c), period window 32 bytes (adds 0x920..0x92c)
      period_mask=0x83ffffff,window_mask=0x03ffffff,hsmode_mask=0x3f003f,
      hsperiod_mask=0x03ffffff,finv_1_bit=None,async_1_bit=None),
 dict(name='FCS',sel_base=0xf5410240,ofst_base=0xf5410244,
      period_base=0xf5410a80,window_base=0xf5410a84,
      sel_mask=0xf,ofst_mask=0x83ffffff,period_mask=0x83ffffff,window_mask=0x03ffffff,
      finv_1_bit=None,async_1_bit=None,store_5000_value=3),
]
# r68: VPH_LINE and DMYVBB2; masks closed from the original setters b99762/b9db68/b9db08
# and b98dc0/b9ce1a/b9cebe/b9cdba. The shared bits 0x818.4, FINV_0.9, ASYNC_0.9,
# FINV_1.22 and ASYNC_1.22 have zero source words, so they are only ever written as
# zero and the existing narrow masks are not widened.
HTP_R68_GROUPS=[
 dict(name='VPH_LINE',sel_base=0xf54101c0,ofst_base=0xf54101c4,
      period_base=0xf54109a8,window_base=0xf54109ac,
      sel_mask=0xf,ofst_mask=0x803fffff,period_mask=0x83ffffff,window_mask=0x03ffffff,
      reg818_bit=4,finv_0_bit=9,async_0_bit=9,finv_1_bit=None,async_1_bit=None,
      shared_bits_zero_only=True),
 dict(name='DMYVBB2',sel_base=0xf5410178,ofst_base=0xf541017c,
      period_base=0xf5410920,window_base=0xf5410924,hsmode_base=0xf5410928,
      hsperiod_base=0xf541092c,sel_mask=0xf,ofst_mask=0x83ffffff,
      period_mask=0x83ffffff,window_mask=0x03ffffff,hsmode_mask=0x3f003f,
      hsperiod_mask=0x03ffffff,reg818_bit=None,finv_0_bit=None,async_0_bit=None,
      finv_1_bit=22,async_1_bit=22,shared_bits_zero_only=True),
]
# r69: companion sysbus device (a7c2-cp-htp-ext) for non-adjacent HTP words. It links to the
# main device; the main device keeps its 32 regions. VFC masks come from the original code.
HTP_EXT_DEVICE='a7c2-cp-htp-ext'
HTP_EXT_WINDOWS=[[0xf5411400,0xc],[0xf5400610,0x4],[0xf5400e10,0x4],[0xf5400620,0x4],[0xf5400630,0x4],[0xf5400e20,0x4],[0xf5400e30,0x4],[0xf54004f4,0x4],[0xf5400cf4,0x4],[0xf5400e00,0x4],[0xf5400600,0x4],[0xf54004f8,4],[0xf5400cf0,4],[0xf54004f0,4]]
# Require one explicit compiled prefix length, not an environment override.
_count,=re.findall(r'^#define CP_HTP_SELECTOR_COUNT ([1-4])u$',(HERE/'htp.h').read_text(),re.M)
HTP_SELECTOR_INDICES=range(1,int(_count)+1)
for _i in HTP_SELECTOR_INDICES:
    _lo=0xf54004f0+16*_i
    # Last two windows only reject. The previous low word ends at L-5.
    HTP_EXT_WINDOWS.extend([[_lo,12],[_lo+0x800,8],[_lo-4,4],[_lo+0x800-7,7]])
# r128: five contiguous JPEG_IEC_MTG syncsel words at 0xf5410bc0..0xf5410bd0.
HTP_MTG_JPEG_IEC_SYNCSEL=dict(name='JPEG_IEC_SYNCSEL',device=HTP_EXT_DEVICE,base=0xf5410bc0,bytes=0x14,
    core_offset=0x10600,words=5,mask=0x0003003f,low6_mask=0x3f,bit16_17_mask=0x30000,
    functional_reset=0,physical_reset_known=False,ready_or_ack=False)
HTP_EXT_WINDOWS.append([HTP_MTG_JPEG_IEC_SYNCSEL['base'],HTP_MTG_JPEG_IEC_SYNCSEL['bytes']])
# r130: selector-19 opaque words at 0xf54008d0 and 0xf54000d0. The 0x52cc9c TBH case r0=19
# (0x52d000) writes 1 then 4 to 0xf54008d0 and 1 then 4 to 0xf54000d0 through
# 0xb71662/0xb7162e (store, readback to shadow 0x1a764f4, dsb). Plain full-width opaque
# storage only; the second a7c2-cp-htp-ext instance uses property r130-words because
# the primary companion already holds 31/32 QDEV_MAX_MMIO regions.
HTP_EXT_R130_PROPERTY='r130-words'
HTP_EXT_R130_WINDOWS=[[0xf54008d0,4],[0xf54000d0,4]]
HTP_R130_GROUPS=[
 dict(name='WORD_08D0',group='selector19',device=HTP_EXT_DEVICE,secondary_instance=True,base=0xf54008d0,core_offset=0x310,dispatch='core_offset',bytes=4,kind='candidate',fresh_actual=False,
      candidate_value=1,static_values=[4],candidate_source='r129 hit551 b71668 aborted store at 0xf54008d0 value=1; static 0x52d006/0x52d010 writes 1,4',mask=None,ready_or_ack=False,physical_reset_known=False),
 dict(name='WORD_00D0',group='selector19',device=HTP_EXT_DEVICE,secondary_instance=True,base=0xf54000d0,core_offset=-0x4f0,dispatch='absolute_address',bytes=4,kind='static_candidate',fresh_actual=False,
      candidate_value=None,static_values=[1,4],candidate_source='static 0x52d014/0x52d01e order after 0xf54008d0: 0xf54000d0 <- 1,4',mask=None,ready_or_ack=False,physical_reset_known=False)]
# r131: selector-93 opaque words at 0xf5400810 and 0xf5400010. The 0x52cc9c TBH case r0=0x5d (93)
# at 0x52d9da writes 1 then 0x10 to 0xf5400810 and 1,0x10,0x100,0x400 to 0xf5400010 through
# 0xb71662/0xb7162e (store, readback to shadow 0x1a764f4, dsb). Plain full-width opaque
# storage only; the third a7c2-cp-htp-ext instance uses property r131-words while the primary
# companion uses 31/32 slots and the r130 companion remains pinned at its two words.
HTP_EXT_R131_PROPERTY='r131-words'
HTP_EXT_R131_WINDOWS=[[0xf5400810,4],[0xf5400010,4]]
HTP_R131_GROUPS=[
 dict(name='WORD_0810',group='selector93',device=HTP_EXT_DEVICE,third_instance=True,base=0xf5400810,core_offset=0x250,dispatch='core_offset',bytes=4,kind='candidate',fresh_actual=False,
      candidate_value=1,static_values=[0x10],candidate_source='r130 sample34 b71668 aborted store at 0xf5400810 value=1; static 0x52d9da/0x52d9e4 writes 1,0x10',mask=None,ready_or_ack=False,physical_reset_known=False),
 dict(name='WORD_0010',group='selector93',device=HTP_EXT_DEVICE,third_instance=True,base=0xf5400010,core_offset=-0x5b0,dispatch='absolute_address',bytes=4,kind='static_candidate',fresh_actual=False,
      candidate_value=None,static_values=[1,0x10,0x100,0x400],candidate_source='static 0x52d9ee..0x52e042 order after 0xf5400810: 0xf5400010 <- 1,0x10,0x100,0x400',mask=None,ready_or_ack=False,physical_reset_known=False)]
# r132: selector-21 opaque words at 0xf5400840 and 0xf5400040. The 0x52cc9c TBH case r0=0x15 (21)
# at 0x52d022 writes 1,4,0x10 to 0xf5400840 and 1,4,0x10 to 0xf5400040 through
# 0xb71662/0xb7162e (store, readback to shadow 0x1a764f4, dsb). Plain full-width opaque
# storage only; the fourth a7c2-cp-htp-ext instance uses property r132-words while the primary
# companion uses 31/32 slots and the r130/r131 companions remain pinned at two words each.
HTP_EXT_R132_PROPERTY='r132-words'
HTP_EXT_R132_WINDOWS=[[0xf5400840,4],[0xf5400040,4]]
HTP_R132_GROUPS=[
 dict(name='WORD_0840',group='selector21',device=HTP_EXT_DEVICE,fourth_instance=True,base=0xf5400840,core_offset=0x280,dispatch='core_offset',bytes=4,kind='candidate',fresh_actual=False,
      candidate_value=1,static_values=[4,0x10],candidate_source='r131 hit616 b71668 aborted store at 0xf5400840 value=1; static 0x52d022/0x52d02c/0x52d036 writes 1,4,0x10',mask=None,ready_or_ack=False,physical_reset_known=False),
 dict(name='WORD_0040',group='selector21',device=HTP_EXT_DEVICE,fourth_instance=True,base=0xf5400040,core_offset=-0x580,dispatch='absolute_address',bytes=4,kind='static_candidate',fresh_actual=False,
      candidate_value=None,static_values=[1,4,0x10],candidate_source='static 0x52d040..0x52e042 order after 0xf5400840: 0xf5400040 <- 1,4,0x10',mask=None,ready_or_ack=False,physical_reset_known=False)]
# r133: selector-22 opaque words at 0xf5400850 and 0xf5400050. The 0x52cc9c TBH case r0=0x16 (22)
# at 0x52d056 writes 1,4,0x10 to 0xf5400850 and 1,4,0x10 to 0xf5400050 through
# 0xb71662/0xb7162e (store, readback to shadow 0x1a764f4, dsb). Plain full-width opaque
# storage only; the fifth a7c2-cp-htp-ext instance uses property r133-words while the primary
# companion uses 31/32 slots and the r130/r131/r132 companions remain pinned at two words each.
HTP_EXT_R133_PROPERTY='r133-words'
HTP_EXT_R133_WINDOWS=[[0xf5400850,4],[0xf5400050,4]]
HTP_R133_GROUPS=[
 dict(name='WORD_0850',group='selector22',device=HTP_EXT_DEVICE,fifth_instance=True,base=0xf5400850,core_offset=0x290,dispatch='core_offset',bytes=4,kind='candidate',fresh_actual=False,
      candidate_value=1,static_values=[4,0x10],candidate_source='r132 hit584 b71668 aborted store at 0xf5400850 value=1; static 0x52d056/0x52d060/0x52d06a writes 1,4,0x10',mask=None,ready_or_ack=False,physical_reset_known=False),
 dict(name='WORD_0050',group='selector22',device=HTP_EXT_DEVICE,fifth_instance=True,base=0xf5400050,core_offset=-0x570,dispatch='absolute_address',bytes=4,kind='static_candidate',fresh_actual=False,
      candidate_value=None,static_values=[1,4,0x10],candidate_source='static 0x52d074..0x52e042 order after 0xf5400850: 0xf5400050 <- 1,4,0x10',mask=None,ready_or_ack=False,physical_reset_known=False)]
# r134/r135: every remaining word of the 0x52cc9c TBH configuration table (152 cases; each non-empty case
# writes one word via 0xb71662 and one via 0xb7162e, both computing 0xf5400000 + r0). Extracted from
# cpapp-b.bin by capstone (tbh_extract.py). r135 uses the tail-jump-corrected v2 scan: 190 words
# (absolute 0xf5400120/0xf5400130 and core key 0x30 -> 0xf54005f0 added; 79 value lists corrected).
# Words already accepted by the core before r134 are excluded. Two words lie inside existing MMIO
# windows (0xf54005c0 main, 0xf5400dc0 DD4) and only need core acceptance; the other 188 are carried
# by seven a7c2-cp-htp-ext instances (r134-bank 0..6; 31x6 + 2 windows). Plain full-width opaque storage only.
HTP_EXT_R134_PROPERTY='r134-bank'
HTP_R134_BANK_COUNT=7
HTP_R134_BANK_SLOTS=31
HTP_R134_WORD_COUNT=190
HTP_R134_WINDOW_COUNT=188
HTP_R134_BANK_COUNTS=[31,31,31,31,31,31,2]
# (r0, dispatch, key, values written by the firmware, selector numbers, windowed) sorted by key
HTP_R134_TABLE=[
 (0x5c0,'core_offset',0x0,(1, 4, 256),(146,),False),
 (0x5f0,'core_offset',0x30,(1,),(105,),True),
 (0x640,'core_offset',0x80,(21845,),(149,),True),
 (0x650,'core_offset',0x90,(21845,),(149,),True),
 (0x660,'core_offset',0xa0,(1, 21761),(148, 149),True),
 (0x670,'core_offset',0xb0,(1, 4, 16, 64, 256, 1024, 4096, 16384),(150,),True),
 (0x680,'core_offset',0xc0,(1, 256, 1024, 4096, 16384),(150,),True),
 (0x690,'core_offset',0xd0,(1, 4, 16, 64, 256, 1024, 4096, 16384),(151,),True),
 (0x6a0,'core_offset',0xe0,(1, 4, 16, 256, 1024, 4096),(151,),True),
 (0x6b0,'core_offset',0xf0,(1, 4, 16, 64, 256, 1024, 4096, 16384),(152,),True),
 (0x6c0,'core_offset',0x100,(1, 4, 16, 256, 1024, 4096),(152,),True),
 (0x720,'core_offset',0x160,(1, 4),(8,),True),
 (0x730,'core_offset',0x170,(1, 4),(9,),True),
 (0x740,'core_offset',0x180,(1, 4),(10,),True),
 (0x750,'core_offset',0x190,(1, 4),(11,),True),
 (0x760,'core_offset',0x1a0,(1, 4),(12,),True),
 (0x770,'core_offset',0x1b0,(1, 4),(13,),True),
 (0x780,'core_offset',0x1c0,(1, 4),(14,),True),
 (0x790,'core_offset',0x1d0,(1, 4),(15,),True),
 (0x7a0,'core_offset',0x1e0,(1, 4),(16,),True),
 (0x7b0,'core_offset',0x1f0,(1, 4),(17,),True),
 (0x7c0,'core_offset',0x200,(1, 4),(18,),True),
 (0x7d0,'core_offset',0x210,(1, 4, 16, 256, 1024),(18,),True),
 (0x820,'core_offset',0x260,(1, 16, 256, 4096),(117,),True),
 (0x830,'core_offset',0x270,(1, 16),(124,),True),
 (0x860,'core_offset',0x2a0,(1, 4, 16),(23,),True),
 (0x870,'core_offset',0x2b0,(1, 4, 16),(24,),True),
 (0x880,'core_offset',0x2c0,(1, 4, 16),(25,),True),
 (0x890,'core_offset',0x2d0,(1, 4, 16),(26,),True),
 (0x8a0,'core_offset',0x2e0,(1,),(27,),True),
 (0x8b0,'core_offset',0x2f0,(1, 4, 16),(28,),True),
 (0x8c0,'core_offset',0x300,(1, 4, 16),(29,),True),
 (0x8e0,'core_offset',0x320,(1, 4, 16),(125,),True),
 (0x8f0,'core_offset',0x330,(1, 4, 16),(126,),True),
 (0x900,'core_offset',0x340,(1, 4, 16),(127,),True),
 (0x910,'core_offset',0x350,(1,),(128,),True),
 (0x920,'core_offset',0x360,(1,),(129,),True),
 (0x930,'core_offset',0x370,(1,),(130,),True),
 (0x940,'core_offset',0x380,(1, 4),(131,),True),
 (0x950,'core_offset',0x390,(1, 4, 16),(107,),True),
 (0x960,'core_offset',0x3a0,(1, 4, 16),(108,),True),
 (0x970,'core_offset',0x3b0,(1, 4, 16),(109,),True),
 (0x980,'core_offset',0x3c0,(1, 4, 16),(110,),True),
 (0x990,'core_offset',0x3d0,(1, 4, 16),(111,),True),
 (0x9a0,'core_offset',0x3e0,(1, 4, 16),(112,),True),
 (0x9b0,'core_offset',0x3f0,(1, 4, 16),(113,),True),
 (0x9c0,'core_offset',0x400,(1, 4, 16),(132,),True),
 (0x9d0,'core_offset',0x410,(1, 4, 16),(133,),True),
 (0x9e0,'core_offset',0x420,(1, 4, 16),(138,),True),
 (0x9f0,'core_offset',0x430,(1, 4, 16),(97,),True),
 (0xa00,'core_offset',0x440,(1, 4, 16),(65,),True),
 (0xa10,'core_offset',0x450,(1, 16),(134,),True),
 (0xa20,'core_offset',0x460,(1, 4, 16),(39,),True),
 (0xa30,'core_offset',0x470,(1, 4, 16),(40,),True),
 (0xa40,'core_offset',0x480,(1, 4, 16),(41,),True),
 (0xa50,'core_offset',0x490,(1, 4, 16),(42,),True),
 (0xa60,'core_offset',0x4a0,(1, 4, 16),(139,),True),
 (0xa70,'core_offset',0x4b0,(1, 4, 16),(98,),True),
 (0xa80,'core_offset',0x4c0,(1, 4, 16),(66,),True),
 (0xa90,'core_offset',0x4d0,(1, 16),(135,),True),
 (0xaa0,'core_offset',0x4e0,(1, 4, 16),(43,),True),
 (0xab0,'core_offset',0x4f0,(1, 4, 16),(44,),True),
 (0xac0,'core_offset',0x500,(1, 4, 16),(45,),True),
 (0xad0,'core_offset',0x510,(1, 4, 16),(46,),True),
 (0xae0,'core_offset',0x520,(1, 4, 16),(140,),True),
 (0xaf0,'core_offset',0x530,(1, 4, 16),(99,),True),
 (0xb00,'core_offset',0x540,(1, 4, 16),(67,),True),
 (0xb10,'core_offset',0x550,(1, 16),(136,),True),
 (0xb20,'core_offset',0x560,(1, 4, 16),(47,),True),
 (0xb30,'core_offset',0x570,(1, 4, 16),(48,),True),
 (0xb40,'core_offset',0x580,(1, 4, 16),(49,),True),
 (0xb50,'core_offset',0x590,(1, 4, 16),(50,),True),
 (0xb60,'core_offset',0x5a0,(1, 4, 16),(141,),True),
 (0xb70,'core_offset',0x5b0,(1, 4, 16),(100,),True),
 (0xb80,'core_offset',0x5c0,(1, 4, 16),(68,),True),
 (0xb90,'core_offset',0x5d0,(1, 16),(137,),True),
 (0xba0,'core_offset',0x5e0,(1, 4, 16),(51,),True),
 (0xbb0,'core_offset',0x5f0,(1, 4, 16),(52,),True),
 (0xbc0,'core_offset',0x600,(1, 4, 16),(53,),True),
 (0xbd0,'core_offset',0x610,(1, 4, 16),(54,),True),
 (0xbe0,'core_offset',0x620,(1, 4, 16),(80,),True),
 (0xbf0,'core_offset',0x630,(1, 16),(79,),True),
 (0xc00,'core_offset',0x640,(1, 4, 16),(55,),True),
 (0xc10,'core_offset',0x650,(1, 4, 16, 256),(84,),True),
 (0xc20,'core_offset',0x660,(1, 4, 16),(81,),True),
 (0xc30,'core_offset',0x670,(1, 4, 16),(69,),True),
 (0xc40,'core_offset',0x680,(1, 4, 16),(70,),True),
 (0xc50,'core_offset',0x690,(1, 4, 16),(71,),True),
 (0xc60,'core_offset',0x6a0,(1, 4, 16),(72,),True),
 (0xc70,'core_offset',0x6b0,(1, 4, 16),(73,),True),
 (0xce0,'core_offset',0x720,(1, 16),(91,),True),
 (0xd40,'core_offset',0x780,(1, 4, 16),(142,),True),
 (0xd50,'core_offset',0x790,(1, 4, 16),(74,),True),
 (0xd70,'core_offset',0x7b0,(1, 4, 16),(143,),True),
 (0xd80,'core_offset',0x7c0,(1, 4, 16),(144,),True),
 (0xd90,'core_offset',0x7d0,(1, 4, 16),(56,),True),
 (0xda0,'core_offset',0x7e0,(1, 4, 16),(145,),True),
 (0xdb0,'core_offset',0x7f0,(1, 4, 16, 256, 1024),(92,),True),
 (0xdc0,'core_offset',0x800,(1, 4, 16),(146,),False),
 (0xdf0,'core_offset',0x830,(1,),(105,),True),
 (0xe40,'core_offset',0x880,(1, 16, 1280),(148, 149),True),
 (0xe70,'core_offset',0x8b0,(1, 16),(150,),True),
 (0xe90,'core_offset',0x8d0,(1, 16),(151,),True),
 (0xeb0,'core_offset',0x8f0,(1, 16),(152,),True),
 (0xf20,'core_offset',0x960,(1, 4),(8,),True),
 (0xf30,'core_offset',0x970,(1, 4),(9,),True),
 (0xf40,'core_offset',0x980,(1, 4),(10,),True),
 (0xf50,'core_offset',0x990,(1, 4),(11,),True),
 (0xf60,'core_offset',0x9a0,(1, 4),(12,),True),
 (0xf70,'core_offset',0x9b0,(1, 4),(13,),True),
 (0xf80,'core_offset',0x9c0,(1, 4),(14,),True),
 (0xf90,'core_offset',0x9d0,(1, 4),(15,),True),
 (0xfa0,'core_offset',0x9e0,(1, 4),(16,),True),
 (0xfb0,'core_offset',0x9f0,(1, 4),(17,),True),
 (0xfc0,'core_offset',0xa00,(1, 4),(18,),True),
 (0x20,'absolute_address',0xf5400020,(1, 16, 256),(117,),True),
 (0x30,'absolute_address',0xf5400030,(1, 16),(124,),True),
 (0x60,'absolute_address',0xf5400060,(1, 4, 16),(23,),True),
 (0x70,'absolute_address',0xf5400070,(1, 4, 16),(24,),True),
 (0x80,'absolute_address',0xf5400080,(1, 4, 16),(25,),True),
 (0x90,'absolute_address',0xf5400090,(1, 4, 16),(26,),True),
 (0xa0,'absolute_address',0xf54000a0,(1, 4),(27,),True),
 (0xb0,'absolute_address',0xf54000b0,(1, 4, 16),(28,),True),
 (0xc0,'absolute_address',0xf54000c0,(1, 4, 16),(29,),True),
 (0xe0,'absolute_address',0xf54000e0,(1, 4, 16),(125,),True),
 (0xf0,'absolute_address',0xf54000f0,(1, 4, 16),(126,),True),
 (0x100,'absolute_address',0xf5400100,(1, 4, 16),(127,),True),
 (0x110,'absolute_address',0xf5400110,(1, 4),(128,),True),
 (0x120,'absolute_address',0xf5400120,(1,),(129,),True),
 (0x130,'absolute_address',0xf5400130,(1,),(130,),True),
 (0x140,'absolute_address',0xf5400140,(1, 4, 16),(131,),True),
 (0x150,'absolute_address',0xf5400150,(1, 4, 16),(107,),True),
 (0x160,'absolute_address',0xf5400160,(1, 4, 16),(108,),True),
 (0x170,'absolute_address',0xf5400170,(1, 4, 16),(109,),True),
 (0x180,'absolute_address',0xf5400180,(1, 4, 16),(110,),True),
 (0x190,'absolute_address',0xf5400190,(1, 4, 16),(111,),True),
 (0x1a0,'absolute_address',0xf54001a0,(1, 4, 16),(112,),True),
 (0x1b0,'absolute_address',0xf54001b0,(1, 4, 16),(113,),True),
 (0x1c0,'absolute_address',0xf54001c0,(1, 4, 16),(132,),True),
 (0x1d0,'absolute_address',0xf54001d0,(1, 4, 16),(133,),True),
 (0x1e0,'absolute_address',0xf54001e0,(1, 4, 16),(138,),True),
 (0x1f0,'absolute_address',0xf54001f0,(1, 4, 16),(97,),True),
 (0x200,'absolute_address',0xf5400200,(1, 4, 16),(65,),True),
 (0x210,'absolute_address',0xf5400210,(1, 16),(134,),True),
 (0x220,'absolute_address',0xf5400220,(1, 4, 16),(39,),True),
 (0x230,'absolute_address',0xf5400230,(1, 4, 16),(40,),True),
 (0x240,'absolute_address',0xf5400240,(1, 4, 16),(41,),True),
 (0x250,'absolute_address',0xf5400250,(1, 4, 16),(42,),True),
 (0x260,'absolute_address',0xf5400260,(1, 4, 16),(139,),True),
 (0x270,'absolute_address',0xf5400270,(1, 4, 16),(98,),True),
 (0x280,'absolute_address',0xf5400280,(1, 4, 16),(66,),True),
 (0x290,'absolute_address',0xf5400290,(1, 16),(135,),True),
 (0x2a0,'absolute_address',0xf54002a0,(1, 4, 16),(43,),True),
 (0x2b0,'absolute_address',0xf54002b0,(1, 4, 16),(44,),True),
 (0x2c0,'absolute_address',0xf54002c0,(1, 4, 16),(45,),True),
 (0x2d0,'absolute_address',0xf54002d0,(1, 4, 16),(46,),True),
 (0x2e0,'absolute_address',0xf54002e0,(1, 4, 16),(140,),True),
 (0x2f0,'absolute_address',0xf54002f0,(1, 4, 16),(99,),True),
 (0x300,'absolute_address',0xf5400300,(1, 4, 16),(67,),True),
 (0x310,'absolute_address',0xf5400310,(1, 16),(136,),True),
 (0x320,'absolute_address',0xf5400320,(1, 4, 16),(47,),True),
 (0x330,'absolute_address',0xf5400330,(1, 4, 16),(48,),True),
 (0x340,'absolute_address',0xf5400340,(1, 4, 16),(49,),True),
 (0x350,'absolute_address',0xf5400350,(1, 4, 16),(50,),True),
 (0x360,'absolute_address',0xf5400360,(1, 4, 16),(141,),True),
 (0x370,'absolute_address',0xf5400370,(1, 4, 16),(100,),True),
 (0x380,'absolute_address',0xf5400380,(1, 4, 16),(68,),True),
 (0x390,'absolute_address',0xf5400390,(1, 16),(137,),True),
 (0x3a0,'absolute_address',0xf54003a0,(1, 4, 16),(51,),True),
 (0x3b0,'absolute_address',0xf54003b0,(1, 4, 16),(52,),True),
 (0x3c0,'absolute_address',0xf54003c0,(1, 4, 16),(53,),True),
 (0x3d0,'absolute_address',0xf54003d0,(1, 4, 16),(54,),True),
 (0x3e0,'absolute_address',0xf54003e0,(1, 4, 16),(80,),True),
 (0x3f0,'absolute_address',0xf54003f0,(1, 4),(79,),True),
 (0x400,'absolute_address',0xf5400400,(1, 4, 16),(55,),True),
 (0x410,'absolute_address',0xf5400410,(1, 4, 16),(84,),True),
 (0x420,'absolute_address',0xf5400420,(1, 4, 16),(81,),True),
 (0x430,'absolute_address',0xf5400430,(1, 4, 16),(69,),True),
 (0x440,'absolute_address',0xf5400440,(1, 4, 16),(70,),True),
 (0x450,'absolute_address',0xf5400450,(1, 4, 16),(71,),True),
 (0x460,'absolute_address',0xf5400460,(1, 4, 16),(72,),True),
 (0x470,'absolute_address',0xf5400470,(1, 4, 16),(73,),True),
 (0x4e0,'absolute_address',0xf54004e0,(1, 4),(91,),True),
 (0x540,'absolute_address',0xf5400540,(1, 4, 16),(142,),True),
 (0x550,'absolute_address',0xf5400550,(1, 4, 16, 256, 1024, 4096),(74,),True),
 (0x570,'absolute_address',0xf5400570,(1, 4, 16, 256, 1024, 4096),(143,),True),
 (0x580,'absolute_address',0xf5400580,(1, 4, 16, 256, 1024, 4096),(144,),True),
 (0x590,'absolute_address',0xf5400590,(1, 4, 16),(56,),True),
 (0x5a0,'absolute_address',0xf54005a0,(1, 4, 16),(145,),True),
 (0x5b0,'absolute_address',0xf54005b0,(1, 4, 16, 256, 1024),(92,),True),
]
HTP_R134_WINDOWED=[x for x in HTP_R134_TABLE if x[5]]
HTP_EXT_R134_BANKS=[]
for _b,_n in enumerate(HTP_R134_BANK_COUNTS):
    _base=sum(HTP_R134_BANK_COUNTS[:_b])
    HTP_EXT_R134_BANKS.append([[0xf5400000+x[0],4] for x in HTP_R134_WINDOWED[_base:_base+_n]])
HTP_R134_GROUPS=[dict(name='WORD_%04X'%(r0&0xffff),group='tbh_table',r0=r0,dispatch=dispatch,key=key,bytes=4,kind='tbh_opaque',
                      values=list(values),selectors=list(selectors),windowed=windowed,fresh_actual=False,mask=None,ready_or_ack=False,physical_reset_known=False)
                 for r0,dispatch,key,values,selectors,windowed in HTP_R134_TABLE]

# r136: the second TBH dispatcher at 0x42f8bc (72 entries) applies two BFI inserts to a register in
# the 0xf5410aa8-based region. Modelled as plain full-width opaque storage; the CP does the BFI itself.
# 70 words 0xf5410aa8..0xf5410bbc on three a7c2-cp-htp-ext instances (r136-bank 0..2; 31/31/8 windows).
# The last two case targets 0xf5410bd8/0xf5410bdc already lie inside the r128 JPEG_IEC window.
HTP_EXT_R136_PROPERTY='r136-bank'
HTP_R136_BANK_COUNT=3
HTP_R136_BANK_SLOTS=31
HTP_R136_WORD_COUNT=70
HTP_R136_BANK_COUNTS=[31,31,8]
# (absolute address, referenced by a table case, index) sorted by address
HTP_R136_TABLE=[
 (0xf5410aa8,True,0),
 (0xf5410aac,True,1),
 (0xf5410ab0,True,2),
 (0xf5410ab4,True,3),
 (0xf5410ab8,True,4),
 (0xf5410abc,True,5),
 (0xf5410ac0,True,6),
 (0xf5410ac4,True,7),
 (0xf5410ac8,True,8),
 (0xf5410acc,True,9),
 (0xf5410ad0,True,10),
 (0xf5410ad4,True,11),
 (0xf5410ad8,True,12),
 (0xf5410adc,True,13),
 (0xf5410ae0,True,14),
 (0xf5410ae4,True,15),
 (0xf5410ae8,True,16),
 (0xf5410aec,True,17),
 (0xf5410af0,False,18),
 (0xf5410af4,False,19),
 (0xf5410af8,False,20),
 (0xf5410afc,False,21),
 (0xf5410b00,True,22),
 (0xf5410b04,True,23),
 (0xf5410b08,True,24),
 (0xf5410b0c,True,25),
 (0xf5410b10,True,26),
 (0xf5410b14,True,27),
 (0xf5410b18,True,28),
 (0xf5410b1c,True,29),
 (0xf5410b20,True,30),
 (0xf5410b24,True,31),
 (0xf5410b28,True,32),
 (0xf5410b2c,True,33),
 (0xf5410b30,True,34),
 (0xf5410b34,True,35),
 (0xf5410b38,True,36),
 (0xf5410b3c,True,37),
 (0xf5410b40,True,38),
 (0xf5410b44,True,39),
 (0xf5410b48,True,40),
 (0xf5410b4c,True,41),
 (0xf5410b50,True,42),
 (0xf5410b54,True,43),
 (0xf5410b58,True,44),
 (0xf5410b5c,True,45),
 (0xf5410b60,True,46),
 (0xf5410b64,True,47),
 (0xf5410b68,True,48),
 (0xf5410b6c,True,49),
 (0xf5410b70,True,50),
 (0xf5410b74,True,51),
 (0xf5410b78,True,52),
 (0xf5410b7c,True,53),
 (0xf5410b80,True,54),
 (0xf5410b84,True,55),
 (0xf5410b88,True,56),
 (0xf5410b8c,True,57),
 (0xf5410b90,True,58),
 (0xf5410b94,False,59),
 (0xf5410b98,True,60),
 (0xf5410b9c,True,61),
 (0xf5410ba0,True,62),
 (0xf5410ba4,True,63),
 (0xf5410ba8,True,64),
 (0xf5410bac,True,65),
 (0xf5410bb0,True,66),
 (0xf5410bb4,True,67),
 (0xf5410bb8,True,68),
 (0xf5410bbc,True,69),
]
HTP_EXT_R136_BANKS=[]
for _b,_n in enumerate(HTP_R136_BANK_COUNTS):
    _base=sum(HTP_R136_BANK_COUNTS[:_b])
    HTP_EXT_R136_BANKS.append([[x[0],4] for x in HTP_R136_TABLE[_base:_base+_n]])
HTP_R136_GROUPS=[dict(name='BFI_%04X'%(addr&0xffff),group='tbh2_bfi',address=addr,key=addr,bytes=4,kind='bfi_opaque',
                      referenced=referenced,index=index,fresh_actual=False,mask=None,ready_or_ack=False,physical_reset_known=False)
                 for addr,referenced,index in HTP_R136_TABLE]

# r138: four exact first-base words used by the 0x1113fb8 descriptor helper family.
# The r137 fault is 0xf3411008. The second base and all unobserved holes remain unmapped.
HTP_EXT_R138_PROPERTY='r138-bank'
HTP_R138_BANK_COUNT=1
HTP_R138_BANK_SLOTS=4
HTP_R138_WORD_COUNT=4
HTP_R138_BANK_COUNTS=[4]
HTP_R138_TABLE=[(0xf3411000,0),(0xf3411008,1),(0xf3411010,2),(0xf3411018,3)]
HTP_EXT_R138_BANKS=[[[addr,4] for addr,index in HTP_R138_TABLE]]
HTP_R138_GROUPS=[dict(name='DESC_%04X'%(addr&0xffff),group='descriptor_first_base',address=addr,key=addr,
                       bytes=4,kind='nibble_rmw_opaque',index=index,fresh_actual=False,mask=None,
                       ready_or_ack=False,physical_reset_known=False)
                  for addr,index in HTP_R138_TABLE]

# r142: four exact first-base words used by the 0x1113fb8 descriptor helper family.
# The r141 fault is 0xf3511008. The second base and all unobserved holes remain unmapped.
HTP_EXT_R142_PROPERTY='r142-bank'
HTP_R142_BANK_COUNT=1
HTP_R142_BANK_SLOTS=4
HTP_R142_WORD_COUNT=4
HTP_R142_BANK_COUNTS=[4]
HTP_R142_TABLE=[(0xf3511000,0),(0xf3511008,1),(0xf3511010,2),(0xf3511018,3)]
HTP_EXT_R142_BANKS=[[[addr,4] for addr,index in HTP_R142_TABLE]]
HTP_R142_GROUPS=[dict(name='DESC_%04X'%(addr&0xffff),group='descriptor_first_base',address=addr,key=addr,
                       bytes=4,kind='nibble_rmw_opaque',index=index,fresh_actual=False,mask=None,
                       ready_or_ack=False,physical_reset_known=False)
                  for addr,index in HTP_R142_TABLE]

# r144: four exact first-base words used by the 0x1113fb8 descriptor helper family.
# The r143 fault is 0xf3c11008. The second base and all unobserved holes remain unmapped.
HTP_EXT_R144_PROPERTY='r144-bank'
HTP_R144_BANK_COUNT=1
HTP_R144_BANK_SLOTS=4
HTP_R144_WORD_COUNT=4
HTP_R144_BANK_COUNTS=[4]
HTP_R144_TABLE=[(0xf3c11000,0),(0xf3c11008,1),(0xf3c11010,2),(0xf3c11018,3)]
HTP_EXT_R144_BANKS=[[[addr,4] for addr,index in HTP_R144_TABLE]]
HTP_R144_GROUPS=[dict(name='DESC_%04X'%(addr&0xffff),group='descriptor_first_base',address=addr,key=addr,
                       bytes=4,kind='nibble_rmw_opaque',index=index,fresh_actual=False,mask=None,
                       ready_or_ack=False,physical_reset_known=False)
                  for addr,index in HTP_R144_TABLE]

# r145: four exact first-base words used by the 0x1113fb8 descriptor helper family.
# The r144 fault is 0xf3822008. The second base and all unobserved holes remain unmapped.
HTP_EXT_R145_PROPERTY='r145-bank'
HTP_R145_BANK_COUNT=1
HTP_R145_BANK_SLOTS=4
HTP_R145_WORD_COUNT=4
HTP_R145_BANK_COUNTS=[4]
HTP_R145_TABLE=[(0xf3822000,0),(0xf3822008,1),(0xf3822010,2),(0xf3822018,3)]
HTP_EXT_R145_BANKS=[[[addr,4] for addr,index in HTP_R145_TABLE]]
HTP_R145_GROUPS=[dict(name='DESC_%04X'%(addr&0xffff),group='descriptor_first_base',address=addr,key=addr,
                       bytes=4,kind='nibble_rmw_opaque',index=index,fresh_actual=False,mask=None,
                       ready_or_ack=False,physical_reset_known=False)
                  for addr,index in HTP_R145_TABLE]

# r149: four exact first-base words used by the 0x1113fb8 descriptor helper family.
# The r148 fault is 0xf3922008. The second base and all unobserved holes remain unmapped.
HTP_EXT_R149_PROPERTY='r149-bank'
HTP_R149_BANK_COUNT=1
HTP_R149_BANK_SLOTS=4
HTP_R149_WORD_COUNT=4
HTP_R149_BANK_COUNTS=[4]
HTP_R149_TABLE=[(0xf3922000,0),(0xf3922008,1),(0xf3922010,2),(0xf3922018,3)]
HTP_EXT_R149_BANKS=[[[addr,4] for addr,index in HTP_R149_TABLE]]
HTP_R149_GROUPS=[dict(name='DESC_%04X'%(addr&0xffff),group='descriptor_first_base',address=addr,key=addr,
                       bytes=4,kind='nibble_rmw_opaque',index=index,fresh_actual=False,mask=None,
                       ready_or_ack=False,physical_reset_known=False)
                  for addr,index in HTP_R149_TABLE]

# r151: four exact first-base words used by the 0x1113fb8 descriptor helper family.
# The r150 fault is 0xf3c22008. The second base and all unobserved holes remain unmapped.
HTP_EXT_R151_PROPERTY='r151-bank'
HTP_R151_BANK_COUNT=1
HTP_R151_BANK_SLOTS=4
HTP_R151_WORD_COUNT=4
HTP_R151_BANK_COUNTS=[4]
HTP_R151_TABLE=[(0xf3c22000,0),(0xf3c22008,1),(0xf3c22010,2),(0xf3c22018,3)]
HTP_EXT_R151_BANKS=[[[addr,4] for addr,index in HTP_R151_TABLE]]
HTP_R151_GROUPS=[dict(name='DESC_%04X'%(addr&0xffff),group='descriptor_first_base',address=addr,key=addr,
                       bytes=4,kind='nibble_rmw_opaque',index=index,fresh_actual=False,mask=None,
                       ready_or_ack=False,physical_reset_known=False)
                  for addr,index in HTP_R151_TABLE]

# r152: four exact first-base words used by the 0x1113fb8 descriptor helper family.
# The r151 fault is 0xf3832008. The second base and all unobserved holes remain unmapped.
HTP_EXT_R152_PROPERTY='r152-bank'
HTP_R152_BANK_COUNT=1
HTP_R152_BANK_SLOTS=4
HTP_R152_WORD_COUNT=4
HTP_R152_BANK_COUNTS=[4]
HTP_R152_TABLE=[(0xf3832000,0),(0xf3832008,1),(0xf3832010,2),(0xf3832018,3)]
HTP_EXT_R152_BANKS=[[[addr,4] for addr,index in HTP_R152_TABLE]]
HTP_R152_GROUPS=[dict(name='DESC_%04X'%(addr&0xffff),group='descriptor_first_base',address=addr,key=addr,
                       bytes=4,kind='nibble_rmw_opaque',index=index,fresh_actual=False,mask=None,
                       ready_or_ack=False,physical_reset_known=False)
                  for addr,index in HTP_R152_TABLE]

# r154: four exact first-base words used by the 0x1113fb8 descriptor helper family.
# The r151 fault is 0xf3932008. The second base and all unobserved holes remain unmapped.
HTP_EXT_R154_PROPERTY='r154-bank'
HTP_R154_BANK_COUNT=1
HTP_R154_BANK_SLOTS=4
HTP_R154_WORD_COUNT=4
HTP_R154_BANK_COUNTS=[4]
HTP_R154_TABLE=[(0xf3932000,0),(0xf3932008,1),(0xf3932010,2),(0xf3932018,3)]
HTP_EXT_R154_BANKS=[[[addr,4] for addr,index in HTP_R154_TABLE]]
HTP_R154_GROUPS=[dict(name='DESC_%04X'%(addr&0xffff),group='descriptor_first_base',address=addr,key=addr,
                       bytes=4,kind='nibble_rmw_opaque',index=index,fresh_actual=False,mask=None,
                       ready_or_ack=False,physical_reset_known=False)
                  for addr,index in HTP_R154_TABLE]

# r156: four exact first-base words used by the 0x1113fb8 descriptor helper family.
# The r155 fault is 0xf3c32008. The second base and all unobserved holes remain unmapped.
HTP_EXT_R156_PROPERTY='r156-bank'
HTP_R156_BANK_COUNT=1
HTP_R156_BANK_SLOTS=4
HTP_R156_WORD_COUNT=4
HTP_R156_BANK_COUNTS=[4]
HTP_R156_TABLE=[(0xf3c32000,0),(0xf3c32008,1),(0xf3c32010,2),(0xf3c32018,3)]
HTP_EXT_R156_BANKS=[[[addr,4] for addr,index in HTP_R156_TABLE]]
HTP_R156_GROUPS=[dict(name='DESC_%04X'%(addr&0xffff),group='descriptor_first_base',address=addr,key=addr,
                       bytes=4,kind='nibble_rmw_opaque',index=index,fresh_actual=False,mask=None,
                       ready_or_ack=False,physical_reset_known=False)
                  for addr,index in HTP_R156_TABLE]

# r160: four exact first-base words used by the 0x1113fb8 descriptor helper family.
# The r159 fault is 0xf3582008. The second base and all unobserved holes remain unmapped.
HTP_EXT_R160_PROPERTY='r160-bank'
HTP_R160_BANK_COUNT=1
HTP_R160_BANK_SLOTS=4
HTP_R160_WORD_COUNT=4
HTP_R160_BANK_COUNTS=[4]
HTP_R160_TABLE=[(0xf3582000,0),(0xf3582008,1),(0xf3582010,2),(0xf3582018,3)]
HTP_EXT_R160_BANKS=[[[addr,4] for addr,index in HTP_R160_TABLE]]
HTP_R160_GROUPS=[dict(name='DESC_%04X'%(addr&0xffff),group='descriptor_first_base',address=addr,key=addr,
                       bytes=4,kind='nibble_rmw_opaque',index=index,fresh_actual=False,mask=None,
                       ready_or_ack=False,physical_reset_known=False)
                  for addr,index in HTP_R160_TABLE]

# r158: four exact first-base words used by the 0x1113fb8 descriptor helper family.
# The r157 fault is 0xf3580008. The second base and all unobserved holes remain unmapped.
HTP_EXT_R158_PROPERTY='r158-bank'
HTP_R158_BANK_COUNT=1
HTP_R158_BANK_SLOTS=4
HTP_R158_WORD_COUNT=4
HTP_R158_BANK_COUNTS=[4]
HTP_R158_TABLE=[(0xf3580000,0),(0xf3580008,1),(0xf3580010,2),(0xf3580018,3)]
HTP_EXT_R158_BANKS=[[[addr,4] for addr,index in HTP_R158_TABLE]]
HTP_R158_GROUPS=[dict(name='DESC_%04X'%(addr&0xffff),group='descriptor_first_base',address=addr,key=addr,
                       bytes=4,kind='nibble_rmw_opaque',index=index,fresh_actual=False,mask=None,
                       ready_or_ack=False,physical_reset_known=False)
                  for addr,index in HTP_R158_TABLE]

# r157: three exact packed-LSB words used by the 0x781c78 direct call family.
# The r156 fault is 0xf5408040. Neighbouring holes remain unmapped; there is no second base.
HTP_EXT_R157_PROPERTY='r157-bank'
HTP_R157_BANK_COUNT=1
HTP_R157_BANK_SLOTS=3
HTP_R157_WORD_COUNT=3
HTP_R157_BANK_COUNTS=[3]
HTP_R157_TABLE=[(0xf5408040,0),(0xf5408044,1),(0xf5408048,2)]
HTP_EXT_R157_BANKS=[[[addr,4] for addr,index in HTP_R157_TABLE]]
HTP_R157_GROUPS=[dict(name='PACKED_%04X'%(addr&0xffff),group='packed_direct_family',address=addr,key=addr,
                       bytes=4,kind='packed_lsb_opaque',index=index,fresh_actual=False,mask=None,
                       ready_or_ack=False,physical_reset_known=False)
                  for addr,index in HTP_R157_TABLE]

# r161: two exact Thumb RMW words used by the 0x786ac8 Thumb RMW family.
# The r160 fault is 0xf3480010. Neighbouring holes remain unmapped; there is no second base.
HTP_EXT_R161_PROPERTY='r161-bank'
HTP_R161_BANK_COUNT=1
HTP_R161_BANK_SLOTS=2
HTP_R161_WORD_COUNT=2
HTP_R161_BANK_COUNTS=[2]
HTP_R161_TABLE=[(0xf3480000,0),(0xf3480010,1)]
HTP_EXT_R161_BANKS=[[[addr,4] for addr,index in HTP_R161_TABLE]]
HTP_R161_GROUPS=[dict(name='RMW_%04X'%(addr&0xffff),group='thumb_rmw_pair',address=addr,key=addr,
                       bytes=4,kind='thumb_rmw_opaque',index=index,fresh_actual=False,mask=None,
                       ready_or_ack=False,physical_reset_known=False)
                  for addr,index in HTP_R161_TABLE]

# r163: two exact Thumb configuration words used by the 0x786ae2 store family.
# The r162 fault is 0xf3480070. 0xf3480038 is only a static successor; r163-local holes stay unmapped.
HTP_EXT_R163_PROPERTY='r163-bank'
HTP_R163_BANK_COUNT=1
HTP_R163_BANK_SLOTS=2
HTP_R163_WORD_COUNT=2
HTP_R163_BANK_COUNTS=[2]
HTP_R163_TABLE=[(0xf3480038,0),(0xf3480070,1)]
HTP_EXT_R163_BANKS=[[[addr,4] for addr,index in HTP_R163_TABLE]]
HTP_R163_GROUPS=[dict(name='CONFIG_%04X'%(addr&0xffff),group='thumb_config_pair',address=addr,key=addr,
                       bytes=4,kind='thumb_config_opaque',index=index,fresh_actual=False,mask=None,
                       ready_or_ack=False,physical_reset_known=False)
                  for addr,index in HTP_R163_TABLE]

# r164: two exact Thumb configuration words used by the 0x786aea store family.
# The r163 fault is 0xf3481004. 0xf3481060 is only a static successor; holes stay unmapped.
HTP_EXT_R164_PROPERTY='r164-bank'
HTP_R164_BANK_COUNT=1
HTP_R164_BANK_SLOTS=2
HTP_R164_WORD_COUNT=2
HTP_R164_BANK_COUNTS=[2]
HTP_R164_TABLE=[(0xf3481004,0),(0xf3481060,1)]
HTP_EXT_R164_BANKS=[[[addr,4] for addr,index in HTP_R164_TABLE]]
HTP_R164_GROUPS=[dict(name='CONFIG_%04X'%(addr&0xffff),group='thumb_config_pair',address=addr,key=addr,
                       bytes=4,kind='thumb_config_opaque',index=index,fresh_actual=False,mask=None,
                       ready_or_ack=False,physical_reset_known=False)
                  for addr,index in HTP_R164_TABLE]

# r165: exact Thumb RMW/read words used by the 0x786b34 family.
# The r164 fault is 0xf3481040 (OR 7). 0xf3481044 is only a static read candidate;
# its later write value is branch-dependent and is not predicted. Holes stay unmapped.
HTP_EXT_R165_PROPERTY='r165-bank'
HTP_R165_BANK_COUNT=1
HTP_R165_BANK_SLOTS=2
HTP_R165_WORD_COUNT=2
HTP_R165_BANK_COUNTS=[2]
HTP_R165_TABLE=[(0xf3481040,0),(0xf3481044,1)]
HTP_EXT_R165_BANKS=[[[addr,4] for addr,index in HTP_R165_TABLE]]
HTP_R165_GROUPS=[dict(name='RMW_READ_%04X'%(addr&0xffff),group='thumb_rmw_read_pair',address=addr,key=addr,
                       bytes=4,kind='thumb_rmw_read_opaque',index=index,fresh_actual=False,mask=None,
                       ready_or_ack=False,physical_reset_known=False)
                  for addr,index in HTP_R165_TABLE]

# r168: two exact Thumb stores used by the 0x786ba2 family.
# The r167 fault is 0xf3481054; 0xf3481050 is the static successor, both write 0x3ffe3ffe.
# Execution order 1054 then 1050 differs from table order. Holes and later RMW stay unmapped.
HTP_EXT_R168_PROPERTY='r168-bank'
HTP_R168_BANK_COUNT=1
HTP_R168_BANK_SLOTS=2
HTP_R168_WORD_COUNT=2
HTP_R168_BANK_COUNTS=[2]
HTP_R168_TABLE=[(0xf3481050,0),(0xf3481054,1)]
HTP_EXT_R168_BANKS=[[[addr,4] for addr,index in HTP_R168_TABLE]]
HTP_R168_GROUPS=[dict(name='STORE_%04X'%(addr&0xffff),group='thumb_store_pair',address=addr,key=addr,
                       bytes=4,kind='thumb_store_opaque',index=index,fresh_actual=False,mask=None,
                       ready_or_ack=False,physical_reset_known=False)
                  for addr,index in HTP_R168_TABLE]

# r166: single exact Thumb BFI/RMW word used by the 0x786b6c family.
# The r165 fault is 0xf3481048. Static successor: add 2, shift old value right 14,
# BFI bits 14..31 and store. The runtime write value is not predicted; holes stay unmapped.
HTP_EXT_R166_PROPERTY='r166-bank'
HTP_R166_BANK_COUNT=1
HTP_R166_BANK_SLOTS=1
HTP_R166_WORD_COUNT=1
HTP_R166_BANK_COUNTS=[1]
HTP_R166_TABLE=[(0xf3481048,0)]
HTP_EXT_R166_BANKS=[[[addr,4] for addr,index in HTP_R166_TABLE]]
HTP_R166_GROUPS=[dict(name='BFI_RMW_%04X'%(addr&0xffff),group='thumb_bfi_rmw',address=addr,key=addr,
                       bytes=4,kind='thumb_bfi_rmw_opaque',index=index,fresh_actual=False,mask=None,
                       ready_or_ack=False,physical_reset_known=False)
                  for addr,index in HTP_R166_TABLE]

# r169: single exact Thumb BIC/RMW word used by the 0x786bae family.
# The r168 fault is 0xf348103c. Static successor: clear bits 0x30000,
# then store. The runtime write value is not predicted; holes and 0xf3481038 stay unmapped.
HTP_EXT_R169_PROPERTY='r169-bank'
HTP_R169_BANK_COUNT=1
HTP_R169_BANK_SLOTS=1
HTP_R169_WORD_COUNT=1
HTP_R169_BANK_COUNTS=[1]
HTP_R169_TABLE=[(0xf348103c,0)]
HTP_EXT_R169_BANKS=[[[addr,4] for addr,index in HTP_R169_TABLE]]
HTP_R169_GROUPS=[dict(name='BIC_RMW_%04X'%(addr&0xffff),group='thumb_bic_rmw',address=addr,key=addr,
                       bytes=4,kind='thumb_bic_rmw_opaque',index=index,fresh_actual=False,mask=None,
                       ready_or_ack=False,physical_reset_known=False)
                  for addr,index in HTP_R169_TABLE]

# r170: single exact Thumb BIC/RMW word used by the 0x786bbc family.
# The r169 fault is 0xf3481038. Static successor: clear bits 0x10000,
# then store. The runtime write value is not predicted; holes and 0xf348108c stay unmapped.
HTP_EXT_R170_PROPERTY='r170-bank'
HTP_R170_BANK_COUNT=1
HTP_R170_BANK_SLOTS=1
HTP_R170_WORD_COUNT=1
HTP_R170_BANK_COUNTS=[1]
HTP_R170_TABLE=[(0xf3481038,0)]
HTP_EXT_R170_BANKS=[[[addr,4] for addr,index in HTP_R170_TABLE]]
HTP_R170_GROUPS=[dict(name='BIC_RMW_%04X'%(addr&0xffff),group='thumb_bic_rmw',address=addr,key=addr,
                       bytes=4,kind='thumb_bic_rmw_opaque',index=index,fresh_actual=False,mask=None,
                       ready_or_ack=False,physical_reset_known=False)
                  for addr,index in HTP_R170_TABLE]

# r171: single exact Thumb ORR/RMW word used by the 0x786bca family.
# The r170 fault is 0xf348108c. Static successor: set bits 0x1000000,
# then store. The runtime write value is not predicted; holes and 0xf3481090 stay unmapped.
HTP_EXT_R171_PROPERTY='r171-bank'
HTP_R171_BANK_COUNT=1
HTP_R171_BANK_SLOTS=1
HTP_R171_WORD_COUNT=1
HTP_R171_BANK_COUNTS=[1]
HTP_R171_TABLE=[(0xf348108c,0)]
HTP_EXT_R171_BANKS=[[[addr,4] for addr,index in HTP_R171_TABLE]]
HTP_R171_GROUPS=[dict(name='ORR_RMW_%04X'%(addr&0xffff),group='thumb_orr_rmw',address=addr,key=addr,
                       bytes=4,kind='thumb_orr_rmw_opaque',index=index,fresh_actual=False,mask=None,
                       ready_or_ack=False,physical_reset_known=False)
                  for addr,index in HTP_R171_TABLE]

HTP_R69_GROUPS=[
 dict(name='VFC',device=HTP_EXT_DEVICE,control_base=0xf5411400,en_base=0xf5411404,reset_base=0xf5411408,
      control_mask=0x03ff0701,en_mask=0x28d,reset_mask=0x3ff,en_physical_reset_known=False,ready_or_ack=False),
 dict(name='STROBE_0000',device='a7c2-cp-htp',base=0xf5410000,core_offset=0xfa40,mask=0x1,ready_or_ack=False),
]
# r79: opaque 32-bit words of the HTP selector-102 group through the companion device (#662/#663): 0xf5400e10 is
# the r78 dynamic stop (the accessor b71662 stored 1); 0xf5400610 follows it in the static base0 order. Names,
# fields and hardware effects are UNKNOWN: plain full-width storage, no RMW/set_bit contract, no mask, no fixed
# read-back. The actual 0x610 value is not known and is not guessed (candidate_value None).
HTP_R79_GROUPS=[
 dict(name='WORD_0E10',device=HTP_EXT_DEVICE,base=0xf5400e10,core_offset=0x850,bytes=4,kind='candidate',fresh_actual=False,
      candidate_value=1,candidate_source='#656 r78 dynamic stop: b71662 str r1,[r0,r2] with r0=0xe10, r1=1; the same-address ldr did not execute',
      mask=None,ready_or_ack=False,physical_reset_known=False),
 dict(name='WORD_0610',device=HTP_EXT_DEVICE,base=0xf5400610,core_offset=0x50,bytes=4,kind='opaque_storage',fresh_actual=False,
      candidate_value=None,candidate_source='static base0 selector-102 order e10 -> 610 (#662/#663); the actual value is UNKNOWN and not guessed',
      mask=None,ready_or_ack=False,physical_reset_known=False),
]
# r80: selector-103 is the current actual group from r79g (e20 stopped at 1), while 620's actual value is
# still unknown. selector-104 is only a static candidate at build time and must not be marked consumed unless
# the fresh run reaches it. All are opaque 32-bit words; no RMW/set_bit, fixed read-back or ready/ACK.
HTP_R80_GROUPS=[
 dict(name='WORD_0E20',group='selector103',device=HTP_EXT_DEVICE,base=0xf5400e20,core_offset=0x860,bytes=4,kind='candidate',fresh_actual=False,
      candidate_value=1,candidate_source='#664/#665 r79g: selector 103 -> b71662, r0=0xe20, r1=1, then the unmapped store aborted',
      mask=None,ready_or_ack=False,physical_reset_known=False),
 dict(name='WORD_0620',group='selector103',device=HTP_EXT_DEVICE,base=0xf5400620,core_offset=0x60,bytes=4,kind='opaque_storage',fresh_actual=False,
      candidate_value=None,candidate_source='static base0 selector-103 order e20 -> 620 (#662); actual value is UNKNOWN until observed',
      mask=None,ready_or_ack=False,physical_reset_known=False),
 dict(name='WORD_0E30',group='selector104_static_candidate',device=HTP_EXT_DEVICE,base=0xf5400e30,core_offset=0x870,bytes=4,kind='static_candidate',fresh_actual=False,
      candidate_value=None,candidate_source='static base0 selector-104 order e30 -> 630 (#662); not reached/consumed unless a fresh run proves it',
      mask=None,ready_or_ack=False,physical_reset_known=False),
 dict(name='WORD_0630',group='selector104_static_candidate',device=HTP_EXT_DEVICE,base=0xf5400630,core_offset=0x70,bytes=4,kind='static_candidate',fresh_actual=False,
      candidate_value=None,candidate_source='static base0 selector-104 order e30 -> 630 (#662); not reached/consumed unless a fresh run proves it',
      mask=None,ready_or_ack=False,physical_reset_known=False),
]
# r104: selector-118 opaque 32-bit words. 0xf54004f4 is the r103b dynamic stop (b7164e stored 1; #853); the static base+4
# order then writes 4, 16 and the +0x800 pair 0xf5400cf4 with 1, 4, 16 (#856). 0xf54004f4 lies 0xcc below the window base
# (signed core offset -0xcc) and is dispatched by absolute address: no unsigned core offset is computed and no window is
# extended. 0xf5400cf8 remains unmapped; selectors 119..122 have independent rows.
# No RMW/set_bit, fixed read-back or ready/ACK/IRQ/
# clock/reset side effect.
HTP_R104_GROUPS=[
 dict(name='WORD_04F4',group='selector118',device=HTP_EXT_DEVICE,base=0xf54004f4,core_offset=-0xcc,dispatch='absolute_address',bytes=4,kind='candidate',fresh_actual=False,
      candidate_value=1,candidate_source='#853 r103b dynamic stop: b7164e str r1,[r0,r2] with r0=0x4f0, r2=0xf5400004, r1=1; the same-address ldr did not execute there',
      mask=None,ready_or_ack=False,physical_reset_known=False),
 dict(name='WORD_0CF4',group='selector118',device=HTP_EXT_DEVICE,base=0xf5400cf4,core_offset=0x734,dispatch='core_offset',bytes=4,kind='static_candidate',fresh_actual=False,
      candidate_value=None,candidate_source='static selector-118 base+4 order: 0xf54004f4 <- 1,4,16 then 0xf5400cf4 <- 1,4,16 (#856); not reached/consumed unless a fresh run proves it',
      mask=None,ready_or_ack=False,physical_reset_known=False),
]
# r107: selector-1 words 0xf5400e00/0xf5400600, independent exact 4-byte windows of the companion device.
# e00=1 is the r106 dynamic stop; 0x10/0x100/0x400/0x1000 are only static successors. No timer/compare or ready/IRQ.
HTP_R107_GROUPS=[
 dict(name='WORD_0E00',group='selector1',device=HTP_EXT_DEVICE,base=0xf5400e00,core_offset=0x840,bytes=4,kind='candidate',fresh_actual=False,
      candidate_value=1,static_values=[0x10],candidate_source='#899/#900 r106: b71668 str r1,[r0,r2] with r0=0xe00 and r1=1; the same-address ldr did not execute there',
      mask=None,ready_or_ack=False,physical_reset_known=False),
 dict(name='WORD_0600',group='selector1',device=HTP_EXT_DEVICE,base=0xf5400600,core_offset=0x40,bytes=4,kind='static_candidate',fresh_actual=False,
      candidate_value=None,static_values=[0x100,0x400,0x1000],candidate_source='static selector-1 order: 0x600 <- 1,0x100,0x400,0x1000 (#899); not reached/consumed unless a fresh run proves it',
      mask=None,ready_or_ack=False,physical_reset_known=False),
]
# Selector 118: only the first store faulted in r107. The other two words are static successors.
HTP_R108_GROUPS=[
 dict(name='WORD_04F8',group='selector118',device=HTP_EXT_DEVICE,base=0xf54004f8,core_offset=-0xc8,dispatch='absolute_address',bytes=4,kind='candidate',fresh_actual=False,
      candidate_value=0x003c0014,static_values=[],candidate_source='r107 b7169c store aborted before readback',mask=None,ready_or_ack=False,physical_reset_known=False),
 dict(name='WORD_0CF0',group='selector118',device=HTP_EXT_DEVICE,base=0xf5400cf0,core_offset=0x730,dispatch='core_offset',bytes=4,kind='static_candidate',fresh_actual=False,
      candidate_value=None,static_values=[1,4,16],candidate_source='static selector-118 base0, first word',mask=None,ready_or_ack=False,physical_reset_known=False),
 dict(name='WORD_04F0',group='selector118',device=HTP_EXT_DEVICE,base=0xf54004f0,core_offset=-0xd0,dispatch='absolute_address',bytes=4,kind='static_candidate',fresh_actual=False,
      candidate_value=None,static_values=[1,4,16],candidate_source='static selector-118 base0, second word',mask=None,ready_or_ack=False,physical_reset_known=False),
]
# e4/e8 and every neighbour remain unmapped. model_reset=0 is not a physical-reset claim.
F493_CONFIG_DEVICE='a7c2-cp-f493-config'
F493_CONFIG=dict(device=F493_CONFIG_DEVICE,window=[0xf49300ec,0x4],windows=[[0xf49300e4,0x4],[0xf49300e8,0x4],[0xf49300ec,0x4]],bank0=dict(windows=[[0xf4830100,0x4],[0xf48300f8,0x4]],model_reset=0,physical_reset_known=False,pending=False,irq=False,counter=False,ready=False,clock=False,reset=False,dmmcfg_side_effect=False,bank1_bank2_mapped=False),bank1=dict(windows=[[0xf4840100,0x4],[0xf48400f8,0x4]],model_reset=0,physical_reset_known=False,pending=False,irq=False,counter=False,ready=False,clock=False,reset=False,dmmcfg_side_effect=False,bank2_mapped=False),bank2=dict(windows=[[0xf4850100,0x4],[0xf48500f8,0x4]],model_reset=0,physical_reset_known=False,pending=False,irq=False,counter=False,ready=False,clock=False,reset=False,dmmcfg_side_effect=False,bank3_mapped=False),bank2_mapped=True,bank3_mapped=False,model_reset=0,physical_reset_known=False,
                 a3=dict(windows=[[0xf485004c,4],[0xf48500b0,4],[0xf483004c,4],[0xf48300b4,4],[0xf4840058,4],[0xf48400d8,4],[0xf4830054,4]],prefix=7,native_cp_only=True,shared_windows=[[0xf4830045,0x13]],
                         write_only=True,independent=True,physical_reset_known=False,irq=False),
                 bch7=dict(high_window=[0xf483014c,0x4],low_window=[0xf4830148,0x4],
                           high_candidate=0x12647a,low_candidate=0x10,high_fresh_actual=False,low_fresh_actual=False,
                           independent=True,bank_stride=0x140,timer_compare=False,auto_clear=False,
                           pending=False,irq=False,ready=False),
                 semantics='last-write-32bit-storage',readback_comparison=False,dsb=False,ready_or_ack=False,
                 irq=False,clock=False,reset=False,dmmcfg_side_effect=False,side_effects=False)
# r86: independent CLKSEL(5) latch at SCU+0x250; only DATA/SET/CLR aligned-4 accesses are modeled.
SCU_CLKSEL5=dict(base=0xf1388250,bytes=0x10,index=31,model_reset=0,physical_reset_known=False,
                 data_read_write='replace',set_write='or',clr_write='and-not',set_clr_read='reject',
                 unknown_sub_rejected=True,unaligned_subword_rejected=True,neighbor_rejected=True,
                 side_effects=False,ready_or_ack=False,irq=False,clock_reset=False,dmmcfg_side_effect=False,
                 physical_compatible=False)
# r90/r91: independent port1-bit1/bit5 A state words at 0xf1388990/0xf13889c0 (#735/#736). Only these two
# aligned-4 windows are modeled as separate latches. B1=0xf1388ae0, B5=0xf1388b10, neighbours and all other
# SCU state words stay unmapped.
SCU_STATE_A=dict(device='a7c2-cp-scu-state-a',window=[0xf1388990,0x4],index=0,model_reset=0,physical_reset_known=False,
                 read_returns_latch=True,write_saves_latch='host/qtest state injection candidate only; real A value/producer UNKNOWN',
                 descriptor_offset=0x50,status_bit=27,status_mask=0x08000000,conditional_b=0xf1388ae0,
                 normal_value_claimed=False,b_and_bit5_rejected=True,other_state_and_neighbors_rejected=True,
                 unaligned_subword_rejected=True,side_effects=False,ready_or_ack=False,irq=False,clock=False,reset=False,
                 dmmcfg_side_effect=False,physical_compatible=False,
                 bit5_window=[0xf13889c0,0x4],bit5_index=1,bit5_model_reset=0,bit5_physical_reset_known=False,
                 bit5_read_returns_latch=True,bit5_descriptor_offset=0x80,bit5_status_bit=1,bit5_status_mask=0x00000002,
                 bit5_conditional_b=0xf1388b10,bit5_normal_value_claimed=False,bit5_write_saves_latch='host/qtest state injection candidate only; real bit5 A value/producer UNKNOWN',
                 bit1_bit5_isolated=True)
# r92: independent write-only SRST_MISC CLR candidate at 0xf1388368 (public RESET(6) CLR bit20).
# All guest reads, including this address, are rejected. Diagnostic last-write is host-only.
SRST_MISC_CLR=dict(device='a7c2-cp-srst-misc-clr',window=[0xf1388368,0x4],index=0,physical_reset_known=False,
                   write_only=True,aligned_full32_write_only=True,guest_read_rejected=True,mmio_readback=False,
                   diagnostic_last_write='host core selftest only; not a physical reset or read-back value',
                   candidate_value=0x00100000,candidate_fresh_actual=False,generic_values=[0,0xffffffff,0xdeadbeef],
                   bit20_static_adc0_only=True,dynamic_caller='UNKNOWN',bit20_cleared_claimed=False,adc_reset_claimed=False,
                   data_set_logic_neighbors_rejected=True,unaligned_subword_rejected=True,
                   side_effects=False,ready_or_ack=False,irq=False,clock=False,reset=False,dmmcfg_side_effect=False,
                   physical_compatible=False)
# r93: ADC bank0 CLKCTL configuration RMW at 0xf1040048 (#775): one aligned halfword opaque latch.
# Only offset 0 with size 2 is accepted; it is a configuration word, not a status/ready register.
ADC_CLKCTL=dict(device='a7c2-cp-adc-clkctl',window=[0xf1040048,0x2],window_4c=[0xf104004c,0x2],window_44=[0xf1040044,0x2],window_0c=[0xf104000c,0x2],window_50=[0xf1040050,0x2],window_00=[0xf1040000,0x2],window_04=[0xf1040004,0x2],window_08=[0xf1040008,0x2],region_base=0xf1040000,region_bytes=0x1000,bank1_region_base=0xf1041000,bank1_region_bytes=0x1000,bank1_index=1,bank0_bank1_independent=True,bank2_rejected=True,index=0,model_reset=0,physical_reset_known=False,
                 access='aligned-halfword',read_returns_latch=True,write_saves_latch='full 16-bit opaque storage only',
                 low_field_mask=0x7,low4_field_mask=0xf,low1_field_mask=0x1, bit4_or_mask=0x10,
                 observed_or_bit4='old | 0x10, then bit4 read back; upper bits kept, bit4 to RAM 0x1a80b4c',
                 mixed_word_status_guard='0c bit0 is storage only; bf536e reads this same halfword bit0 as a status consumer and the address-level device cannot distinguish it; a bf536e hit requires status_model_unimplemented and stops status-progress acceptance',
                 independent_00_control_latch=True, bank1_words=8,bank1_fresh_actual=False,bank1_status_sample_data_preloaded=False,

                 observed_08='(old & ~3) | (value & 3): 0x08 low-2 RMW, upper bits kept, to RAM 0x1a80b4c',
                 observed_04='old | 1, then bit0 read back: 0x04 OR-bit0, upper bits kept; fresh_actual=false, not consumed unless reached',
                 observed_00='independent full-16 control latch: write 1 then read back; model candidate only, not a real ADC start or ready',
                 observed_rmw_50='(old & ~7) | (value & 7): independent 0x50 low-3 RMW, upper bits kept, to RAM 0x1a80b4c',
                 observed_rmw_44='(old & ~1) | (value & 1): upper bits kept, bit0 read back to the same RAM 0x1a80b4c',
                 observed_rmw='(old & ~7) | (value & 7): upper bits kept, low 3 bits read back to RAM 0x1a80b4c',
                 observed_rmw_4c='(old & ~0xf) | (value & 0xf): upper bits kept, low 4 bits read back to the same RAM',
                 valid_max_access_size=4,impl_max_access_size=4,word32_qtest_observable=True,word32_whole_access_rejected=True,partial_success=0,
                 normal_value_claimed=False,ready_or_complete=False,clock_switch=False,conversion=False,sampling=False,
                 odd_byte_32bit_rejected=True,bank1_f1041048_rejected=True,neighbors_rejected=[0xf104003c,0xf1040040,0xf104004a,0xf1040050,0xf1040054],
                 status_words_rejected=[0xf1040010,0xf1040058],irq=False,pcie=False,clock=False,reset=False,dmmcfg_side_effect=False,
                 mini_ldr_note='mini writes 32-bit 2 at +0x48; that is not the CP halfword read value and the model is not widened',
                 side_effects=False,physical_compatible=False)
# r87: independent GPIO1_FUNC opaque latch at 0xf101e030; only this 4-byte word is modeled.
GPIO1_FUNC=dict(device='a7c2-cp-gpio1-func',window=[0xf101e030,0x4],dir_window=[0xf101e000,0x4],inen_window=[0xf101e020,0x4],inen_model_reset=0,inen_physical_reset_known=False,
                inen_read_returns_latch=True,inen_write_saves_latch='model/qtest candidate only; real input enable UNKNOWN',inen_normal_value_claimed=False,inen_index=2,
                dir_model_reset=0,dir_physical_reset_known=False,
                dir_read_returns_latch=True,dir_write_saves_latch='model/qtest candidate only; real direction UNKNOWN',dir_normal_value_claimed=False,
                dir_index=0,func_index=1,dir_rdata_wdata_ab_rejected=True,model_reset=0,physical_reset_known=False,
                read_returns_latch=True,write_saves_latch='model/qtest candidate only; real bit1 value UNKNOWN',
                neighbors_rejected=[0xf101e034,0xf101e038],other_registers_rejected=True,other_ports_rejected=True,
                pin_direction=False,function_switch=False,irq=False,ready=False,clock=False,reset=False,dmmcfg_side_effect=False,
                gpio18_state_copied=False,side_effects=False,physical_compatible=False)
# r105: independent read-only F493 bank +0xe0 counter candidate (three exact 4-byte windows).
# The shared virtual-time value is an EXPERIMENTAL epoch, never a physical measurement or ready/status.
F493_COUNTER=dict(device='a7c2-cp-f493-counter',windows=[[0xf48300e0,0x4],[0xf48400e0,0x4],[0xf48500e0,0x4]],
                 read_only=True,aligned_full32_read_only=True,guest_write_rejected=True,
                 subword_unaligned_rejected=True,neighbors_rejected=[0xf48300dc,0xf48300e4],
                 value='(uint32_t)(qemu_clock_get_ns(QEMU_CLOCK_VIRTUAL)/500)',
                 ticks_per_microsecond=2,epoch='arbitrary experimental VM-start epoch',fresh_actual=False,
                 physical_calibration=False,physical_reset_known=False,free_running_hardware_proven=False,
                 zero_is_ready=False,zero_is_ordinary_counter_value=True,monotonic_no_wrap_only=True,
                 irq=False,timer=False,pending=False,ready=False,clock=False,reset=False,
                 dmmcfg_side_effect=False,side_effects=False,physical_compatible=False)
# r122: F493 bank control/status words used by firmware accessors 7a7278/7a72a8/7a72ca/
# 7a7298/7a72f6/7a7308.  Six exact 4-byte windows per bank, explicit last-written
# intent test-shim readback; physical reset/read response and IRQ remain UNKNOWN.
F493_BANKCTL=dict(device='a7c2-cp-f493-bankctl',
                  banks=[0xf4830000,0xf4840000,0xf4850000],
                  offsets=[0x04,0x08,0x0c,0x10,0xf4,0xfc],
                  windows=[[bank+off,0x4] for bank in (0xf4830000,0xf4840000,0xf4850000) for off in (0x04,0x08,0x0c,0x10,0xf4,0xfc)],
                  readback_model='last-written-intent-test-shim',read_response_known=False,
                  physical_reset_known=False,model_reset=0,irq_generated=False,
                  side_effects=False,physical_compatible=False)
# Only the first R8 at A+1 faulted. The remaining widths/order are static firmware evidence.
F55A_MAX_ACCESS=8
F55A_REJECT_BYTES=F55A_MAX_ACCESS-1  # Earliest start of a whole access that can overlap CONFIG.
F55A_WORD=dict(device='a7c2-cp-f55a-word',window=[0xf55a1214,4],endianness='little',
               read_bytes=1,read_offsets=[0,1,2,3],write_bytes=4,write_offset=0,
               valid_max_access_size=F55A_MAX_ACCESS,impl_max_access_size=4,model_reset=0,
               physical_reset_known=False,physical_compatible=False,ready_or_ack=False,
               irq=False,side_effects=False,firmware_rmw=True,cross_boundary_atomicity_verified=False,
               reject_prefix=[0xf55a1214-F55A_REJECT_BYTES,F55A_REJECT_BYTES],prefix_backing=False,
               prefix_accepts=False,prefix_max_access_size=F55A_MAX_ACCESS)
JPEG_WORDS={f'{base>>16:x}_word':dict(F55A_WORD,window=[base,4],
            reject_prefix=[base-F55A_REJECT_BYTES,F55A_REJECT_BYTES],native_cp_only=True,bank=i,independent=True)
            for i,base in enumerate(range(0xf55b1214,0xf55f1214,0x10000),1)}
P2S_CONFIG=dict(device='a7c2-cp-p2s-config',profile='cold-empty-irq-config-v1',native_cp_only=True,
                window=[0xf4800904,8],reject_prefix=[0xf48008fd,7],aligned_bytes=4,enable_mask=1,
                enable_initial=0,clear_request=1,pending=False,irq=False,transfer=False,
                physical_reset_known=False,physical_compatible=False,ready_or_ack=False)
AIF_CLOCK=dict(device='a7c2-cp-aif-clock',profile='aif-clock-intent-v2',native_ap_only=True,
               window=[0xf3402020,4],reject_prefix=[0xf3402019,7],aligned_bytes=4,
               observed_original_write=1,readback_model='last-written-intent-test-shim',
               read_response_known=False,readback_hardware_verified=False,clock_started_verified=False,
               physical_reset_known=False,irq=False,ready_or_ack=False,physical_compatible=False)
# QDEV_MAX_MMIO is 32: no 33rd HTP region exists. The adjacent r67 windows are extended instead.
HTP_R68_COVERED_BY=[[25,0xf54101b8,0x10],[26,0xf54109a0,0x10],[27,0xf5410170,0x10],[28,0xf5410910,0x20]]
FILES=('scu.h','scu.c','scu-qemu.c','scu-state-a-qemu.c','srst-misc-clr.h','srst-misc-clr.c','srst-misc-clr-qemu.c','adc-clkctl.h','adc-clkctl.c','adc-clkctl-qemu.c','htp.h','htp.c','htp-qemu.c','f493-counter.h','f493-counter-qemu.c','f55a-word.h','f55a-word-qemu.c','p2s-config-qemu.c','aif-clock-qemu.c','f493.h','f493.c','f493-qemu.c','f493-bankctl-qemu.c','gpio1-func.h','gpio1-func.c','gpio1-func-qemu.c',
       'pl080-route-qemu.c','tpu.h','tpu.c','tpu-qemu.c',
       'native-edma-qemu.c','native-peer-ram-qemu.c','native-link-board.h',
       'native-link-cp.inc','native-link-ap.inc','native-notify-qemu.c','component-gic-groups-qemu.c',
       'native-key-gpio-qemu.c','native-key-gpio-init.h')
PRODUCT=HERE.parent.parent
RUNTIME_SOURCES={**{'report/virtual-pcidma/hardware/'+n:n for n in ('registers.h','registers.c','lli.h','lli.c')},
                 **{'report/virtual-atu/hardware/'+n:n for n in ('sony_atu.c','atu_core.h','atu_core.c')}}
ANCHOR='    if (g_getenv("QEMU_CP_EDMA_GATE")) {'
INSERT='''    const char *peripherals = g_getenv("QEMU_CP_BOOT_PERIPHERALS");
    const char *p2s_profile = g_getenv("QEMU_CP_HYPOTHESIS_P2S");
    if (p2s_profile && (!peripherals || strcmp(p2s_profile, "cold-empty-irq-config-v1") ||
                        !native_link_enabled("cp"))) {
        error_report("P2S empty-event configuration requires the native CP profile");
        exit(1);
    }
    if (peripherals) {
        if (strcmp(peripherals, "virtual-cp-boot-peripherals-v1")) {
            error_report("Unknown CP boot peripheral profile");
            exit(1);
        }
        if (!cp_wdt) {
            error_report("CP boot peripherals require the original watchdog for shared SRST4");
            exit(1);
        }
        DeviceState *dw[5];
        for (unsigned bank = 0; bank < 5; bank++) {
            dw[bank] = qdev_new(TYPE_DESIGNWARE_I2C);
            SysBusDevice *bus = SYS_BUS_DEVICE(dw[bank]);
            sysbus_realize_and_unref(bus, &error_fatal);
            /* Original CP ctx INTID table + raw GICD ISENABLER path. */
            sysbus_connect_irq(bus, 0, qdev_get_gpio_in(gic, 429 + bank - 32));
        }
        DeviceState *dma[2];
        for (unsigned controller = 0; controller < 2; controller++) {
            dma[controller] = qdev_new("pl330");
            object_property_set_link(OBJECT(dma[controller]), "memory", OBJECT(get_system_memory()), &error_fatal);
            qdev_prop_set_uint8(dma[controller], "num_events", 8);
            qdev_prop_set_uint8(dma[controller], "num_periph_req", 32);
            SysBusDevice *bus = SYS_BUS_DEVICE(dma[controller]);
            sysbus_realize_and_unref(bus, &error_fatal);
            sysbus_connect_irq(bus, 0, qdev_get_gpio_in(gic, 344 + controller * 33 - 32));
            for (unsigned event = 0; event < 8; event++) {
                sysbus_connect_irq(bus, 1 + event,
                    qdev_get_gpio_in(gic, 312 + controller * 33 + event - 32));
            }
        }
        DeviceState *pl080_router[2];
        for (unsigned controller = 0; controller < 2; controller++) {
            DeviceState *engine = qdev_new("pl080");
            object_property_set_link(OBJECT(engine), "downstream", OBJECT(get_system_memory()), &error_fatal);
            sysbus_realize_and_unref(SYS_BUS_DEVICE(engine), &error_fatal);
            pl080_router[controller] = qdev_new("a7c2-cp-pl080");
            object_property_set_link(OBJECT(pl080_router[controller]), "controller", OBJECT(engine), &error_fatal);
            SysBusDevice *router_bus = SYS_BUS_DEVICE(pl080_router[controller]);
            sysbus_realize_and_unref(router_bus, &error_fatal);
            for (unsigned channel = 0; channel < 8; channel++) {
                sysbus_connect_irq(router_bus, channel,
                    qdev_get_gpio_in(gic, 378 + controller * 8 + channel - 32));
            }
        }
        DeviceState *tpu[6];
        for (unsigned bank = 0; bank < 6; bank++) {
            tpu[bank] = qdev_new("a7c2-cp-tpu");
            qdev_prop_set_uint32(tpu[bank], "bank", bank);
            SysBusDevice *tpu_bus = SYS_BUS_DEVICE(tpu[bank]);
            sysbus_realize_and_unref(tpu_bus, &error_fatal);
            sysbus_mmio_map(tpu_bus, 0, 0xf100b000 + bank * 0x1000);
        }
        DeviceState *htp = qdev_new("a7c2-cp-htp");
        SysBusDevice *htp_bus = SYS_BUS_DEVICE(htp);
        sysbus_realize_and_unref(htp_bus, &error_fatal);
        /* Exact observed HTP windows plus bounded MTG/FRC configuration. */
        sysbus_mmio_map(htp_bus, 0, 0xf54005c0);
        sysbus_mmio_map(htp_bus, 1, 0xf5400dc0);
        sysbus_mmio_map(htp_bus, 2, 0xf5408030);
        sysbus_mmio_map(htp_bus, 3, 0xf5410ff0);
        sysbus_mmio_map(htp_bus, 4, 0xf5410000);
        sysbus_mmio_map(htp_bus, 5, 0xf541020c);
        sysbus_mmio_map(htp_bus, 6, 0xf5410a2c);
        sysbus_mmio_map(htp_bus, 7, 0xf5410808);
        sysbus_mmio_map(htp_bus, 8, 0xf54101fc);
        sysbus_mmio_map(htp_bus, 9, 0xf5410a14);
        sysbus_mmio_map(htp_bus, 10, 0xf5410164);
        sysbus_mmio_map(htp_bus, 11, 0xf54108fc);
        sysbus_mmio_map(htp_bus, 12, 0xf541024c);
        sysbus_mmio_map(htp_bus, 13, 0xf5410a94);
        sysbus_mmio_map(htp_bus, 14, 0xf5410804);
        sysbus_mmio_map(htp_bus, 15, 0xf5410a24);
        sysbus_mmio_map(htp_bus, 16, 0xf5410180);
        sysbus_mmio_map(htp_bus, 17, 0xf5410930);
        sysbus_mmio_map(htp_bus, 18, 0xf5410118);
        sysbus_mmio_map(htp_bus, 19, 0xf5410858);
        sysbus_mmio_map(htp_bus, 20, 0xf5410228);
        sysbus_mmio_map(htp_bus, 21, 0xf5410248);
        sysbus_mmio_map(htp_bus, 22, 0xf5410a58);
        sysbus_mmio_map(htp_bus, 23, 0xf5410a88);
        sysbus_mmio_map(htp_bus, 24, 0xf5410828);
        sysbus_mmio_map(htp_bus, 25, 0xf54101b8);
        sysbus_mmio_map(htp_bus, 26, 0xf54109a0);
        sysbus_mmio_map(htp_bus, 27, 0xf5410170);
        sysbus_mmio_map(htp_bus, 28, 0xf5410910);
        sysbus_mmio_map(htp_bus, 29, 0xf5410240);
        sysbus_mmio_map(htp_bus, 30, 0xf5410a80);
        sysbus_mmio_map(htp_bus, 31, 0xf5405000);
        /* r69: companion device for HTP words that are not adjacent to any of the 32 main
         * windows (QDEV_MAX_MMIO). It holds a link to the main device and no state of its own. */
        DeviceState *htp_ext = qdev_new("a7c2-cp-htp-ext");
        object_property_set_link(OBJECT(htp_ext), "htp", OBJECT(htp), &error_abort);
        SysBusDevice *htp_ext_bus = SYS_BUS_DEVICE(htp_ext);
        sysbus_realize_and_unref(htp_ext_bus, &error_fatal);
        sysbus_mmio_map(htp_ext_bus, 0, 0xf5411400);
        /* r79: opaque selector-102 words, one 4-byte window each (state in the main device). */
        sysbus_mmio_map(htp_ext_bus, 1, 0xf5400610);
        sysbus_mmio_map(htp_ext_bus, 2, 0xf5400e10);
        /* r80: selector-103/104 opaque words, one 4-byte window each. */
        sysbus_mmio_map(htp_ext_bus, 3, 0xf5400620);
        sysbus_mmio_map(htp_ext_bus, 4, 0xf5400630);
        sysbus_mmio_map(htp_ext_bus, 5, 0xf5400e20);
        sysbus_mmio_map(htp_ext_bus, 6, 0xf5400e30);
        /* r104: selector-118 opaque words: 0xf54004f4 (absolute dispatch, below the window base) and 0xf5400cf4. */
        sysbus_mmio_map(htp_ext_bus, 7, 0xf54004f4);
        sysbus_mmio_map(htp_ext_bus, 8, 0xf5400cf4);
        /* r107: selector-1 opaque words at 0xf5400e00 and 0xf5400600, one exact 4-byte window each. */
        sysbus_mmio_map(htp_ext_bus, 9, 0xf5400e00);
        sysbus_mmio_map(htp_ext_bus, 10, 0xf5400600);
        sysbus_mmio_map(htp_ext_bus, 11, 0xf54004f8);
        sysbus_mmio_map(htp_ext_bus, 12, 0xf5400cf0);
        sysbus_mmio_map(htp_ext_bus, 13, 0xf54004f0);
        static const struct { hwaddr base; unsigned size; } htp_tail[] = {
''' + ''.join('            { %#x, %d },\n' % (base,size) for base,size in HTP_EXT_WINDOWS[14:]) + '''        };
        for (unsigned j = 0; j < ARRAY_SIZE(htp_tail); j++) {
            unsigned slot = 14 + j;
            hwaddr base = htp_tail[j].base;
            if (memory_region_size(sysbus_mmio_get_region(htp_ext_bus, slot)) != htp_tail[j].size) {
                error_report("Unexpected HTP companion slot %u size", slot);
                exit(1);
            }
            for (unsigned b = 0; b < htp_tail[j].size; b++) {
                if (memory_region_present(get_system_memory(), base + b)) {
                    error_report("HTP companion slot %u occupied at +%u", slot, b);
                    exit(1);
                }
            }
            sysbus_mmio_map(htp_ext_bus, slot, base);
        }
        /* r130: selector-19 opaque words on a second a7c2-cp-htp-ext instance;
         * the primary devices already use 32/31 QDEV_MAX_MMIO regions. */
        DeviceState *htp_ext_r130 = qdev_new("a7c2-cp-htp-ext");
        qdev_prop_set_bit(htp_ext_r130, "r130-words", true);
        object_property_set_link(OBJECT(htp_ext_r130), "htp", OBJECT(htp), &error_abort);
        SysBusDevice *htp_ext_r130_bus = SYS_BUS_DEVICE(htp_ext_r130);
        sysbus_realize_and_unref(htp_ext_r130_bus, &error_fatal);
        static const struct { hwaddr base; unsigned size; } htp_ext_r130_tail[] = {
''' + ''.join('            { %#x, %d },\n' % (base,size) for base,size in HTP_EXT_R130_WINDOWS) + '''        };
        for (unsigned j = 0; j < ARRAY_SIZE(htp_ext_r130_tail); j++) {
            hwaddr base = htp_ext_r130_tail[j].base;
            if (memory_region_size(sysbus_mmio_get_region(htp_ext_r130_bus, j)) != htp_ext_r130_tail[j].size) {
                error_report("Unexpected HTP r130 companion slot %u size", j);
                exit(1);
            }
            for (unsigned b = 0; b < htp_ext_r130_tail[j].size; b++) {
                if (memory_region_present(get_system_memory(), base + b)) {
                    error_report("HTP r130 companion slot %u occupied at +%u", j, b);
                    exit(1);
                }
            }
            sysbus_mmio_map(htp_ext_r130_bus, j, base);
        }
        /* r131: selector-93 opaque words on a third a7c2-cp-htp-ext instance;
         * the primary device and r130 companion keep their validated windows. */
        DeviceState *htp_ext_r131 = qdev_new("a7c2-cp-htp-ext");
        qdev_prop_set_bit(htp_ext_r131, "r131-words", true);
        object_property_set_link(OBJECT(htp_ext_r131), "htp", OBJECT(htp), &error_abort);
        SysBusDevice *htp_ext_r131_bus = SYS_BUS_DEVICE(htp_ext_r131);
        sysbus_realize_and_unref(htp_ext_r131_bus, &error_fatal);
        static const struct { hwaddr base; unsigned size; } htp_ext_r131_tail[] = {
''' + ''.join('            { %#x, %d },\n' % (base,size) for base,size in HTP_EXT_R131_WINDOWS) + '''        };
        for (unsigned j = 0; j < ARRAY_SIZE(htp_ext_r131_tail); j++) {
            hwaddr base = htp_ext_r131_tail[j].base;
            if (memory_region_size(sysbus_mmio_get_region(htp_ext_r131_bus, j)) != htp_ext_r131_tail[j].size) {
                error_report("Unexpected HTP r131 companion slot %u size", j);
                exit(1);
            }
            for (unsigned b = 0; b < htp_ext_r131_tail[j].size; b++) {
                if (memory_region_present(get_system_memory(), base + b)) {
                    error_report("HTP r131 companion slot %u occupied at +%u", j, b);
                    exit(1);
                }
            }
            sysbus_mmio_map(htp_ext_r131_bus, j, base);
        }
        /* r132: selector-21 opaque words on a fourth a7c2-cp-htp-ext instance;
         * the primary device and earlier companions keep their validated windows. */
        DeviceState *htp_ext_r132 = qdev_new("a7c2-cp-htp-ext");
        qdev_prop_set_bit(htp_ext_r132, "r132-words", true);
        object_property_set_link(OBJECT(htp_ext_r132), "htp", OBJECT(htp), &error_abort);
        SysBusDevice *htp_ext_r132_bus = SYS_BUS_DEVICE(htp_ext_r132);
        sysbus_realize_and_unref(htp_ext_r132_bus, &error_fatal);
        static const struct { hwaddr base; unsigned size; } htp_ext_r132_tail[] = {
''' + ''.join('            { %#x, %d },\n' % (base,size) for base,size in HTP_EXT_R132_WINDOWS) + '''        };
        for (unsigned j = 0; j < ARRAY_SIZE(htp_ext_r132_tail); j++) {
            hwaddr base = htp_ext_r132_tail[j].base;
            if (memory_region_size(sysbus_mmio_get_region(htp_ext_r132_bus, j)) != htp_ext_r132_tail[j].size) {
                error_report("Unexpected HTP r132 companion slot %u size", j);
                exit(1);
            }
            for (unsigned b = 0; b < htp_ext_r132_tail[j].size; b++) {
                if (memory_region_present(get_system_memory(), base + b)) {
                    error_report("HTP r132 companion slot %u occupied at +%u", j, b);
                    exit(1);
                }
            }
            sysbus_mmio_map(htp_ext_r132_bus, j, base);
        }
        /* r133: selector-22 opaque words on a fifth a7c2-cp-htp-ext instance;
         * the primary device and earlier companions keep their validated windows. */
        DeviceState *htp_ext_r133 = qdev_new("a7c2-cp-htp-ext");
        qdev_prop_set_bit(htp_ext_r133, "r133-words", true);
        object_property_set_link(OBJECT(htp_ext_r133), "htp", OBJECT(htp), &error_abort);
        SysBusDevice *htp_ext_r133_bus = SYS_BUS_DEVICE(htp_ext_r133);
        sysbus_realize_and_unref(htp_ext_r133_bus, &error_fatal);
        static const struct { hwaddr base; unsigned size; } htp_ext_r133_tail[] = {
''' + ''.join('            { %#x, %d },\n' % (base,size) for base,size in HTP_EXT_R133_WINDOWS) + '''        };
        for (unsigned j = 0; j < ARRAY_SIZE(htp_ext_r133_tail); j++) {
            hwaddr base = htp_ext_r133_tail[j].base;
            if (memory_region_size(sysbus_mmio_get_region(htp_ext_r133_bus, j)) != htp_ext_r133_tail[j].size) {
                error_report("Unexpected HTP r133 companion slot %u size", j);
                exit(1);
            }
            for (unsigned b = 0; b < htp_ext_r133_tail[j].size; b++) {
                if (memory_region_present(get_system_memory(), base + b)) {
                    error_report("HTP r133 companion slot %u occupied at +%u", j, b);
                    exit(1);
                }
            }
            sysbus_mmio_map(htp_ext_r133_bus, j, base);
        }
        /* r134/r135: the remaining TBH configuration words on seven more a7c2-cp-htp-ext instances
         * (r134-bank 0..6; 31x6 + 2 exact 4-byte windows; keys and state live in the core table). */
        static const struct { hwaddr base; unsigned size; } htp_ext_r134_banks[7][31] = {
            { { 0xf54005f0u, 4u }, { 0xf5400640u, 4u }, { 0xf5400650u, 4u }, { 0xf5400660u, 4u }, { 0xf5400670u, 4u }, { 0xf5400680u, 4u }, { 0xf5400690u, 4u }, { 0xf54006a0u, 4u }, { 0xf54006b0u, 4u }, { 0xf54006c0u, 4u }, { 0xf5400720u, 4u }, { 0xf5400730u, 4u }, { 0xf5400740u, 4u }, { 0xf5400750u, 4u }, { 0xf5400760u, 4u }, { 0xf5400770u, 4u }, { 0xf5400780u, 4u }, { 0xf5400790u, 4u }, { 0xf54007a0u, 4u }, { 0xf54007b0u, 4u }, { 0xf54007c0u, 4u }, { 0xf54007d0u, 4u }, { 0xf5400820u, 4u }, { 0xf5400830u, 4u }, { 0xf5400860u, 4u }, { 0xf5400870u, 4u }, { 0xf5400880u, 4u }, { 0xf5400890u, 4u }, { 0xf54008a0u, 4u }, { 0xf54008b0u, 4u }, { 0xf54008c0u, 4u } },
            { { 0xf54008e0u, 4u }, { 0xf54008f0u, 4u }, { 0xf5400900u, 4u }, { 0xf5400910u, 4u }, { 0xf5400920u, 4u }, { 0xf5400930u, 4u }, { 0xf5400940u, 4u }, { 0xf5400950u, 4u }, { 0xf5400960u, 4u }, { 0xf5400970u, 4u }, { 0xf5400980u, 4u }, { 0xf5400990u, 4u }, { 0xf54009a0u, 4u }, { 0xf54009b0u, 4u }, { 0xf54009c0u, 4u }, { 0xf54009d0u, 4u }, { 0xf54009e0u, 4u }, { 0xf54009f0u, 4u }, { 0xf5400a00u, 4u }, { 0xf5400a10u, 4u }, { 0xf5400a20u, 4u }, { 0xf5400a30u, 4u }, { 0xf5400a40u, 4u }, { 0xf5400a50u, 4u }, { 0xf5400a60u, 4u }, { 0xf5400a70u, 4u }, { 0xf5400a80u, 4u }, { 0xf5400a90u, 4u }, { 0xf5400aa0u, 4u }, { 0xf5400ab0u, 4u }, { 0xf5400ac0u, 4u } },
            { { 0xf5400ad0u, 4u }, { 0xf5400ae0u, 4u }, { 0xf5400af0u, 4u }, { 0xf5400b00u, 4u }, { 0xf5400b10u, 4u }, { 0xf5400b20u, 4u }, { 0xf5400b30u, 4u }, { 0xf5400b40u, 4u }, { 0xf5400b50u, 4u }, { 0xf5400b60u, 4u }, { 0xf5400b70u, 4u }, { 0xf5400b80u, 4u }, { 0xf5400b90u, 4u }, { 0xf5400ba0u, 4u }, { 0xf5400bb0u, 4u }, { 0xf5400bc0u, 4u }, { 0xf5400bd0u, 4u }, { 0xf5400be0u, 4u }, { 0xf5400bf0u, 4u }, { 0xf5400c00u, 4u }, { 0xf5400c10u, 4u }, { 0xf5400c20u, 4u }, { 0xf5400c30u, 4u }, { 0xf5400c40u, 4u }, { 0xf5400c50u, 4u }, { 0xf5400c60u, 4u }, { 0xf5400c70u, 4u }, { 0xf5400ce0u, 4u }, { 0xf5400d40u, 4u }, { 0xf5400d50u, 4u }, { 0xf5400d70u, 4u } },
            { { 0xf5400d80u, 4u }, { 0xf5400d90u, 4u }, { 0xf5400da0u, 4u }, { 0xf5400db0u, 4u }, { 0xf5400df0u, 4u }, { 0xf5400e40u, 4u }, { 0xf5400e70u, 4u }, { 0xf5400e90u, 4u }, { 0xf5400eb0u, 4u }, { 0xf5400f20u, 4u }, { 0xf5400f30u, 4u }, { 0xf5400f40u, 4u }, { 0xf5400f50u, 4u }, { 0xf5400f60u, 4u }, { 0xf5400f70u, 4u }, { 0xf5400f80u, 4u }, { 0xf5400f90u, 4u }, { 0xf5400fa0u, 4u }, { 0xf5400fb0u, 4u }, { 0xf5400fc0u, 4u }, { 0xf5400020u, 4u }, { 0xf5400030u, 4u }, { 0xf5400060u, 4u }, { 0xf5400070u, 4u }, { 0xf5400080u, 4u }, { 0xf5400090u, 4u }, { 0xf54000a0u, 4u }, { 0xf54000b0u, 4u }, { 0xf54000c0u, 4u }, { 0xf54000e0u, 4u }, { 0xf54000f0u, 4u } },
            { { 0xf5400100u, 4u }, { 0xf5400110u, 4u }, { 0xf5400120u, 4u }, { 0xf5400130u, 4u }, { 0xf5400140u, 4u }, { 0xf5400150u, 4u }, { 0xf5400160u, 4u }, { 0xf5400170u, 4u }, { 0xf5400180u, 4u }, { 0xf5400190u, 4u }, { 0xf54001a0u, 4u }, { 0xf54001b0u, 4u }, { 0xf54001c0u, 4u }, { 0xf54001d0u, 4u }, { 0xf54001e0u, 4u }, { 0xf54001f0u, 4u }, { 0xf5400200u, 4u }, { 0xf5400210u, 4u }, { 0xf5400220u, 4u }, { 0xf5400230u, 4u }, { 0xf5400240u, 4u }, { 0xf5400250u, 4u }, { 0xf5400260u, 4u }, { 0xf5400270u, 4u }, { 0xf5400280u, 4u }, { 0xf5400290u, 4u }, { 0xf54002a0u, 4u }, { 0xf54002b0u, 4u }, { 0xf54002c0u, 4u }, { 0xf54002d0u, 4u }, { 0xf54002e0u, 4u } },
            { { 0xf54002f0u, 4u }, { 0xf5400300u, 4u }, { 0xf5400310u, 4u }, { 0xf5400320u, 4u }, { 0xf5400330u, 4u }, { 0xf5400340u, 4u }, { 0xf5400350u, 4u }, { 0xf5400360u, 4u }, { 0xf5400370u, 4u }, { 0xf5400380u, 4u }, { 0xf5400390u, 4u }, { 0xf54003a0u, 4u }, { 0xf54003b0u, 4u }, { 0xf54003c0u, 4u }, { 0xf54003d0u, 4u }, { 0xf54003e0u, 4u }, { 0xf54003f0u, 4u }, { 0xf5400400u, 4u }, { 0xf5400410u, 4u }, { 0xf5400420u, 4u }, { 0xf5400430u, 4u }, { 0xf5400440u, 4u }, { 0xf5400450u, 4u }, { 0xf5400460u, 4u }, { 0xf5400470u, 4u }, { 0xf54004e0u, 4u }, { 0xf5400540u, 4u }, { 0xf5400550u, 4u }, { 0xf5400570u, 4u }, { 0xf5400580u, 4u }, { 0xf5400590u, 4u } },
            { { 0xf54005a0u, 4u }, { 0xf54005b0u, 4u } },
        };
        static const unsigned htp_ext_r134_bank_counts[7] = { 31, 31, 31, 31, 31, 31, 2 };
        for (unsigned bank = 0; bank < 7; bank++) {
            DeviceState *htp_ext_r134 = qdev_new("a7c2-cp-htp-ext");
            qdev_prop_set_int32(htp_ext_r134, "r134-bank", (int32_t)bank);
            object_property_set_link(OBJECT(htp_ext_r134), "htp", OBJECT(htp), &error_abort);
            SysBusDevice *htp_ext_r134_bus = SYS_BUS_DEVICE(htp_ext_r134);
            sysbus_realize_and_unref(htp_ext_r134_bus, &error_fatal);
            for (unsigned j = 0; j < htp_ext_r134_bank_counts[bank]; j++) {
                hwaddr base = htp_ext_r134_banks[bank][j].base;
                if (memory_region_size(sysbus_mmio_get_region(htp_ext_r134_bus, j)) != 4) {
                    error_report("Unexpected HTP r134 companion slot %u size", j);
                    exit(1);
                }
                for (unsigned b = 0; b < 4; b++) {
                    if (memory_region_present(get_system_memory(), base + b)) {
                        error_report("HTP r134 bank %u slot %u occupied at +%u", bank, j, b);
                        exit(1);
                    }
                }
                sysbus_mmio_map(htp_ext_r134_bus, j, base);
            }
        }
        /* r136: the second TBH table's BFI target region on three more a7c2-cp-htp-ext instances
         * (r136-bank 0..2; 31/31/8 exact 4-byte windows; keys and state live in the core table). */
        static const struct { hwaddr base; unsigned size; } htp_ext_r136_banks[3][31] = {
            { { 0xf5410aa8u, 4u }, { 0xf5410aacu, 4u }, { 0xf5410ab0u, 4u }, { 0xf5410ab4u, 4u }, { 0xf5410ab8u, 4u }, { 0xf5410abcu, 4u }, { 0xf5410ac0u, 4u }, { 0xf5410ac4u, 4u }, { 0xf5410ac8u, 4u }, { 0xf5410accu, 4u }, { 0xf5410ad0u, 4u }, { 0xf5410ad4u, 4u }, { 0xf5410ad8u, 4u }, { 0xf5410adcu, 4u }, { 0xf5410ae0u, 4u }, { 0xf5410ae4u, 4u }, { 0xf5410ae8u, 4u }, { 0xf5410aecu, 4u }, { 0xf5410af0u, 4u }, { 0xf5410af4u, 4u }, { 0xf5410af8u, 4u }, { 0xf5410afcu, 4u }, { 0xf5410b00u, 4u }, { 0xf5410b04u, 4u }, { 0xf5410b08u, 4u }, { 0xf5410b0cu, 4u }, { 0xf5410b10u, 4u }, { 0xf5410b14u, 4u }, { 0xf5410b18u, 4u }, { 0xf5410b1cu, 4u }, { 0xf5410b20u, 4u } },
            { { 0xf5410b24u, 4u }, { 0xf5410b28u, 4u }, { 0xf5410b2cu, 4u }, { 0xf5410b30u, 4u }, { 0xf5410b34u, 4u }, { 0xf5410b38u, 4u }, { 0xf5410b3cu, 4u }, { 0xf5410b40u, 4u }, { 0xf5410b44u, 4u }, { 0xf5410b48u, 4u }, { 0xf5410b4cu, 4u }, { 0xf5410b50u, 4u }, { 0xf5410b54u, 4u }, { 0xf5410b58u, 4u }, { 0xf5410b5cu, 4u }, { 0xf5410b60u, 4u }, { 0xf5410b64u, 4u }, { 0xf5410b68u, 4u }, { 0xf5410b6cu, 4u }, { 0xf5410b70u, 4u }, { 0xf5410b74u, 4u }, { 0xf5410b78u, 4u }, { 0xf5410b7cu, 4u }, { 0xf5410b80u, 4u }, { 0xf5410b84u, 4u }, { 0xf5410b88u, 4u }, { 0xf5410b8cu, 4u }, { 0xf5410b90u, 4u }, { 0xf5410b94u, 4u }, { 0xf5410b98u, 4u }, { 0xf5410b9cu, 4u } },
            { { 0xf5410ba0u, 4u }, { 0xf5410ba4u, 4u }, { 0xf5410ba8u, 4u }, { 0xf5410bacu, 4u }, { 0xf5410bb0u, 4u }, { 0xf5410bb4u, 4u }, { 0xf5410bb8u, 4u }, { 0xf5410bbcu, 4u } },
        };
        static const unsigned htp_ext_r136_bank_counts[3] = { 31, 31, 8 };
        for (unsigned bank = 0; bank < 3; bank++) {
            DeviceState *htp_ext_r136 = qdev_new("a7c2-cp-htp-ext");
            qdev_prop_set_int32(htp_ext_r136, "r136-bank", (int32_t)bank);
            object_property_set_link(OBJECT(htp_ext_r136), "htp", OBJECT(htp), &error_abort);
            SysBusDevice *htp_ext_r136_bus = SYS_BUS_DEVICE(htp_ext_r136);
            sysbus_realize_and_unref(htp_ext_r136_bus, &error_fatal);
            for (unsigned j = 0; j < htp_ext_r136_bank_counts[bank]; j++) {
                hwaddr base = htp_ext_r136_banks[bank][j].base;
                if (memory_region_size(sysbus_mmio_get_region(htp_ext_r136_bus, j)) != 4) {
                    error_report("Unexpected HTP r136 companion slot %u size", j);
                    exit(1);
                }
                for (unsigned b = 0; b < 4; b++) {
                    if (memory_region_present(get_system_memory(), base + b)) {
                        error_report("HTP r136 bank %u slot %u occupied at +%u", bank, j, b);
                        exit(1);
                    }
                }
                sysbus_mmio_map(htp_ext_r136_bus, j, base);
            }
        }
        /* r138: four exact first-base descriptor helper words on one a7c2-cp-htp-ext instance. */
        static const hwaddr htp_ext_r138_bases[4] = {
            0xf3411000u, 0xf3411008u, 0xf3411010u, 0xf3411018u
        };
        DeviceState *htp_ext_r138 = qdev_new("a7c2-cp-htp-ext");
        qdev_prop_set_int32(htp_ext_r138, "r138-bank", 0);
        object_property_set_link(OBJECT(htp_ext_r138), "htp", OBJECT(htp), &error_abort);
        SysBusDevice *htp_ext_r138_bus = SYS_BUS_DEVICE(htp_ext_r138);
        sysbus_realize_and_unref(htp_ext_r138_bus, &error_fatal);
        for (unsigned j = 0; j < ARRAY_SIZE(htp_ext_r138_bases); j++) {
            hwaddr base = htp_ext_r138_bases[j];
            if (memory_region_size(sysbus_mmio_get_region(htp_ext_r138_bus, j)) != 4) {
                error_report("Unexpected HTP r138 companion slot %u size", j);
                exit(1);
            }
            for (unsigned b = 0; b < 4; b++) {
                if (memory_region_present(get_system_memory(), base + b)) {
                    error_report("HTP r138 slot %u occupied at +%u", j, b);
                    exit(1);
                }
            }
            sysbus_mmio_map(htp_ext_r138_bus, j, base);
        }
        /* r142: four exact first-base descriptor helper words on one a7c2-cp-htp-ext instance. */
        static const hwaddr htp_ext_r142_bases[4] = {
            0xf3511000u, 0xf3511008u, 0xf3511010u, 0xf3511018u
        };
        DeviceState *htp_ext_r142 = qdev_new("a7c2-cp-htp-ext");
        qdev_prop_set_int32(htp_ext_r142, "r142-bank", 0);
        object_property_set_link(OBJECT(htp_ext_r142), "htp", OBJECT(htp), &error_abort);
        SysBusDevice *htp_ext_r142_bus = SYS_BUS_DEVICE(htp_ext_r142);
        sysbus_realize_and_unref(htp_ext_r142_bus, &error_fatal);
        for (unsigned j = 0; j < ARRAY_SIZE(htp_ext_r142_bases); j++) {
            hwaddr base = htp_ext_r142_bases[j];
            if (memory_region_size(sysbus_mmio_get_region(htp_ext_r142_bus, j)) != 4) {
                error_report("Unexpected HTP r142 companion slot %u size", j);
                exit(1);
            }
            for (unsigned b = 0; b < 4; b++) {
                if (memory_region_present(get_system_memory(), base + b)) {
                    error_report("HTP r142 slot %u occupied at +%u", j, b);
                    exit(1);
                }
            }
            sysbus_mmio_map(htp_ext_r142_bus, j, base);
        }
        /* r144: four exact first-base descriptor helper words on one a7c2-cp-htp-ext instance. */
        static const hwaddr htp_ext_r144_bases[4] = {
            0xf3c11000u, 0xf3c11008u, 0xf3c11010u, 0xf3c11018u
        };
        DeviceState *htp_ext_r144 = qdev_new("a7c2-cp-htp-ext");
        qdev_prop_set_int32(htp_ext_r144, "r144-bank", 0);
        object_property_set_link(OBJECT(htp_ext_r144), "htp", OBJECT(htp), &error_abort);
        SysBusDevice *htp_ext_r144_bus = SYS_BUS_DEVICE(htp_ext_r144);
        sysbus_realize_and_unref(htp_ext_r144_bus, &error_fatal);
        for (unsigned j = 0; j < ARRAY_SIZE(htp_ext_r144_bases); j++) {
            hwaddr base = htp_ext_r144_bases[j];
            if (memory_region_size(sysbus_mmio_get_region(htp_ext_r144_bus, j)) != 4) {
                error_report("Unexpected HTP r144 companion slot %u size", j);
                exit(1);
            }
            for (unsigned b = 0; b < 4; b++) {
                if (memory_region_present(get_system_memory(), base + b)) {
                    error_report("HTP r144 slot %u occupied at +%u", j, b);
                    exit(1);
                }
            }
            sysbus_mmio_map(htp_ext_r144_bus, j, base);
        }
        /* r145: four exact first-base descriptor helper words on one a7c2-cp-htp-ext instance. */
        static const hwaddr htp_ext_r145_bases[4] = {
            0xf3822000u, 0xf3822008u, 0xf3822010u, 0xf3822018u
        };
        DeviceState *htp_ext_r145 = qdev_new("a7c2-cp-htp-ext");
        qdev_prop_set_int32(htp_ext_r145, "r145-bank", 0);
        object_property_set_link(OBJECT(htp_ext_r145), "htp", OBJECT(htp), &error_abort);
        SysBusDevice *htp_ext_r145_bus = SYS_BUS_DEVICE(htp_ext_r145);
        sysbus_realize_and_unref(htp_ext_r145_bus, &error_fatal);
        for (unsigned j = 0; j < ARRAY_SIZE(htp_ext_r145_bases); j++) {
            hwaddr base = htp_ext_r145_bases[j];
            if (memory_region_size(sysbus_mmio_get_region(htp_ext_r145_bus, j)) != 4) {
                error_report("Unexpected HTP r145 companion slot %u size", j);
                exit(1);
            }
            for (unsigned b = 0; b < 4; b++) {
                if (memory_region_present(get_system_memory(), base + b)) {
                    error_report("HTP r145 slot %u occupied at +%u", j, b);
                    exit(1);
                }
            }
            sysbus_mmio_map(htp_ext_r145_bus, j, base);
        }
        /* r149: four exact first-base descriptor helper words on one a7c2-cp-htp-ext instance. */
        static const hwaddr htp_ext_r149_bases[4] = {
            0xf3922000u, 0xf3922008u, 0xf3922010u, 0xf3922018u
        };
        DeviceState *htp_ext_r149 = qdev_new("a7c2-cp-htp-ext");
        qdev_prop_set_int32(htp_ext_r149, "r149-bank", 0);
        object_property_set_link(OBJECT(htp_ext_r149), "htp", OBJECT(htp), &error_abort);
        SysBusDevice *htp_ext_r149_bus = SYS_BUS_DEVICE(htp_ext_r149);
        sysbus_realize_and_unref(htp_ext_r149_bus, &error_fatal);
        for (unsigned j = 0; j < ARRAY_SIZE(htp_ext_r149_bases); j++) {
            hwaddr base = htp_ext_r149_bases[j];
            if (memory_region_size(sysbus_mmio_get_region(htp_ext_r149_bus, j)) != 4) {
                error_report("Unexpected HTP r149 companion slot %u size", j);
                exit(1);
            }
            for (unsigned b = 0; b < 4; b++) {
                if (memory_region_present(get_system_memory(), base + b)) {
                    error_report("HTP r149 slot %u occupied at +%u", j, b);
                    exit(1);
                }
            }
            sysbus_mmio_map(htp_ext_r149_bus, j, base);
        }
        /* r151: four exact first-base descriptor helper words on one a7c2-cp-htp-ext instance. */
        static const hwaddr htp_ext_r151_bases[4] = {
            0xf3c22000u, 0xf3c22008u, 0xf3c22010u, 0xf3c22018u
        };
        DeviceState *htp_ext_r151 = qdev_new("a7c2-cp-htp-ext");
        qdev_prop_set_int32(htp_ext_r151, "r151-bank", 0);
        object_property_set_link(OBJECT(htp_ext_r151), "htp", OBJECT(htp), &error_abort);
        SysBusDevice *htp_ext_r151_bus = SYS_BUS_DEVICE(htp_ext_r151);
        sysbus_realize_and_unref(htp_ext_r151_bus, &error_fatal);
        for (unsigned j = 0; j < ARRAY_SIZE(htp_ext_r151_bases); j++) {
            hwaddr base = htp_ext_r151_bases[j];
            if (memory_region_size(sysbus_mmio_get_region(htp_ext_r151_bus, j)) != 4) {
                error_report("Unexpected HTP r151 companion slot %u size", j);
                exit(1);
            }
            for (unsigned b = 0; b < 4; b++) {
                if (memory_region_present(get_system_memory(), base + b)) {
                    error_report("HTP r151 slot %u occupied at +%u", j, b);
                    exit(1);
                }
            }
            sysbus_mmio_map(htp_ext_r151_bus, j, base);
        }
        /* r152: four exact first-base descriptor helper words on one a7c2-cp-htp-ext instance. */
        static const hwaddr htp_ext_r152_bases[4] = {
            0xf3832000u, 0xf3832008u, 0xf3832010u, 0xf3832018u
        };
        DeviceState *htp_ext_r152 = qdev_new("a7c2-cp-htp-ext");
        qdev_prop_set_int32(htp_ext_r152, "r152-bank", 0);
        object_property_set_link(OBJECT(htp_ext_r152), "htp", OBJECT(htp), &error_abort);
        SysBusDevice *htp_ext_r152_bus = SYS_BUS_DEVICE(htp_ext_r152);
        sysbus_realize_and_unref(htp_ext_r152_bus, &error_fatal);
        for (unsigned j = 0; j < ARRAY_SIZE(htp_ext_r152_bases); j++) {
            hwaddr base = htp_ext_r152_bases[j];
            if (memory_region_size(sysbus_mmio_get_region(htp_ext_r152_bus, j)) != 4) {
                error_report("Unexpected HTP r152 companion slot %u size", j);
                exit(1);
            }
            for (unsigned b = 0; b < 4; b++) {
                if (memory_region_present(get_system_memory(), base + b)) {
                    error_report("HTP r152 slot %u occupied at +%u", j, b);
                    exit(1);
                }
            }
            sysbus_mmio_map(htp_ext_r152_bus, j, base);
        }
        /* r154: four exact first-base descriptor helper words on one a7c2-cp-htp-ext instance. */
        static const hwaddr htp_ext_r154_bases[4] = {
            0xf3932000u, 0xf3932008u, 0xf3932010u, 0xf3932018u
        };
        DeviceState *htp_ext_r154 = qdev_new("a7c2-cp-htp-ext");
        qdev_prop_set_int32(htp_ext_r154, "r154-bank", 0);
        object_property_set_link(OBJECT(htp_ext_r154), "htp", OBJECT(htp), &error_abort);
        SysBusDevice *htp_ext_r154_bus = SYS_BUS_DEVICE(htp_ext_r154);
        sysbus_realize_and_unref(htp_ext_r154_bus, &error_fatal);
        for (unsigned j = 0; j < ARRAY_SIZE(htp_ext_r154_bases); j++) {
            hwaddr base = htp_ext_r154_bases[j];
            if (memory_region_size(sysbus_mmio_get_region(htp_ext_r154_bus, j)) != 4) {
                error_report("Unexpected HTP r154 companion slot %u size", j);
                exit(1);
            }
            for (unsigned b = 0; b < 4; b++) {
                if (memory_region_present(get_system_memory(), base + b)) {
                    error_report("HTP r154 slot %u occupied at +%u", j, b);
                    exit(1);
                }
            }
            sysbus_mmio_map(htp_ext_r154_bus, j, base);
        }
        /* r156: four exact first-base descriptor helper words on one a7c2-cp-htp-ext instance. */
        static const hwaddr htp_ext_r156_bases[4] = {
            0xf3c32000u, 0xf3c32008u, 0xf3c32010u, 0xf3c32018u
        };
        DeviceState *htp_ext_r156 = qdev_new("a7c2-cp-htp-ext");
        qdev_prop_set_int32(htp_ext_r156, "r156-bank", 0);
        object_property_set_link(OBJECT(htp_ext_r156), "htp", OBJECT(htp), &error_abort);
        SysBusDevice *htp_ext_r156_bus = SYS_BUS_DEVICE(htp_ext_r156);
        sysbus_realize_and_unref(htp_ext_r156_bus, &error_fatal);
        for (unsigned j = 0; j < ARRAY_SIZE(htp_ext_r156_bases); j++) {
            hwaddr base = htp_ext_r156_bases[j];
            if (memory_region_size(sysbus_mmio_get_region(htp_ext_r156_bus, j)) != 4) {
                error_report("Unexpected HTP r156 companion slot %u size", j);
                exit(1);
            }
            for (unsigned b = 0; b < 4; b++) {
                if (memory_region_present(get_system_memory(), base + b)) {
                    error_report("HTP r156 slot %u occupied at +%u", j, b);
                    exit(1);
                }
            }
            sysbus_mmio_map(htp_ext_r156_bus, j, base);
        }
        /* r160: four exact first-base descriptor helper words on one a7c2-cp-htp-ext instance. */
        static const hwaddr htp_ext_r160_bases[4] = {
            0xf3582000u, 0xf3582008u, 0xf3582010u, 0xf3582018u
        };
        DeviceState *htp_ext_r160 = qdev_new("a7c2-cp-htp-ext");
        qdev_prop_set_int32(htp_ext_r160, "r160-bank", 0);
        object_property_set_link(OBJECT(htp_ext_r160), "htp", OBJECT(htp), &error_abort);
        SysBusDevice *htp_ext_r160_bus = SYS_BUS_DEVICE(htp_ext_r160);
        sysbus_realize_and_unref(htp_ext_r160_bus, &error_fatal);
        for (unsigned j = 0; j < ARRAY_SIZE(htp_ext_r160_bases); j++) {
            hwaddr base = htp_ext_r160_bases[j];
            if (memory_region_size(sysbus_mmio_get_region(htp_ext_r160_bus, j)) != 4) {
                error_report("Unexpected HTP r160 companion slot %u size", j);
                exit(1);
            }
            for (unsigned b = 0; b < 4; b++) {
                if (memory_region_present(get_system_memory(), base + b)) {
                    error_report("HTP r160 slot %u occupied at +%u", j, b);
                    exit(1);
                }
            }
            sysbus_mmio_map(htp_ext_r160_bus, j, base);
        }
        /* r158: four exact first-base descriptor helper words on one a7c2-cp-htp-ext instance. */
        static const hwaddr htp_ext_r158_bases[4] = {
            0xf3580000u, 0xf3580008u, 0xf3580010u, 0xf3580018u
        };
        DeviceState *htp_ext_r158 = qdev_new("a7c2-cp-htp-ext");
        qdev_prop_set_int32(htp_ext_r158, "r158-bank", 0);
        object_property_set_link(OBJECT(htp_ext_r158), "htp", OBJECT(htp), &error_abort);
        SysBusDevice *htp_ext_r158_bus = SYS_BUS_DEVICE(htp_ext_r158);
        sysbus_realize_and_unref(htp_ext_r158_bus, &error_fatal);
        for (unsigned j = 0; j < ARRAY_SIZE(htp_ext_r158_bases); j++) {
            hwaddr base = htp_ext_r158_bases[j];
            if (memory_region_size(sysbus_mmio_get_region(htp_ext_r158_bus, j)) != 4) {
                error_report("Unexpected HTP r158 companion slot %u size", j);
                exit(1);
            }
            for (unsigned b = 0; b < 4; b++) {
                if (memory_region_present(get_system_memory(), base + b)) {
                    error_report("HTP r158 slot %u occupied at +%u", j, b);
                    exit(1);
                }
            }
            sysbus_mmio_map(htp_ext_r158_bus, j, base);
        }
        /* r157: three exact packed-LSB words on one a7c2-cp-htp-ext instance. */
        static const hwaddr htp_ext_r157_bases[3] = {
            0xf5408040u, 0xf5408044u, 0xf5408048u
        };
        DeviceState *htp_ext_r157 = qdev_new("a7c2-cp-htp-ext");
        qdev_prop_set_int32(htp_ext_r157, "r157-bank", 0);
        object_property_set_link(OBJECT(htp_ext_r157), "htp", OBJECT(htp), &error_abort);
        SysBusDevice *htp_ext_r157_bus = SYS_BUS_DEVICE(htp_ext_r157);
        sysbus_realize_and_unref(htp_ext_r157_bus, &error_fatal);
        for (unsigned j = 0; j < ARRAY_SIZE(htp_ext_r157_bases); j++) {
            hwaddr base = htp_ext_r157_bases[j];
            if (memory_region_size(sysbus_mmio_get_region(htp_ext_r157_bus, j)) != 4) {
                error_report("Unexpected HTP r157 companion slot %u size", j);
                exit(1);
            }
            for (unsigned b = 0; b < 4; b++) {
                if (memory_region_present(get_system_memory(), base + b)) {
                    error_report("HTP r157 slot %u occupied at +%u", j, b);
                    exit(1);
                }
            }
            sysbus_mmio_map(htp_ext_r157_bus, j, base);
        }
        /* r161: two exact Thumb RMW words on one a7c2-cp-htp-ext instance. */
        static const hwaddr htp_ext_r161_bases[2] = {
            0xf3480000u, 0xf3480010u
        };
        DeviceState *htp_ext_r161 = qdev_new("a7c2-cp-htp-ext");
        qdev_prop_set_int32(htp_ext_r161, "r161-bank", 0);
        object_property_set_link(OBJECT(htp_ext_r161), "htp", OBJECT(htp), &error_abort);
        SysBusDevice *htp_ext_r161_bus = SYS_BUS_DEVICE(htp_ext_r161);
        sysbus_realize_and_unref(htp_ext_r161_bus, &error_fatal);
        for (unsigned j = 0; j < ARRAY_SIZE(htp_ext_r161_bases); j++) {
            hwaddr base = htp_ext_r161_bases[j];
            if (memory_region_size(sysbus_mmio_get_region(htp_ext_r161_bus, j)) != 4) {
                error_report("Unexpected HTP r161 companion slot %u size", j);
                exit(1);
            }
            for (unsigned b = 0; b < 4; b++) {
                if (memory_region_present(get_system_memory(), base + b)) {
                    error_report("HTP r161 slot %u occupied at +%u", j, b);
                    exit(1);
                }
            }
            sysbus_mmio_map(htp_ext_r161_bus, j, base);
        }
        /* r163: two exact Thumb configuration words on one a7c2-cp-htp-ext instance. */
        static const hwaddr htp_ext_r163_bases[2] = {
            0xf3480038u, 0xf3480070u
        };
        DeviceState *htp_ext_r163 = qdev_new("a7c2-cp-htp-ext");
        qdev_prop_set_int32(htp_ext_r163, "r163-bank", 0);
        object_property_set_link(OBJECT(htp_ext_r163), "htp", OBJECT(htp), &error_abort);
        SysBusDevice *htp_ext_r163_bus = SYS_BUS_DEVICE(htp_ext_r163);
        sysbus_realize_and_unref(htp_ext_r163_bus, &error_fatal);
        for (unsigned j = 0; j < ARRAY_SIZE(htp_ext_r163_bases); j++) {
            hwaddr base = htp_ext_r163_bases[j];
            if (memory_region_size(sysbus_mmio_get_region(htp_ext_r163_bus, j)) != 4) {
                error_report("Unexpected HTP r163 companion slot %u size", j);
                exit(1);
            }
            for (unsigned b = 0; b < 4; b++) {
                if (memory_region_present(get_system_memory(), base + b)) {
                    error_report("HTP r163 slot %u occupied at +%u", j, b);
                    exit(1);
                }
            }
            sysbus_mmio_map(htp_ext_r163_bus, j, base);
        }
        /* r164: two exact Thumb configuration words on one a7c2-cp-htp-ext instance. */
        static const hwaddr htp_ext_r164_bases[2] = {
            0xf3481004u, 0xf3481060u
        };
        DeviceState *htp_ext_r164 = qdev_new("a7c2-cp-htp-ext");
        qdev_prop_set_int32(htp_ext_r164, "r164-bank", 0);
        object_property_set_link(OBJECT(htp_ext_r164), "htp", OBJECT(htp), &error_abort);
        SysBusDevice *htp_ext_r164_bus = SYS_BUS_DEVICE(htp_ext_r164);
        sysbus_realize_and_unref(htp_ext_r164_bus, &error_fatal);
        for (unsigned j = 0; j < ARRAY_SIZE(htp_ext_r164_bases); j++) {
            hwaddr base = htp_ext_r164_bases[j];
            if (memory_region_size(sysbus_mmio_get_region(htp_ext_r164_bus, j)) != 4) {
                error_report("Unexpected HTP r164 companion slot %u size", j);
                exit(1);
            }
            for (unsigned b = 0; b < 4; b++) {
                if (memory_region_present(get_system_memory(), base + b)) {
                    error_report("HTP r164 slot %u occupied at +%u", j, b);
                    exit(1);
                }
            }
            sysbus_mmio_map(htp_ext_r164_bus, j, base);
        }
        /* r165: two exact Thumb RMW/read words on one a7c2-cp-htp-ext instance. */
        static const hwaddr htp_ext_r165_bases[2] = {
            0xf3481040u, 0xf3481044u
        };
        DeviceState *htp_ext_r165 = qdev_new("a7c2-cp-htp-ext");
        qdev_prop_set_int32(htp_ext_r165, "r165-bank", 0);
        object_property_set_link(OBJECT(htp_ext_r165), "htp", OBJECT(htp), &error_abort);
        SysBusDevice *htp_ext_r165_bus = SYS_BUS_DEVICE(htp_ext_r165);
        sysbus_realize_and_unref(htp_ext_r165_bus, &error_fatal);
        for (unsigned j = 0; j < ARRAY_SIZE(htp_ext_r165_bases); j++) {
            hwaddr base = htp_ext_r165_bases[j];
            if (memory_region_size(sysbus_mmio_get_region(htp_ext_r165_bus, j)) != 4) {
                error_report("Unexpected HTP r165 companion slot %u size", j);
                exit(1);
            }
            for (unsigned b = 0; b < 4; b++) {
                if (memory_region_present(get_system_memory(), base + b)) {
                    error_report("HTP r165 slot %u occupied at +%u", j, b);
                    exit(1);
                }
            }
            sysbus_mmio_map(htp_ext_r165_bus, j, base);
        }
        /* r168: two exact Thumb store words on one a7c2-cp-htp-ext instance. */
        static const hwaddr htp_ext_r168_bases[2] = {
            0xf3481050u, 0xf3481054u
        };
        DeviceState *htp_ext_r168 = qdev_new("a7c2-cp-htp-ext");
        qdev_prop_set_int32(htp_ext_r168, "r168-bank", 0);
        object_property_set_link(OBJECT(htp_ext_r168), "htp", OBJECT(htp), &error_abort);
        SysBusDevice *htp_ext_r168_bus = SYS_BUS_DEVICE(htp_ext_r168);
        sysbus_realize_and_unref(htp_ext_r168_bus, &error_fatal);
        for (unsigned j = 0; j < ARRAY_SIZE(htp_ext_r168_bases); j++) {
            hwaddr base = htp_ext_r168_bases[j];
            if (memory_region_size(sysbus_mmio_get_region(htp_ext_r168_bus, j)) != 4) {
                error_report("Unexpected HTP r168 companion slot %u size", j);
                exit(1);
            }
            for (unsigned b = 0; b < 4; b++) {
                if (memory_region_present(get_system_memory(), base + b)) {
                    error_report("HTP r168 slot %u occupied at +%u", j, b);
                    exit(1);
                }
            }
            sysbus_mmio_map(htp_ext_r168_bus, j, base);
        }
        /* r166: single exact Thumb BFI RMW word on one a7c2-cp-htp-ext instance. */
        static const hwaddr htp_ext_r166_bases[1] = {
            0xf3481048u
        };
        DeviceState *htp_ext_r166 = qdev_new("a7c2-cp-htp-ext");
        qdev_prop_set_int32(htp_ext_r166, "r166-bank", 0);
        object_property_set_link(OBJECT(htp_ext_r166), "htp", OBJECT(htp), &error_abort);
        SysBusDevice *htp_ext_r166_bus = SYS_BUS_DEVICE(htp_ext_r166);
        sysbus_realize_and_unref(htp_ext_r166_bus, &error_fatal);
        for (unsigned j = 0; j < ARRAY_SIZE(htp_ext_r166_bases); j++) {
            hwaddr base = htp_ext_r166_bases[j];
            if (memory_region_size(sysbus_mmio_get_region(htp_ext_r166_bus, j)) != 4) {
                error_report("Unexpected HTP r166 companion slot %u size", j);
                exit(1);
            }
            for (unsigned b = 0; b < 4; b++) {
                if (memory_region_present(get_system_memory(), base + b)) {
                    error_report("HTP r166 slot %u occupied at +%u", j, b);
                    exit(1);
                }
            }
            sysbus_mmio_map(htp_ext_r166_bus, j, base);
        }
        /* r169: single exact Thumb BIC RMW word on one a7c2-cp-htp-ext instance. */
        static const hwaddr htp_ext_r169_bases[1] = {
            0xf348103cu
        };
        DeviceState *htp_ext_r169 = qdev_new("a7c2-cp-htp-ext");
        qdev_prop_set_int32(htp_ext_r169, "r169-bank", 0);
        object_property_set_link(OBJECT(htp_ext_r169), "htp", OBJECT(htp), &error_abort);
        SysBusDevice *htp_ext_r169_bus = SYS_BUS_DEVICE(htp_ext_r169);
        sysbus_realize_and_unref(htp_ext_r169_bus, &error_fatal);
        for (unsigned j = 0; j < ARRAY_SIZE(htp_ext_r169_bases); j++) {
            hwaddr base = htp_ext_r169_bases[j];
            if (memory_region_size(sysbus_mmio_get_region(htp_ext_r169_bus, j)) != 4) {
                error_report("Unexpected HTP r169 companion slot %u size", j);
                exit(1);
            }
            for (unsigned b = 0; b < 4; b++) {
                if (memory_region_present(get_system_memory(), base + b)) {
                    error_report("HTP r169 slot %u occupied at +%u", j, b);
                    exit(1);
                }
            }
            sysbus_mmio_map(htp_ext_r169_bus, j, base);
        }
        /* r170: single exact Thumb BIC RMW word on one a7c2-cp-htp-ext instance. */
        static const hwaddr htp_ext_r170_bases[1] = {
            0xf3481038u
        };
        DeviceState *htp_ext_r170 = qdev_new("a7c2-cp-htp-ext");
        qdev_prop_set_int32(htp_ext_r170, "r170-bank", 0);
        object_property_set_link(OBJECT(htp_ext_r170), "htp", OBJECT(htp), &error_abort);
        SysBusDevice *htp_ext_r170_bus = SYS_BUS_DEVICE(htp_ext_r170);
        sysbus_realize_and_unref(htp_ext_r170_bus, &error_fatal);
        for (unsigned j = 0; j < ARRAY_SIZE(htp_ext_r170_bases); j++) {
            hwaddr base = htp_ext_r170_bases[j];
            if (memory_region_size(sysbus_mmio_get_region(htp_ext_r170_bus, j)) != 4) {
                error_report("Unexpected HTP r170 companion slot %u size", j);
                exit(1);
            }
            for (unsigned b = 0; b < 4; b++) {
                if (memory_region_present(get_system_memory(), base + b)) {
                    error_report("HTP r170 slot %u occupied at +%u", j, b);
                    exit(1);
                }
            }
            sysbus_mmio_map(htp_ext_r170_bus, j, base);
        }
        /* r171: single exact Thumb ORR RMW word on one a7c2-cp-htp-ext instance. */
        static const hwaddr htp_ext_r171_bases[1] = {
            0xf348108cu
        };
        DeviceState *htp_ext_r171 = qdev_new("a7c2-cp-htp-ext");
        qdev_prop_set_int32(htp_ext_r171, "r171-bank", 0);
        object_property_set_link(OBJECT(htp_ext_r171), "htp", OBJECT(htp), &error_abort);
        SysBusDevice *htp_ext_r171_bus = SYS_BUS_DEVICE(htp_ext_r171);
        sysbus_realize_and_unref(htp_ext_r171_bus, &error_fatal);
        for (unsigned j = 0; j < ARRAY_SIZE(htp_ext_r171_bases); j++) {
            hwaddr base = htp_ext_r171_bases[j];
            if (memory_region_size(sysbus_mmio_get_region(htp_ext_r171_bus, j)) != 4) {
                error_report("Unexpected HTP r171 companion slot %u size", j);
                exit(1);
            }
            for (unsigned b = 0; b < 4; b++) {
                if (memory_region_present(get_system_memory(), base + b)) {
                    error_report("HTP r171 slot %u occupied at +%u", j, b);
                    exit(1);
                }
            }
            sysbus_mmio_map(htp_ext_r171_bus, j, base);
        }
        /* r105: independent read-only F493 counter windows; the F493 config windows are unchanged. */
        DeviceState *f493_counter = qdev_new("a7c2-cp-f493-counter");
        SysBusDevice *f493_counter_bus = SYS_BUS_DEVICE(f493_counter);
        sysbus_realize_and_unref(f493_counter_bus, &error_fatal);
        sysbus_mmio_map(f493_counter_bus, 0, 0xf48300e0);
        sysbus_mmio_map(f493_counter_bus, 1, 0xf48400e0);
        sysbus_mmio_map(f493_counter_bus, 2, 0xf48500e0);
        DeviceState *f55a_word = qdev_new("a7c2-cp-f55a-word");
        SysBusDevice *f55a_bus = SYS_BUS_DEVICE(f55a_word);
        sysbus_realize_and_unref(f55a_bus, &error_fatal);
        const hwaddr f55a_base = 0xf55a1214;
        unsigned reject_bytes = memory_region_size(sysbus_mmio_get_region(f55a_bus, 1));
        if (reject_bytes != 7) {
            error_report("Unexpected F55A rejection prefix size");
            exit(1);
        }
        sysbus_mmio_map(f55a_bus, 0, f55a_base);
        for (unsigned lane = 0; lane < 4; lane++) {
            if (!memory_region_present(get_system_memory(), f55a_base + lane)) {
                error_report("Missing F55A target lane %u", lane);
                exit(1);
            }
        }
        for (unsigned i = 1; i <= reject_bytes; i++) {
            if (memory_region_present(get_system_memory(), f55a_base - i)) {
                error_report("F55A prefix occupied at base minus %u", i);
                exit(1);
            }
        }
        sysbus_mmio_map(f55a_bus, 1, f55a_base - reject_bytes);
        fprintf(stderr, "CP_F55A_PREFIX vacant_bytes=%u target_bytes=4 reject_only=1\\n", reject_bytes);
        const unsigned jpeg_last = native_link_enabled("cp") ? 4 : 0;
        for (unsigned bank = 1; bank <= jpeg_last; bank++) {
            const hwaddr base = 0xf55a1214 + bank * 0x10000;
            DeviceState *word = qdev_new("a7c2-cp-f55a-word");
            SysBusDevice *bus = SYS_BUS_DEVICE(word);
            qdev_prop_set_uint8(word, "jpeg-bank", bank);
            sysbus_realize_and_unref(bus, &error_fatal);
            if (memory_region_size(sysbus_mmio_get_region(bus, 0)) != 4 ||
                memory_region_size(sysbus_mmio_get_region(bus, 1)) != 7) {
                error_report("Unexpected JPEG_R%u word or rejection prefix size", bank);
                exit(1);
            }
            for (unsigned i = 0; i < 11; i++) {
                if (memory_region_present(get_system_memory(), base - 7 + i)) {
                    error_report("JPEG_R%u region occupied at prefix plus %u", bank, i);
                    exit(1);
                }
            }
            sysbus_mmio_map(bus, 0, base);
            sysbus_mmio_map(bus, 1, base - 7);
            fprintf(stderr, "CP_F55%c_PREFIX vacant_bytes=7 target_bytes=4 reject_only=1\\n", 'A' + bank);
        }
        if (p2s_profile) {
            const hwaddr base = 0xf48008fd;
            SysBusDevice *p2s = SYS_BUS_DEVICE(qdev_new("a7c2-cp-p2s-config"));
            sysbus_realize_and_unref(p2s, &error_fatal);
            if (memory_region_size(sysbus_mmio_get_region(p2s, 0)) != 15) {
                error_report("Unexpected P2S configuration extent");
                exit(1);
            }
            for (unsigned i = 0; i < 15; i++) {
                if (memory_region_present(get_system_memory(), base + i)) {
                    error_report("P2S configuration region occupied at +%u", i);
                    exit(1);
                }
            }
            sysbus_mmio_map(p2s, 0, base);
            fprintf(stderr, "CP_P2S profile=%s prefix=7 pending=0 irq=0 physical_reset_known=0\\n", p2s_profile);
        }
        /* r81: independent F493 0xec word; e4/e8 and neighbours are deliberately not mapped. */
        DeviceState *f493 = qdev_new("a7c2-cp-f493-config");
        SysBusDevice *f493_bus = SYS_BUS_DEVICE(f493);
        sysbus_realize_and_unref(f493_bus, &error_fatal);
        sysbus_mmio_map(f493_bus, 0, 0xf49300ec);
        /* r82: e4/e8 are independent exact windows of the same device; ec is unchanged. */
        sysbus_mmio_map(f493_bus, 1, 0xf49300e4);
        sysbus_mmio_map(f493_bus, 2, 0xf49300e8);
        /* r83/r84/r85: bank0/bank1/bank2 +0x100/+0xf8; bank3 and other offsets stay unmapped. */
        sysbus_mmio_map(f493_bus, 3, 0xf4830100);
        sysbus_mmio_map(f493_bus, 4, 0xf48300f8);
        sysbus_mmio_map(f493_bus, 5, 0xf4840100);
        sysbus_mmio_map(f493_bus, 6, 0xf48400f8);
        sysbus_mmio_map(f493_bus, 7, 0xf4850100);
        sysbus_mmio_map(f493_bus, 8, 0xf48500f8);
        /* r106: independent B-channel7 high/low last-write words; no timer/compare/IRQ state. */
        sysbus_mmio_map(f493_bus, 9, 0xf483014c);
        sysbus_mmio_map(f493_bus, 10, 0xf4830148);
        if (native_link_enabled("cp")) {
            const hwaddr a3_words[] = { 0xf485004c, 0xf48500b0, 0xf483004c, 0xf48300b4, 0xf4840058, 0xf48400d8 };
            for (unsigned i = 0; i < ARRAY_SIZE(a3_words); i++) {
                if (i == 2) {
                    continue;  // bank0_a3_select and bank0_054 share one non-overlapping region below
                }
                hwaddr start = a3_words[i] - 7;
                if (memory_region_size(sysbus_mmio_get_region(f493_bus, 11 + i)) != 11) {
                    error_report("Unexpected F493 A3 window size");
                    exit(1);
                }
                for (unsigned j = 0; j < 11; j++) {
                    if (memory_region_present(get_system_memory(), start + j)) {
                        error_report("F493 A3 slot %u occupied at +%u", i, j);
                        exit(1);
                    }
                }
                sysbus_mmio_map(f493_bus, 11 + i, start);
            }
            const hwaddr bank0_a3_start = 0xf4830045;
            if (memory_region_size(sysbus_mmio_get_region(f493_bus, 13)) != 0x13) {
                error_report("Unexpected shared bank0 A3 window size");
                exit(1);
            }
            for (unsigned j = 0; j < 0x13; j++) {
                if (memory_region_present(get_system_memory(), bank0_a3_start + j)) {
                    error_report("Shared bank0 A3 region occupied at +%u", j);
                    exit(1);
                }
            }
            sysbus_mmio_map(f493_bus, 13, bank0_a3_start);
        }
        /* r122: F493 bank control/status last-written-intent test shim; no IRQ. */
        DeviceState *f493_bankctl = qdev_new("a7c2-cp-f493-bankctl");
        SysBusDevice *f493_bankctl_bus = SYS_BUS_DEVICE(f493_bankctl);
        sysbus_realize_and_unref(f493_bankctl_bus, &error_fatal);
        const hwaddr f493_bankctl_words[] = {
            0xf4830004, 0xf4830008, 0xf483000c, 0xf4830010, 0xf48300f4, 0xf48300fc,
            0xf4840004, 0xf4840008, 0xf484000c, 0xf4840010, 0xf48400f4, 0xf48400fc,
            0xf4850004, 0xf4850008, 0xf485000c, 0xf4850010, 0xf48500f4, 0xf48500fc,
        };
        if (memory_region_size(sysbus_mmio_get_region(f493_bankctl_bus, 0)) != 4) {
            error_report("Unexpected F493 bankctl window size");
            exit(1);
        }
        for (unsigned i = 0; i < ARRAY_SIZE(f493_bankctl_words); i++) {
            if (memory_region_present(get_system_memory(), f493_bankctl_words[i])) {
                error_report("F493 bankctl window occupied at index %u", i);
                exit(1);
            }
            sysbus_mmio_map(f493_bankctl_bus, i, f493_bankctl_words[i]);
        }
        DeviceState *scu = qdev_new("a7c2-cp-scu");
        for (unsigned bank = 0; bank < 5; bank++) {
            char property[8];
            snprintf(property, sizeof(property), "i2c%u", bank);
            object_property_set_link(OBJECT(scu), property, OBJECT(dw[bank]), &error_fatal);
        }
        object_property_set_link(OBJECT(scu), "dma0", OBJECT(dma[0]), &error_fatal);
        object_property_set_link(OBJECT(scu), "dma1", OBJECT(dma[1]), &error_fatal);
        object_property_set_link(OBJECT(scu), "dma2", OBJECT(pl080_router[0]), &error_fatal);
        object_property_set_link(OBJECT(scu), "dma3", OBJECT(pl080_router[1]), &error_fatal);
        object_property_set_link(OBJECT(scu), "watchdog", OBJECT(cp_wdt), &error_fatal);
        for (unsigned bank = 0; bank < 6; bank++) {
            char property[8];
            snprintf(property, sizeof(property), "tpu%u", bank);
            object_property_set_link(OBJECT(scu), property, OBJECT(tpu[bank]), &error_fatal);
        }
        SysBusDevice *bus = SYS_BUS_DEVICE(scu);
        sysbus_realize_and_unref(bus, &error_fatal);
        for (unsigned group = 0; group < 9; group++) {
            sysbus_mmio_map(bus, group, 0xf1388000 + group * 0x10);
        }
        /* USER_TSK_INIT2 accesses observed ch35, ch32, ch16 and ch21. */
        sysbus_mmio_map(bus, 14, 0xf1388230);
        sysbus_mmio_map(bus, 15, 0xf1388200);
        sysbus_mmio_map(bus, 16, 0xf1388100);
        sysbus_mmio_map(bus, 17, 0xf1388150);
        const unsigned reset_group[] = {0,1,2,3,5};
        for (unsigned i = 0; i < 5; i++) {
            /* SRST4 is composed separately; WDT_MISC remains with its owner. */
            memory_region_add_subregion_overlap(get_system_memory(),
                0xf1388300 + reset_group[i] * 0x10,
                sysbus_mmio_get_region(bus, 9 + i), 2);
            sysbus_mmio_map(bus, 18 + i, 0xf1012000 + i * 0x1000);
        }
        for (unsigned i = 0; i < 4; i++) {
            sysbus_mmio_map(bus, 23 + i, 0xf1056000 + i * 0x1000);
        }
        memory_region_add_subregion_overlap(get_system_memory(), 0xf1388340,
            sysbus_mmio_get_region(bus, 27), 2);
        /* CP DFS selector: SCU+0xf48, not the AP selector at SCU+0xf50. */
        sysbus_mmio_map(bus, 28, 0xf1388f48);
        /* r60-observed original CP CLK ch34; appended region index 29. */
        sysbus_mmio_map(bus, 29, 0xf1388220);
        /* r61-observed original CP PLL word 9; appended region index 30. */
        sysbus_mmio_map(bus, 30, 0xf1388124);
        /* r86 candidate CLKSEL(5), appended as index31. */
        sysbus_mmio_map(bus, 31, 0xf1388250);
        /* r90/r91: independent SCU A state words; B1/B5 and every other SCU state word stay unmapped. */
        DeviceState *scu_state_a = qdev_new("a7c2-cp-scu-state-a");
        SysBusDevice *scu_state_a_bus = SYS_BUS_DEVICE(scu_state_a);
        sysbus_realize_and_unref(scu_state_a_bus, &error_fatal);
        sysbus_mmio_map(scu_state_a_bus, 0, 0xf1388990);
        /* r91: port1-bit5 A is index1 (bit1 A absolute address and behaviour unchanged). */
        sysbus_mmio_map(scu_state_a_bus, 1, 0xf13889c0);
        /* r92: independent write-only SRST_MISC CLR; all reads, DATA/SET/LOGIC and neighbours stay rejected. */
        DeviceState *srst_misc_clr = qdev_new("a7c2-cp-srst-misc-clr");
        SysBusDevice *srst_misc_clr_bus = SYS_BUS_DEVICE(srst_misc_clr);
        sysbus_realize_and_unref(srst_misc_clr_bus, &error_fatal);
        sysbus_mmio_map(srst_misc_clr_bus, 0, 0xf1388368);
        /* r93: independent ADC bank0 CLKCTL configuration latch (aligned halfword only); status words stay unmapped. */
        DeviceState *adc_clkctl = qdev_new("a7c2-cp-adc-clkctl");
        SysBusDevice *adc_clkctl_bus = SYS_BUS_DEVICE(adc_clkctl);
        sysbus_realize_and_unref(adc_clkctl_bus, &error_fatal);
        sysbus_mmio_map(adc_clkctl_bus, 0, 0xf1040000);  /* bank0 page; eight aligned-halfword configuration words */
        sysbus_mmio_map(adc_clkctl_bus, 1, 0xf1041000);  /* bank1 independent page; state never shared with bank0 */
        /* r87/r88/r89: independent GPIO1 FUNC (0xf101e030), DIR (0xf101e000) and INEN (0xf101e020) 4-byte opaque latches; not part of SCU/HTP/F493 or GPIO18. */
        DeviceState *gpio1_func = qdev_new("a7c2-cp-gpio1-func");
        SysBusDevice *gpio1_func_bus = SYS_BUS_DEVICE(gpio1_func);
        sysbus_realize_and_unref(gpio1_func_bus, &error_fatal);
        /* r87 FUNC is index1 (absolute address unchanged); r88 DIR is index0; r89 INEN is index2. */
        sysbus_mmio_map(gpio1_func_bus, 0, 0xf101e000);
        sysbus_mmio_map(gpio1_func_bus, 1, 0xf101e030);
        sysbus_mmio_map(gpio1_func_bus, 2, 0xf101e020);
        Clock *uart_clock = clock_new(OBJECT(mch), "cp-functional-uart-clock");
        clock_set_hz(uart_clock, 12000000);
        for (unsigned i = 0; i < 5; i++) {
            char name[24];
            snprintf(name, sizeof(name), "cp-uart%u", i);
            Chardev *chr = qemu_chr_find(name);
            if (!chr) {
                chr = qemu_chr_new(name, "null", NULL);
            }
            if (!chr) {
                error_report("Cannot create CP UART backend");
                exit(1);
            }
            DeviceState *uart = qdev_new(TYPE_PL011);
            qdev_prop_set_chr(uart, "chardev", chr);
            qdev_connect_clock_in(uart, "clk", uart_clock);
            SysBusDevice *uart_bus = SYS_BUS_DEVICE(uart);
            sysbus_realize_and_unref(uart_bus, &error_fatal);
            sysbus_mmio_map(uart_bus, 0, 0xf1000000 + i * 0x1000);
            /* CP UART IRQ identity is not established; polling/TX still work. */
        }
    }
'''


def sha(data):return hashlib.sha256(data).hexdigest()


def once(text,old,new):
    if text.count(old)!=1:raise ValueError('Unknown native link board anchor: '+old[:80])
    return text.replace(old,new)


def target_path(tree,name):
    relative=Path(name)
    if relative.is_absolute() or '..' in relative.parts:
        raise ValueError('Unsafe peripheral source path')
    path=tree
    for part in relative.parts:
        path=path/part
        if path.is_symlink():raise ValueError('Peripheral source path cannot contain symlinks')
    return path


def validate_receipt(proof,inherited):
    if type(proof) is not dict or any(type(proof.get(field)) is not dict for field in
            ('base_sha256','inherited_sources','upstream_sources','sources','runtime_sources','outputs')):
        raise ValueError('Peripheral receipt source tables must be objects')
    destinations={('hw/gpio/notify-qemu.c' if name=='native-notify-qemu.c' else 'hw/misc/a7c2-cp/'+name) for name in FILES}
    destinations.update('hw/misc/a7c2-cp/'+name for name in RUNTIME_SOURCES.values())
    expected_outputs=set(BASES)|destinations
    if (proof.get('schema')!=SCHEMA or proof.get('profile')!=PROFILE or
        proof.get('default_off') is not True or proof.get('parent_stage_sha256') not in PARENT_SHAS or
        proof.get('base_sha256')!=BASES or proof.get('inherited_sources')!=inherited or
        proof.get('upstream_sources')!=UPSTREAM or set(proof.get('sources',{}))!=set(FILES) or
        set(proof.get('runtime_sources',{}))!=set(RUNTIME_SOURCES) or
        set(proof.get('outputs',{}))!=expected_outputs or
        proof.get('native_link_profile')!='virtual-native-ap-cp-link-v1' or proof.get('native_link_default_off') is not True or
        proof.get('component_secure_groups_profile')!='virtual-native-component-gic-groups-v1' or
        proof.get('component_secure_groups_default_off') is not True or
        proof.get('component_secure_groups_base')!=0x0b020000 or proof.get('component_secure_groups_bytes')!=0x40 or
        proof.get('key_gpio_profile')!='virtual-cp-key-gpio-v1' or proof.get('key_gpio_default_off') is not True or
        proof.get('key_gpio_physical_mapping_verified') is not False or
        proof.get('cp_dfs_base')!=0xf1388f48 or proof.get('cp_dfs_bytes')!=0x14 or
        proof.get('cp_dfs_physical_compatible') is not False or proof.get('cp_dfs_clocks_changed') is not False or
        proof.get('htp_reg5d0_base')!=0xf54005d0 or proof.get('htp_reg5d0_bytes')!=4 or
        proof.get('htp_reg5d4_base')!=0xf54005d4 or proof.get('htp_reg5d4_bytes')!=4 or
        proof.get('htp_reg5e0_base')!=0xf54005e0 or proof.get('htp_reg5e0_bytes')!=4 or
        proof.get('htp_reg5e4_base')!=0xf54005e4 or proof.get('htp_reg5e4_bytes')!=4 or
        proof.get('htp_regdd4_base')!=0xf5400dd4 or proof.get('htp_regdd4_bytes')!=4 or
        proof.get('htp_regdd0_base')!=0xf5400dd0 or proof.get('htp_regdd0_bytes')!=4 or
        proof.get('htp_reg5d4_window_base')!=0xf54005c0 or proof.get('htp_reg5d4_window_bytes')!=0x30 or
        proof.get('htp_regdd4_window_base')!=0xf5400dc0 or proof.get('htp_regdd4_window_bytes')!=0x20 or
        proof.get('htp_reg5d0_reset_known') is not False or proof.get('htp_reg5d0_ready_or_ack') is not False or
        proof.get('htp_reg5d4_reset_known') is not False or proof.get('htp_reg5d4_ready_or_ack') is not False or
        proof.get('htp_reg5e0_reset_known') is not False or proof.get('htp_reg5e0_ready_or_ack') is not False or
        proof.get('htp_reg5e4_reset_known') is not False or proof.get('htp_reg5e4_ready_or_ack') is not False or
        proof.get('htp_regdd4_reset_known') is not False or proof.get('htp_regdd4_ready_or_ack') is not False or
        proof.get('htp_regdd0_reset_known') is not False or proof.get('htp_regdd0_ready_or_ack') is not False or
        proof.get('htp_frcrtg2_base')!=0xf5408038 or proof.get('htp_frcrtg2_bytes')!=4 or
        proof.get('htp_frcrtg2_mask')!=0x0001c000 or proof.get('htp_frcrtg2_functional_reset')!=0 or
        proof.get('htp_frcrtg2_window_base')!=0xf5408030 or proof.get('htp_frcrtg2_window_bytes')!=0x10 or
        proof.get('htp_frcrtg2_physical_reset_known') is not False or
        proof.get('htp_frcrtg2_ready_or_ack') is not False or
        proof.get('htp_reg8030_base')!=0xf5408030 or proof.get('htp_reg8030_mask')!=0x02400000 or
        proof.get('htp_reg8030_functional_reset')!=0 or
        proof.get('htp_reg8034_base')!=0xf5408034 or proof.get('htp_reg8034_mask')!=0x01200000 or
        proof.get('htp_reg8034_functional_reset')!=0 or
        proof.get('htp_reg803x_opaque_config') is not True or
        proof.get('htp_reg803x_physical_reset_known') is not False or
        proof.get('htp_reg803x_ready_or_ack') is not False or
        proof.get('htp_mtg_sel_base')!=0xf5411000 or proof.get('htp_mtg_sel_bytes')!=4 or
        proof.get('htp_mtg_sel_mask')!=3 or proof.get('htp_mtg_sel_functional_reset')!=0 or
        proof.get('htp_mtg_sel_window_base')!=0xf5410ff0 or proof.get('htp_mtg_sel_window_bytes')!=0x30 or
        proof.get('htp_mtg_sel_physical_reset_known') is not False or
        proof.get('htp_mtg_sel_ready_or_ack') is not False or
        proof.get('htp_mtg_sel_hd_period_base')!=0xf5411010 or
        proof.get('htp_mtg_sel_hd_period_bytes')!=4 or
        proof.get('htp_mtg_sel_hd_period_reset_known') is not False or
        proof.get('htp_mtg_sel_hd_period_ready_or_ack') is not False or
        proof.get('htp_mtg_sel_24_period_base')!=0xf5411014 or
        proof.get('htp_mtg_sel_24_period_bytes')!=4 or
        proof.get('htp_mtg_sel_24_period_reset_known') is not False or
        proof.get('htp_mtg_sel_24_period_ready_or_ack') is not False or
        proof.get('htp_mtg_ref_det_base')!=0xf5410004 or proof.get('htp_mtg_ref_det_bytes')!=4 or
        proof.get('htp_mtg_ref_det_mask')!=0x000f0f0f or
        proof.get('htp_mtg_ref_det_functional_reset')!=0 or
        proof.get('htp_mtg_ref_det_window_base')!=0xf5410000 or
        proof.get('htp_mtg_ref_det_window_bytes')!=0x20 or
        proof.get('htp_mtg_ref_det_physical_reset_known') is not False or
        proof.get('htp_mtg_ref_det_ready_or_ack') is not False or
        proof.get('htp_mtg_ref_hd_base')!=0xf5410008 or proof.get('htp_mtg_ref_hd_bytes')!=4 or
        proof.get('htp_mtg_ref_hd_reset_known') is not False or
        proof.get('htp_mtg_ref_hd_ready_or_ack') is not False or
        proof.get('htp_mtg_ref_24_base')!=0xf541000c or proof.get('htp_mtg_ref_24_bytes')!=4 or
        proof.get('htp_mtg_ref_24_reset_known') is not False or
        proof.get('htp_mtg_ref_24_ready_or_ack') is not False or
        proof.get('htp_mtg_cdc_recv_sel_base')!=0xf5410210 or
        proof.get('htp_mtg_cdc_recv_sel_bytes')!=4 or
        proof.get('htp_mtg_cdc_recv_sel_mask')!=0xf or
        proof.get('htp_mtg_cdc_recv_sel_functional_reset')!=0 or
        proof.get('htp_mtg_cdc_recv_sel_window_base')!=0xf541020c or
        proof.get('htp_mtg_cdc_recv_sel_window_bytes')!=0x10 or
        proof.get('htp_mtg_cdc_recv_sel_physical_reset_known') is not False or
        proof.get('htp_mtg_cdc_recv_sel_ready_or_ack') is not False or
        proof.get('htp_mtg_cdc_recv_ofst_base')!=0xf5410214 or
        proof.get('htp_mtg_cdc_recv_ofst_bytes')!=4 or
        proof.get('htp_mtg_cdc_recv_ofst_mask')!=0x803fffff or
        proof.get('htp_mtg_cdc_recv_ofst_functional_reset')!=0 or
        proof.get('htp_mtg_cdc_recv_ofst_physical_reset_known') is not False or
        proof.get('htp_mtg_cdc_recv_ofst_ready_or_ack') is not False or
        proof.get('htp_mtg_syn_recv_period_base')!=0xf5410a30 or
        proof.get('htp_mtg_syn_recv_period_bytes')!=4 or
        proof.get('htp_mtg_syn_recv_period_mask')!=0x803fffff or
        proof.get('htp_mtg_syn_recv_period_functional_reset')!=0 or
        proof.get('htp_mtg_syn_recv_period_window_base')!=0xf5410a2c or
        proof.get('htp_mtg_syn_recv_period_window_bytes')!=0x20 or
        proof.get('htp_mtg_syn_recv_period_physical_reset_known') is not False or
        proof.get('htp_mtg_syn_recv_period_ready_or_ack') is not False or
        proof.get('htp_mtg_syn_recv_window_base')!=0xf5410a34 or
        proof.get('htp_mtg_syn_recv_window_bytes')!=4 or
        proof.get('htp_mtg_syn_recv_window_mask')!=0x003fffff or
        proof.get('htp_mtg_syn_recv_window_functional_reset')!=0 or
        proof.get('htp_mtg_syn_recv_window_physical_reset_known') is not False or
        proof.get('htp_mtg_syn_recv_window_ready_or_ack') is not False or
        proof.get('htp_mtg_syn_recv_hsmode_base')!=0xf5410a38 or
        proof.get('htp_mtg_syn_recv_hsmode_bytes')!=4 or
        proof.get('htp_mtg_syn_recv_hsmode_mask')!=0x003f003f or
        proof.get('htp_mtg_syn_recv_hsmode_functional_reset')!=0 or
        proof.get('htp_mtg_syn_recv_hsmode_physical_reset_known') is not False or
        proof.get('htp_mtg_syn_recv_hsmode_ready_or_ack') is not False or
        proof.get('htp_mtg_syn_recv_hsperiod_base')!=0xf5410a3c or
        proof.get('htp_mtg_syn_recv_hsperiod_bytes')!=4 or
        proof.get('htp_mtg_syn_recv_hsperiod_mask')!=0x003fffff or
        proof.get('htp_mtg_syn_recv_hsperiod_functional_reset')!=0 or
        proof.get('htp_mtg_syn_recv_hsperiod_physical_reset_known') is not False or
        proof.get('htp_mtg_syn_recv_hsperiod_ready_or_ack') is not False or
        proof.get('htp_mtg_syn_finv_1_base')!=0xf5410808 or
        proof.get('htp_mtg_syn_finv_1_bytes')!=4 or
        proof.get('htp_mtg_syn_finv_1_mask')!=0x00100000 or
        proof.get('htp_mtg_syn_finv_1_functional_reset')!=0 or
        proof.get('htp_mtg_syn_finv_1_window_base')!=0xf5410808 or
        proof.get('htp_mtg_syn_finv_1_window_bytes')!=0x14 or
        proof.get('htp_mtg_syn_finv_1_physical_reset_known') is not False or
        proof.get('htp_mtg_syn_finv_1_ready_or_ack') is not False or
        proof.get('htp_mtg_syn_async_0_base')!=0xf541080c or
        proof.get('htp_mtg_syn_async_0_bytes')!=4 or
        proof.get('htp_mtg_syn_async_0_mask')!=0x01000000 or
        proof.get('htp_mtg_syn_async_0_functional_reset')!=0 or
        proof.get('htp_mtg_syn_async_0_window_base')!=0xf5410808 or
        proof.get('htp_mtg_syn_async_0_window_bytes')!=0x14 or
        proof.get('htp_mtg_syn_async_0_physical_reset_known') is not False or
        proof.get('htp_mtg_syn_async_0_ready_or_ack') is not False or
        proof.get('htp_mtg_syn_async_1_base')!=0xf5410810 or
        proof.get('htp_mtg_syn_async_1_bytes')!=4 or
        proof.get('htp_mtg_syn_async_1_mask')!=0x00103020 or
        proof.get('htp_mtg_syn_async_1_functional_reset')!=0 or
        proof.get('htp_mtg_syn_async_1_window_base')!=0xf5410808 or
        proof.get('htp_mtg_syn_async_1_window_bytes')!=0x14 or
        proof.get('htp_mtg_syn_async_1_physical_reset_known') is not False or
        proof.get('htp_mtg_syn_async_1_ready_or_ack') is not False or
        proof.get('htp_mtg_syn_async_2_base')!=0xf5410814 or
        proof.get('htp_mtg_syn_async_2_bytes')!=4 or
        proof.get('htp_mtg_syn_async_2_mask')!=0x01010100 or
        proof.get('htp_mtg_syn_async_2_functional_reset')!=0 or
        proof.get('htp_mtg_syn_async_2_window_base')!=0xf5410808 or
        proof.get('htp_mtg_syn_async_2_window_bytes')!=0x14 or
        proof.get('htp_mtg_syn_async_2_physical_reset_known') is not False or
        proof.get('htp_mtg_syn_async_2_ready_or_ack') is not False or
        proof.get('htp_mtg_syn_dmyvbb0_period_base')!=0xf5410900 or
        proof.get('htp_mtg_syn_dmyvbb0_period_bytes')!=4 or
        proof.get('htp_mtg_syn_dmyvbb0_period_mask')!=0x83ffffff or
        proof.get('htp_mtg_syn_dmyvbb0_period_functional_reset')!=0 or
        proof.get('htp_mtg_syn_dmyvbb0_period_window_base')!=0xf54108fc or
        proof.get('htp_mtg_syn_dmyvbb0_period_window_bytes')!=0x18 or
        proof.get('htp_mtg_syn_dmyvbb0_period_physical_reset_known') is not False or
        proof.get('htp_mtg_syn_dmyvbb0_period_ready_or_ack') is not False or
        proof.get('htp_mtg_syn_dmyvbb0_window_base')!=0xf5410904 or
        proof.get('htp_mtg_syn_dmyvbb0_window_bytes')!=4 or
        proof.get('htp_mtg_syn_dmyvbb0_window_mask')!=0x03ffffff or
        proof.get('htp_mtg_syn_dmyvbb0_window_functional_reset')!=0 or
        proof.get('htp_mtg_syn_dmyvbb0_window_window_base')!=0xf54108fc or
        proof.get('htp_mtg_syn_dmyvbb0_window_window_bytes')!=0x18 or
        proof.get('htp_mtg_syn_dmyvbb0_window_physical_reset_known') is not False or
        proof.get('htp_mtg_syn_dmyvbb0_window_ready_or_ack') is not False or
        proof.get('htp_mtg_syn_dmyvbb0_hsmode_base')!=0xf5410908 or
        proof.get('htp_mtg_syn_dmyvbb0_hsmode_bytes')!=4 or
        proof.get('htp_mtg_syn_dmyvbb0_hsmode_mask')!=0x003f003f or
        proof.get('htp_mtg_syn_dmyvbb0_hsmode_functional_reset')!=0 or
        proof.get('htp_mtg_syn_dmyvbb0_hsmode_window_base')!=0xf54108fc or
        proof.get('htp_mtg_syn_dmyvbb0_hsmode_window_bytes')!=0x18 or
        proof.get('htp_mtg_syn_dmyvbb0_hsmode_physical_reset_known') is not False or
        proof.get('htp_mtg_syn_dmyvbb0_hsmode_ready_or_ack') is not False or
        proof.get('htp_mtg_syn_dmyvbb0_hsperiod_base')!=0xf541090c or
        proof.get('htp_mtg_syn_dmyvbb0_hsperiod_bytes')!=4 or
        proof.get('htp_mtg_syn_dmyvbb0_hsperiod_mask')!=0x03ffffff or
        proof.get('htp_mtg_syn_dmyvbb0_hsperiod_functional_reset')!=0 or
        proof.get('htp_mtg_syn_dmyvbb0_hsperiod_window_base')!=0xf54108fc or
        proof.get('htp_mtg_syn_dmyvbb0_hsperiod_window_bytes')!=0x18 or
        proof.get('htp_mtg_syn_dmyvbb0_hsperiod_physical_reset_known') is not False or
        proof.get('htp_mtg_syn_dmyvbb0_hsperiod_ready_or_ack') is not False or
        proof.get('htp_mtg_cdc_abb_sel_base')!=0xf5410200 or
        proof.get('htp_mtg_cdc_abb_sel_bytes')!=4 or
        proof.get('htp_mtg_cdc_abb_sel_mask')!=0xf or
        proof.get('htp_mtg_cdc_abb_sel_functional_reset')!=0 or
        proof.get('htp_mtg_cdc_abb_sel_window_base')!=0xf54101fc or
        proof.get('htp_mtg_cdc_abb_sel_window_bytes')!=0x10 or
        proof.get('htp_mtg_cdc_abb_sel_physical_reset_known') is not False or
        proof.get('htp_mtg_cdc_abb_sel_ready_or_ack') is not False or
        proof.get('htp_mtg_cdc_abb_ofst_base')!=0xf5410204 or
        proof.get('htp_mtg_cdc_abb_ofst_bytes')!=4 or
        proof.get('htp_mtg_cdc_abb_ofst_mask')!=0x803fffff or
        proof.get('htp_mtg_cdc_abb_ofst_functional_reset')!=0 or
        proof.get('htp_mtg_cdc_abb_ofst_physical_reset_known') is not False or
        proof.get('htp_mtg_cdc_abb_ofst_ready_or_ack') is not False or
        proof.get('htp_mtg_cdc_aud_sel_base')!=0xf5410208 or
        proof.get('htp_mtg_cdc_aud_sel_bytes')!=4 or
        proof.get('htp_mtg_cdc_aud_sel_mask')!=0xf or
        proof.get('htp_mtg_cdc_aud_sel_functional_reset')!=0 or
        proof.get('htp_mtg_cdc_aud_sel_window_base')!=0xf54101fc or
        proof.get('htp_mtg_cdc_aud_sel_window_bytes')!=0x10 or
        proof.get('htp_mtg_cdc_aud_sel_physical_reset_known') is not False or
        proof.get('htp_mtg_cdc_aud_sel_ready_or_ack') is not False or
        proof.get('htp_mtg_cdc_aud_ofst_base')!=0xf541020c or
        proof.get('htp_mtg_cdc_aud_ofst_bytes')!=4 or
        proof.get('htp_mtg_cdc_aud_ofst_mask')!=0x803fffff or
        proof.get('htp_mtg_cdc_aud_ofst_functional_reset')!=0 or
        proof.get('htp_mtg_cdc_aud_ofst_window_base')!=0xf541020c or
        proof.get('htp_mtg_cdc_aud_ofst_window_bytes')!=0x10 or
        proof.get('htp_mtg_cdc_aud_ofst_physical_reset_known') is not False or
        proof.get('htp_mtg_cdc_aud_ofst_ready_or_ack') is not False or
        proof.get('htp_mtg_syn_abb_period_base')!=0xf5410a18 or
        proof.get('htp_mtg_syn_abb_period_bytes')!=4 or
        proof.get('htp_mtg_syn_abb_period_mask')!=0x803fffff or
        proof.get('htp_mtg_syn_abb_period_functional_reset')!=0 or
        proof.get('htp_mtg_syn_abb_period_window_base')!=0xf5410a14 or
        proof.get('htp_mtg_syn_abb_period_window_bytes')!=0x10 or
        proof.get('htp_mtg_syn_abb_period_physical_reset_known') is not False or
        proof.get('htp_mtg_syn_abb_period_ready_or_ack') is not False or
        proof.get('htp_mtg_syn_abb_window_base')!=0xf5410a1c or
        proof.get('htp_mtg_syn_abb_window_bytes')!=4 or
        proof.get('htp_mtg_syn_abb_window_mask')!=0x003fffff or
        proof.get('htp_mtg_syn_abb_window_functional_reset')!=0 or
        proof.get('htp_mtg_syn_abb_window_physical_reset_known') is not False or
        proof.get('htp_mtg_syn_abb_window_ready_or_ack') is not False or
        proof.get('htp_mtg_cdc_dmyvbb0_sel_base')!=0xf5410168 or
        proof.get('htp_mtg_cdc_dmyvbb0_sel_bytes')!=4 or
        proof.get('htp_mtg_cdc_dmyvbb0_sel_mask')!=0xf or
        proof.get('htp_mtg_cdc_dmyvbb0_sel_functional_reset')!=0 or
        proof.get('htp_mtg_cdc_dmyvbb0_sel_window_base')!=0xf5410164 or
        proof.get('htp_mtg_cdc_dmyvbb0_sel_window_bytes')!=0x10 or
        proof.get('htp_mtg_cdc_dmyvbb0_sel_physical_reset_known') is not False or
        proof.get('htp_mtg_cdc_dmyvbb0_sel_ready_or_ack') is not False or
        proof.get('htp_mtg_cdc_dmyvbb0_ofst_base')!=0xf541016c or
        proof.get('htp_mtg_cdc_dmyvbb0_ofst_bytes')!=4 or
        proof.get('htp_mtg_cdc_dmyvbb0_ofst_mask')!=0x83ffffff or
        proof.get('htp_mtg_cdc_dmyvbb0_ofst_functional_reset')!=0 or
        proof.get('htp_mtg_cdc_dmyvbb0_ofst_physical_reset_known') is not False or
        proof.get('htp_mtg_cdc_dmyvbb0_ofst_ready_or_ack') is not False or
        proof.get('htp_mtg_cdc_reglt1_sel_base')!=0xf5410250 or
        proof.get('htp_mtg_cdc_reglt1_sel_bytes')!=4 or
        proof.get('htp_mtg_cdc_reglt1_sel_mask')!=0xf or
        proof.get('htp_mtg_cdc_reglt1_sel_functional_reset')!=0 or
        proof.get('htp_mtg_cdc_reglt1_sel_window_base')!=0xf541024c or
        proof.get('htp_mtg_cdc_reglt1_sel_window_bytes')!=0x10 or
        proof.get('htp_mtg_cdc_reglt1_sel_physical_reset_known') is not False or
        proof.get('htp_mtg_cdc_reglt1_sel_ready_or_ack') is not False or
        proof.get('htp_mtg_cdc_reglt1_ofst_base')!=0xf5410254 or
        proof.get('htp_mtg_cdc_reglt1_ofst_bytes')!=4 or
        proof.get('htp_mtg_cdc_reglt1_ofst_mask')!=0x83ffffff or
        proof.get('htp_mtg_cdc_reglt1_ofst_functional_reset')!=0 or
        proof.get('htp_mtg_cdc_reglt1_ofst_physical_reset_known') is not False or
        proof.get('htp_mtg_cdc_reglt1_ofst_ready_or_ack') is not False or
        proof.get('htp_mtg_syn_reglt1_period_base')!=0xf5410a98 or
        proof.get('htp_mtg_syn_reglt1_period_bytes')!=4 or
        proof.get('htp_mtg_syn_reglt1_period_mask')!=0x83ffffff or
        proof.get('htp_mtg_syn_reglt1_period_functional_reset')!=0 or
        proof.get('htp_mtg_syn_reglt1_period_window_base')!=0xf5410a94 or
        proof.get('htp_mtg_syn_reglt1_period_window_bytes')!=0x10 or
        proof.get('htp_mtg_syn_reglt1_period_physical_reset_known') is not False or
        proof.get('htp_mtg_syn_reglt1_period_ready_or_ack') is not False or
        proof.get('htp_mtg_syn_reglt1_window_base')!=0xf5410a9c or
        proof.get('htp_mtg_syn_reglt1_window_bytes')!=4 or
        proof.get('htp_mtg_syn_reglt1_window_mask')!=0x03ffffff or
        proof.get('htp_mtg_syn_reglt1_window_functional_reset')!=0 or
        proof.get('htp_mtg_syn_reglt1_window_physical_reset_known') is not False or
        proof.get('htp_mtg_syn_reglt1_window_ready_or_ack') is not False or
        proof.get('htp_mtg_syn_finv_0_base')!=0xf5410804 or
        proof.get('htp_mtg_syn_finv_0_bytes')!=4 or
        proof.get('htp_mtg_syn_finv_0_mask')!=0x10000000 or
        proof.get('htp_mtg_syn_finv_0_functional_reset')!=0 or
        proof.get('htp_mtg_syn_finv_0_window_base')!=0xf5410804 or
        proof.get('htp_mtg_syn_finv_0_window_bytes')!=4 or
        proof.get('htp_mtg_syn_finv_0_physical_reset_known') is not False or
        proof.get('htp_mtg_syn_finv_0_ready_or_ack') is not False or
        proof.get('htp_mtg_syn_aud_period_base')!=0xf5410a20 or
        proof.get('htp_mtg_syn_aud_period_bytes')!=4 or
        proof.get('htp_mtg_syn_aud_period_mask')!=0x003fffff or
        proof.get('htp_mtg_syn_aud_period_functional_reset')!=0 or
        proof.get('htp_mtg_syn_aud_period_window_base')!=0xf5410a14 or
        proof.get('htp_mtg_syn_aud_period_window_bytes')!=0x10 or
        proof.get('htp_mtg_syn_aud_period_physical_reset_known') is not False or
        proof.get('htp_mtg_syn_aud_period_ready_or_ack') is not False or
        proof.get('htp_mtg_syn_aud_window_base')!=0xf5410a24 or
        proof.get('htp_mtg_syn_aud_window_bytes')!=4 or
        proof.get('htp_mtg_syn_aud_window_mask')!=0x003fffff or
        proof.get('htp_mtg_syn_aud_window_functional_reset')!=0 or
        proof.get('htp_mtg_syn_aud_window_window_base')!=0xf5410a24 or
        proof.get('htp_mtg_syn_aud_window_window_bytes')!=8 or
        proof.get('htp_mtg_syn_aud_window_physical_reset_known') is not False or
        proof.get('htp_mtg_syn_aud_window_ready_or_ack') is not False or
        proof.get('htp_mtg_syn_aud_halfperiod_base')!=0xf5410a28 or
        proof.get('htp_mtg_syn_aud_halfperiod_bytes')!=4 or
        proof.get('htp_mtg_syn_aud_halfperiod_mask')!=0x003fffff or
        proof.get('htp_mtg_syn_aud_halfperiod_functional_reset')!=0 or
        proof.get('htp_mtg_syn_aud_halfperiod_window_base')!=0xf5410a24 or
        proof.get('htp_mtg_syn_aud_halfperiod_window_bytes')!=8 or
        proof.get('htp_mtg_syn_aud_halfperiod_physical_reset_known') is not False or
        proof.get('htp_mtg_syn_aud_halfperiod_ready_or_ack') is not False or
        proof.get('htp_mtg_cdc_dmyvbb3_sel_base')!=0xf5410180 or
        proof.get('htp_mtg_cdc_dmyvbb3_sel_bytes')!=4 or
        proof.get('htp_mtg_cdc_dmyvbb3_sel_mask')!=0xf or
        proof.get('htp_mtg_cdc_dmyvbb3_sel_functional_reset')!=0 or
        proof.get('htp_mtg_cdc_dmyvbb3_sel_window_base')!=0xf5410180 or
        proof.get('htp_mtg_cdc_dmyvbb3_sel_window_bytes')!=8 or
        proof.get('htp_mtg_cdc_dmyvbb3_sel_physical_reset_known') is not False or
        proof.get('htp_mtg_cdc_dmyvbb3_sel_ready_or_ack') is not False or
        proof.get('htp_mtg_cdc_dmyvbb3_ofst_base')!=0xf5410184 or
        proof.get('htp_mtg_cdc_dmyvbb3_ofst_bytes')!=4 or
        proof.get('htp_mtg_cdc_dmyvbb3_ofst_mask')!=0x83ffffff or
        proof.get('htp_mtg_cdc_dmyvbb3_ofst_functional_reset')!=0 or
        proof.get('htp_mtg_cdc_dmyvbb3_ofst_window_base')!=0xf5410180 or
        proof.get('htp_mtg_cdc_dmyvbb3_ofst_window_bytes')!=8 or
        proof.get('htp_mtg_cdc_dmyvbb3_ofst_physical_reset_known') is not False or
        proof.get('htp_mtg_cdc_dmyvbb3_ofst_ready_or_ack') is not False or
        proof.get('htp_mtg_syn_dmyvbb3_period_base')!=0xf5410930 or
        proof.get('htp_mtg_syn_dmyvbb3_period_bytes')!=4 or
        proof.get('htp_mtg_syn_dmyvbb3_period_mask')!=0x83ffffff or
        proof.get('htp_mtg_syn_dmyvbb3_period_functional_reset')!=0 or
        proof.get('htp_mtg_syn_dmyvbb3_period_window_base')!=0xf5410930 or
        proof.get('htp_mtg_syn_dmyvbb3_period_window_bytes')!=16 or
        proof.get('htp_mtg_syn_dmyvbb3_period_physical_reset_known') is not False or
        proof.get('htp_mtg_syn_dmyvbb3_period_ready_or_ack') is not False or
        proof.get('htp_mtg_syn_dmyvbb3_window_base')!=0xf5410934 or
        proof.get('htp_mtg_syn_dmyvbb3_window_bytes')!=4 or
        proof.get('htp_mtg_syn_dmyvbb3_window_mask')!=0x03ffffff or
        proof.get('htp_mtg_syn_dmyvbb3_window_functional_reset')!=0 or
        proof.get('htp_mtg_syn_dmyvbb3_window_window_base')!=0xf5410930 or
        proof.get('htp_mtg_syn_dmyvbb3_window_window_bytes')!=16 or
        proof.get('htp_mtg_syn_dmyvbb3_window_physical_reset_known') is not False or
        proof.get('htp_mtg_syn_dmyvbb3_window_ready_or_ack') is not False or
        proof.get('htp_mtg_syn_dmyvbb3_hsmode_base')!=0xf5410938 or
        proof.get('htp_mtg_syn_dmyvbb3_hsmode_bytes')!=4 or
        proof.get('htp_mtg_syn_dmyvbb3_hsmode_mask')!=0x003f003f or
        proof.get('htp_mtg_syn_dmyvbb3_hsmode_functional_reset')!=0 or
        proof.get('htp_mtg_syn_dmyvbb3_hsmode_window_base')!=0xf5410930 or
        proof.get('htp_mtg_syn_dmyvbb3_hsmode_window_bytes')!=16 or
        proof.get('htp_mtg_syn_dmyvbb3_hsmode_physical_reset_known') is not False or
        proof.get('htp_mtg_syn_dmyvbb3_hsmode_ready_or_ack') is not False or
        proof.get('htp_mtg_syn_dmyvbb3_hsperiod_base')!=0xf541093c or
        proof.get('htp_mtg_syn_dmyvbb3_hsperiod_bytes')!=4 or
        proof.get('htp_mtg_syn_dmyvbb3_hsperiod_mask')!=0x03ffffff or
        proof.get('htp_mtg_syn_dmyvbb3_hsperiod_functional_reset')!=0 or
        proof.get('htp_mtg_syn_dmyvbb3_hsperiod_window_base')!=0xf5410930 or
        proof.get('htp_mtg_syn_dmyvbb3_hsperiod_window_bytes')!=16 or
        proof.get('htp_mtg_syn_dmyvbb3_hsperiod_physical_reset_known') is not False or
        proof.get('htp_mtg_syn_dmyvbb3_hsperiod_ready_or_ack') is not False or
        proof.get('htp_mtg_group_count')!=10 or
        proof.get('htp_mtg_group_sel_window_base')!=0xf5410118 or
        proof.get('htp_mtg_group_sel_window_bytes')!=0x4c or
        proof.get('htp_mtg_group_period_window_base')!=0xf5410858 or
        proof.get('htp_mtg_group_period_window_bytes')!=0xa0 or
        proof.get('htp_mtg_group_g9_ofst_in_dmyvbb0_sel_window') is not True or
        proof.get('htp_mtg_group_finv_1_bits')!=0 or
        proof.get('htp_mtg_group_async_1_bits')!=0x3020 or
        proof.get('htp_mtg_groups')!=HTP_MTG_GROUPS or
        proof.get('htp_mtg_group_physical_reset_known') is not False or
        proof.get('htp_mtg_group_ready_or_ack') is not False or
        proof.get('htp_special_group_count')!=2 or
        proof.get('htp_lnzcv_sel_window_base')!=0xf5410228 or
        proof.get('htp_lnzcv_sel_window_bytes')!=8 or
        proof.get('htp_lnzcv_period_window_base')!=0xf5410a58 or
        proof.get('htp_lnzcv_period_window_bytes')!=8 or
        proof.get('htp_zpd_sel_window_base')!=0xf5410248 or
        proof.get('htp_zpd_sel_window_bytes')!=4 or
        proof.get('htp_zpd_period_window_base')!=0xf5410a88 or
        proof.get('htp_zpd_period_window_bytes')!=0xc or
        proof.get('htp_zpd_ofst_through_reglt1_sel_window') is not True or
        proof.get('htp_zpd_hsperiod_through_reglt1_period_window') is not True or
        proof.get('htp_special_groups')!=HTP_SPECIAL_GROUPS or
        proof.get('htp_special_physical_reset_known') is not False or
        proof.get('htp_special_ready_or_ack') is not False or
        proof.get('htp_bit_table_window_base')!=0xf5410828 or
        proof.get('htp_bit_table_window_bytes')!=0x10 or
        proof.get('htp_bit_table')!=HTP_BIT_TABLE or
        proof.get('htp_bit_table_physical_reset_known') is not False or
        proof.get('htp_bit_table_ready_or_ack') is not False or
        proof.get('htp_mtg_jpeg_iec_syncsel')!=HTP_MTG_JPEG_IEC_SYNCSEL or
        proof.get('htp_ext_r130_property')!=HTP_EXT_R130_PROPERTY or
        proof.get('htp_ext_r130_windows')!=HTP_EXT_R130_WINDOWS or
        proof.get('htp_r130_groups')!=HTP_R130_GROUPS or
        proof.get('htp_ext_r131_property')!=HTP_EXT_R131_PROPERTY or
        proof.get('htp_ext_r131_windows')!=HTP_EXT_R131_WINDOWS or
        proof.get('htp_r131_groups')!=HTP_R131_GROUPS or
        proof.get('htp_ext_r132_property')!=HTP_EXT_R132_PROPERTY or
        proof.get('htp_ext_r132_windows')!=HTP_EXT_R132_WINDOWS or
        proof.get('htp_r132_groups')!=HTP_R132_GROUPS or
        proof.get('htp_ext_r133_property')!=HTP_EXT_R133_PROPERTY or
        proof.get('htp_ext_r133_windows')!=HTP_EXT_R133_WINDOWS or
        proof.get('htp_r133_groups')!=HTP_R133_GROUPS or
        proof.get('htp_ext_r134_property')!=HTP_EXT_R134_PROPERTY or
        proof.get('htp_r134_bank_count')!=HTP_R134_BANK_COUNT or
        proof.get('htp_r134_bank_slots')!=HTP_R134_BANK_SLOTS or
        proof.get('htp_r134_word_count')!=HTP_R134_WORD_COUNT or
        proof.get('htp_r134_window_count')!=HTP_R134_WINDOW_COUNT or
        proof.get('htp_r134_bank_counts')!=HTP_R134_BANK_COUNTS or
        proof.get('htp_ext_r134_banks')!=HTP_EXT_R134_BANKS or
        proof.get('htp_r134_groups')!=HTP_R134_GROUPS or
        proof.get('htp_ext_r136_property')!=HTP_EXT_R136_PROPERTY or
        proof.get('htp_r136_bank_count')!=HTP_R136_BANK_COUNT or
        proof.get('htp_r136_bank_slots')!=HTP_R136_BANK_SLOTS or
        proof.get('htp_r136_word_count')!=HTP_R136_WORD_COUNT or
        proof.get('htp_r136_bank_counts')!=HTP_R136_BANK_COUNTS or
        proof.get('htp_ext_r136_banks')!=HTP_EXT_R136_BANKS or
        proof.get('htp_r136_groups')!=HTP_R136_GROUPS or
        proof.get('htp_ext_r138_property')!=HTP_EXT_R138_PROPERTY or
        proof.get('htp_r138_bank_count')!=HTP_R138_BANK_COUNT or
        proof.get('htp_r138_bank_slots')!=HTP_R138_BANK_SLOTS or
        proof.get('htp_r138_word_count')!=HTP_R138_WORD_COUNT or
        proof.get('htp_r138_bank_counts')!=HTP_R138_BANK_COUNTS or
        proof.get('htp_ext_r138_banks')!=HTP_EXT_R138_BANKS or
        proof.get('htp_r138_groups')!=HTP_R138_GROUPS or
        proof.get('htp_ext_r142_property')!=HTP_EXT_R142_PROPERTY or
        proof.get('htp_r142_bank_count')!=HTP_R142_BANK_COUNT or
        proof.get('htp_r142_bank_slots')!=HTP_R142_BANK_SLOTS or
        proof.get('htp_r142_word_count')!=HTP_R142_WORD_COUNT or
        proof.get('htp_r142_bank_counts')!=HTP_R142_BANK_COUNTS or
        proof.get('htp_ext_r142_banks')!=HTP_EXT_R142_BANKS or
        proof.get('htp_r142_groups')!=HTP_R142_GROUPS or
        proof.get('htp_ext_r144_property')!=HTP_EXT_R144_PROPERTY or
        proof.get('htp_r144_bank_count')!=HTP_R144_BANK_COUNT or
        proof.get('htp_r144_bank_slots')!=HTP_R144_BANK_SLOTS or
        proof.get('htp_r144_word_count')!=HTP_R144_WORD_COUNT or
        proof.get('htp_r144_bank_counts')!=HTP_R144_BANK_COUNTS or
        proof.get('htp_ext_r144_banks')!=HTP_EXT_R144_BANKS or
        proof.get('htp_r144_groups')!=HTP_R144_GROUPS or
        proof.get('htp_ext_r145_property')!=HTP_EXT_R145_PROPERTY or
        proof.get('htp_r145_bank_count')!=HTP_R145_BANK_COUNT or
        proof.get('htp_r145_bank_slots')!=HTP_R145_BANK_SLOTS or
        proof.get('htp_r145_word_count')!=HTP_R145_WORD_COUNT or
        proof.get('htp_r145_bank_counts')!=HTP_R145_BANK_COUNTS or
        proof.get('htp_ext_r145_banks')!=HTP_EXT_R145_BANKS or
        proof.get('htp_r145_groups')!=HTP_R145_GROUPS or
        proof.get('htp_ext_r149_property')!=HTP_EXT_R149_PROPERTY or
        proof.get('htp_r149_bank_count')!=HTP_R149_BANK_COUNT or
        proof.get('htp_r149_bank_slots')!=HTP_R149_BANK_SLOTS or
        proof.get('htp_r149_word_count')!=HTP_R149_WORD_COUNT or
        proof.get('htp_r149_bank_counts')!=HTP_R149_BANK_COUNTS or
        proof.get('htp_ext_r149_banks')!=HTP_EXT_R149_BANKS or
        proof.get('htp_r149_groups')!=HTP_R149_GROUPS or
        proof.get('htp_ext_r151_property')!=HTP_EXT_R151_PROPERTY or
        proof.get('htp_r151_bank_count')!=HTP_R151_BANK_COUNT or
        proof.get('htp_r151_bank_slots')!=HTP_R151_BANK_SLOTS or
        proof.get('htp_r151_word_count')!=HTP_R151_WORD_COUNT or
        proof.get('htp_r151_bank_counts')!=HTP_R151_BANK_COUNTS or
        proof.get('htp_ext_r151_banks')!=HTP_EXT_R151_BANKS or
        proof.get('htp_r151_groups')!=HTP_R151_GROUPS or
        proof.get('htp_ext_r152_property')!=HTP_EXT_R152_PROPERTY or
        proof.get('htp_r152_bank_count')!=HTP_R152_BANK_COUNT or
        proof.get('htp_r152_bank_slots')!=HTP_R152_BANK_SLOTS or
        proof.get('htp_r152_word_count')!=HTP_R152_WORD_COUNT or
        proof.get('htp_r152_bank_counts')!=HTP_R152_BANK_COUNTS or
        proof.get('htp_ext_r152_banks')!=HTP_EXT_R152_BANKS or
        proof.get('htp_r152_groups')!=HTP_R152_GROUPS or
        proof.get('htp_ext_r154_property')!=HTP_EXT_R154_PROPERTY or
        proof.get('htp_r154_bank_count')!=HTP_R154_BANK_COUNT or
        proof.get('htp_r154_bank_slots')!=HTP_R154_BANK_SLOTS or
        proof.get('htp_r154_word_count')!=HTP_R154_WORD_COUNT or
        proof.get('htp_r154_bank_counts')!=HTP_R154_BANK_COUNTS or
        proof.get('htp_ext_r154_banks')!=HTP_EXT_R154_BANKS or
        proof.get('htp_r154_groups')!=HTP_R154_GROUPS or
        proof.get('htp_ext_r156_property')!=HTP_EXT_R156_PROPERTY or
        proof.get('htp_r156_bank_count')!=HTP_R156_BANK_COUNT or
        proof.get('htp_r156_bank_slots')!=HTP_R156_BANK_SLOTS or
        proof.get('htp_r156_word_count')!=HTP_R156_WORD_COUNT or
        proof.get('htp_r156_bank_counts')!=HTP_R156_BANK_COUNTS or
        proof.get('htp_ext_r156_banks')!=HTP_EXT_R156_BANKS or
        proof.get('htp_r156_groups')!=HTP_R156_GROUPS or
        proof.get('htp_ext_r160_property')!=HTP_EXT_R160_PROPERTY or
        proof.get('htp_r160_bank_count')!=HTP_R160_BANK_COUNT or
        proof.get('htp_r160_bank_slots')!=HTP_R160_BANK_SLOTS or
        proof.get('htp_r160_word_count')!=HTP_R160_WORD_COUNT or
        proof.get('htp_r160_bank_counts')!=HTP_R160_BANK_COUNTS or
        proof.get('htp_ext_r160_banks')!=HTP_EXT_R160_BANKS or
        proof.get('htp_r160_groups')!=HTP_R160_GROUPS or
        proof.get('htp_ext_r158_property')!=HTP_EXT_R158_PROPERTY or
        proof.get('htp_r158_bank_count')!=HTP_R158_BANK_COUNT or
        proof.get('htp_r158_bank_slots')!=HTP_R158_BANK_SLOTS or
        proof.get('htp_r158_word_count')!=HTP_R158_WORD_COUNT or
        proof.get('htp_r158_bank_counts')!=HTP_R158_BANK_COUNTS or
        proof.get('htp_ext_r158_banks')!=HTP_EXT_R158_BANKS or
        proof.get('htp_r158_groups')!=HTP_R158_GROUPS or
        proof.get('htp_ext_r157_property')!=HTP_EXT_R157_PROPERTY or
        proof.get('htp_r157_bank_count')!=HTP_R157_BANK_COUNT or
        proof.get('htp_r157_bank_slots')!=HTP_R157_BANK_SLOTS or
        proof.get('htp_r157_word_count')!=HTP_R157_WORD_COUNT or
        proof.get('htp_r157_bank_counts')!=HTP_R157_BANK_COUNTS or
        proof.get('htp_ext_r157_banks')!=HTP_EXT_R157_BANKS or
        proof.get('htp_r157_groups')!=HTP_R157_GROUPS or
        proof.get('htp_ext_r161_property')!=HTP_EXT_R161_PROPERTY or
        proof.get('htp_r161_bank_count')!=HTP_R161_BANK_COUNT or
        proof.get('htp_r161_bank_slots')!=HTP_R161_BANK_SLOTS or
        proof.get('htp_r161_word_count')!=HTP_R161_WORD_COUNT or
        proof.get('htp_r161_bank_counts')!=HTP_R161_BANK_COUNTS or
        proof.get('htp_ext_r161_banks')!=HTP_EXT_R161_BANKS or
        proof.get('htp_r161_groups')!=HTP_R161_GROUPS or
        proof.get('htp_ext_r163_property')!=HTP_EXT_R163_PROPERTY or
        proof.get('htp_r163_bank_count')!=HTP_R163_BANK_COUNT or
        proof.get('htp_r163_bank_slots')!=HTP_R163_BANK_SLOTS or
        proof.get('htp_r163_word_count')!=HTP_R163_WORD_COUNT or
        proof.get('htp_r163_bank_counts')!=HTP_R163_BANK_COUNTS or
        proof.get('htp_ext_r163_banks')!=HTP_EXT_R163_BANKS or
        proof.get('htp_r163_groups')!=HTP_R163_GROUPS or
        proof.get('htp_ext_r164_property')!=HTP_EXT_R164_PROPERTY or
        proof.get('htp_r164_bank_count')!=HTP_R164_BANK_COUNT or
        proof.get('htp_r164_bank_slots')!=HTP_R164_BANK_SLOTS or
        proof.get('htp_r164_word_count')!=HTP_R164_WORD_COUNT or
        proof.get('htp_r164_bank_counts')!=HTP_R164_BANK_COUNTS or
        proof.get('htp_ext_r164_banks')!=HTP_EXT_R164_BANKS or
        proof.get('htp_r164_groups')!=HTP_R164_GROUPS or
        proof.get('htp_ext_r165_property')!=HTP_EXT_R165_PROPERTY or
        proof.get('htp_r165_bank_count')!=HTP_R165_BANK_COUNT or
        proof.get('htp_r165_bank_slots')!=HTP_R165_BANK_SLOTS or
        proof.get('htp_r165_word_count')!=HTP_R165_WORD_COUNT or
        proof.get('htp_r165_bank_counts')!=HTP_R165_BANK_COUNTS or
        proof.get('htp_ext_r165_banks')!=HTP_EXT_R165_BANKS or
        proof.get('htp_r165_groups')!=HTP_R165_GROUPS or
        proof.get('htp_ext_r168_property')!=HTP_EXT_R168_PROPERTY or
        proof.get('htp_r168_bank_count')!=HTP_R168_BANK_COUNT or
        proof.get('htp_r168_bank_slots')!=HTP_R168_BANK_SLOTS or
        proof.get('htp_r168_word_count')!=HTP_R168_WORD_COUNT or
        proof.get('htp_r168_bank_counts')!=HTP_R168_BANK_COUNTS or
        proof.get('htp_ext_r168_banks')!=HTP_EXT_R168_BANKS or
        proof.get('htp_r168_groups')!=HTP_R168_GROUPS or
        proof.get('htp_ext_r166_property')!=HTP_EXT_R166_PROPERTY or
        proof.get('htp_r166_bank_count')!=HTP_R166_BANK_COUNT or
        proof.get('htp_r166_bank_slots')!=HTP_R166_BANK_SLOTS or
        proof.get('htp_r166_word_count')!=HTP_R166_WORD_COUNT or
        proof.get('htp_r166_bank_counts')!=HTP_R166_BANK_COUNTS or
        proof.get('htp_ext_r166_banks')!=HTP_EXT_R166_BANKS or
        proof.get('htp_r166_groups')!=HTP_R166_GROUPS or
        proof.get('htp_ext_r169_property')!=HTP_EXT_R169_PROPERTY or
        proof.get('htp_r169_bank_count')!=HTP_R169_BANK_COUNT or
        proof.get('htp_r169_bank_slots')!=HTP_R169_BANK_SLOTS or
        proof.get('htp_r169_word_count')!=HTP_R169_WORD_COUNT or
        proof.get('htp_r169_bank_counts')!=HTP_R169_BANK_COUNTS or
        proof.get('htp_ext_r169_banks')!=HTP_EXT_R169_BANKS or
        proof.get('htp_r169_groups')!=HTP_R169_GROUPS or
        proof.get('htp_ext_r170_property')!=HTP_EXT_R170_PROPERTY or
        proof.get('htp_r170_bank_count')!=HTP_R170_BANK_COUNT or
        proof.get('htp_r170_bank_slots')!=HTP_R170_BANK_SLOTS or
        proof.get('htp_r170_word_count')!=HTP_R170_WORD_COUNT or
        proof.get('htp_r170_bank_counts')!=HTP_R170_BANK_COUNTS or
        proof.get('htp_ext_r170_banks')!=HTP_EXT_R170_BANKS or
        proof.get('htp_r170_groups')!=HTP_R170_GROUPS or
        proof.get('htp_ext_r171_property')!=HTP_EXT_R171_PROPERTY or
        proof.get('htp_r171_bank_count')!=HTP_R171_BANK_COUNT or
        proof.get('htp_r171_bank_slots')!=HTP_R171_BANK_SLOTS or
        proof.get('htp_r171_word_count')!=HTP_R171_WORD_COUNT or
        proof.get('htp_r171_bank_counts')!=HTP_R171_BANK_COUNTS or
        proof.get('htp_ext_r171_banks')!=HTP_EXT_R171_BANKS or
        proof.get('htp_r171_groups')!=HTP_R171_GROUPS or
        proof.get('htp_r67_groups')!=HTP_R67_GROUPS or
        proof.get('htp_vph_pnl_sel_window_base')!=0xf54101b8 or proof.get('htp_vph_pnl_sel_window_bytes')!=0x10 or
        proof.get('htp_vph_pnl_period_window_base')!=0xf54109a0 or proof.get('htp_vph_pnl_period_window_bytes')!=0x10 or
        proof.get('htp_dmyvbb1_sel_window_base')!=0xf5410170 or proof.get('htp_dmyvbb1_sel_window_bytes')!=0x10 or
        proof.get('htp_dmyvbb1_period_window_base')!=0xf5410910 or proof.get('htp_dmyvbb1_period_window_bytes')!=0x20 or
        proof.get('htp_fcs_sel_window_base')!=0xf5410240 or proof.get('htp_fcs_sel_window_bytes')!=8 or
        proof.get('htp_fcs_period_window_base')!=0xf5410a80 or proof.get('htp_fcs_period_window_bytes')!=8 or
        proof.get('htp_fcs_5000_window_base')!=0xf5405000 or proof.get('htp_fcs_5000_window_bytes')!=4 or
        proof.get('htp_reg818_mask')!=1 or
        proof.get('htp_r67_physical_reset_known') is not False or
        proof.get('htp_r67_ready_or_ack') is not False or
        proof.get('htp_r68_groups')!=HTP_R68_GROUPS or
        proof.get('htp_r68_covered_by')!=HTP_R68_COVERED_BY or
        proof.get('htp_ext_device')!=HTP_EXT_DEVICE or proof.get('htp_ext_windows')!=HTP_EXT_WINDOWS or
        proof.get('htp_ext_state')!='link:htp' or proof.get('htp_main_regions')!=32 or
        proof.get('htp_r69_groups')!=HTP_R69_GROUPS or
        proof.get('htp_r79_groups')!=HTP_R79_GROUPS or
        proof.get('htp_r80_groups')!=HTP_R80_GROUPS or
        proof.get('htp_r107_groups')!=HTP_R107_GROUPS or
        proof.get('htp_r108_groups')!=HTP_R108_GROUPS or
        proof.get('htp_r104_groups')!=HTP_R104_GROUPS or
        proof.get('f493_config')!=F493_CONFIG or
        proof.get('f493_counter')!=F493_COUNTER or
        proof.get('f493_bankctl')!=F493_BANKCTL or
        proof.get('f55a_word')!=F55A_WORD or proof.get('p2s_config')!=P2S_CONFIG or
        any(proof.get(k)!=word for k,word in JPEG_WORDS.items()) or
        proof.get('scu_clksel5')!=SCU_CLKSEL5 or proof.get('scu_state_a')!=SCU_STATE_A or proof.get('srst_misc_clr')!=SRST_MISC_CLR or proof.get('adc_clkctl')!=ADC_CLKCTL or proof.get('gpio1_func')!=GPIO1_FUNC or
        proof.get('htp_r68_physical_reset_known') is not False or
        proof.get('htp_r68_ready_or_ack') is not False or
        proof.get('p1_spi_component_profile')!='virtual-p1-pl022-component-v1' or
        proof.get('aif_clock') != AIF_CLOCK or
        proof.get('p1_spi_component_default_off') is not True or proof.get('p1_spi_peer_verified') is not False or
        proof.get('p1_dma_max_bytes')!=24*1024*1024 or
        proof.get('ap_gpio_output_readback_profile')!='virtual-native-ap-gpio-output-readback-v1' or
        proof.get('ap_gpio_output_readback_default_off') is not True or
        proof.get('ap_gpio_output_readback_mask')!=0x300 or
        proof.get('ap_gpio_output_source')!='local-port18-wdata-latch' or
        proof.get('ap_gpio_output_physical_readback_verified') is not False or

        any(proof.get(field) is not False for field in ('physical_compatible','virtual_reset_measured','forced_slave_ack','tpu_runtime_supported',
            'pl080_scu_reset_route_verified','native_physical_edge_encoding_verified','native_local_ram_unified'))):
        raise ValueError('Unknown or incomplete CP peripheral stage')
    for name in FILES:
        target = 'hw/gpio/notify-qemu.c' if name=='native-notify-qemu.c' else 'hw/misc/a7c2-cp/'+name
        if (sha(target_path(HERE,name).read_bytes())!=proof['sources'].get(name) or
                proof['outputs'].get(target)!=proof['sources'].get(name)):
            raise ValueError('Peripheral model source or staged copy changed')
    for name,digest in proof['runtime_sources'].items():
        target='hw/misc/a7c2-cp/'+RUNTIME_SOURCES[name]
        if sha(target_path(PRODUCT,name).read_bytes())!=digest or proof['outputs'].get(target)!=digest:
            raise ValueError('Shared runtime model source or staged copy changed')


def stage(tree):
    tree=Path(tree).resolve(strict=True)
    parent_path=tree/'cp-notify-stage.json'
    parent_digest=sha(parent_path.read_bytes())
    if parent_path.is_symlink() or parent_digest not in PARENT_SHAS:
        raise ValueError('Known GPIO parent stage differs')
    parent=json.loads(parent_path.read_text())
    inherited={k:v for k,v in {**parent['inherited_sources'],**parent['outputs'],**UPSTREAM}.items() if k not in BASES}
    for name,digest in inherited.items():
        path=target_path(tree,name)
        if sha(path.read_bytes())!=digest:
            raise ValueError('Inherited/upstream source drift: '+name)
    receipt=target_path(tree,'cp-peripherals-stage.json')
    if receipt.exists():
        proof=json.loads(receipt.read_text())
        if proof.get('parent_stage_sha256')!=parent_digest:
            raise ValueError('Peripheral receipt belongs to a different parent')
        validate_receipt(proof,inherited)
        for name,digest in proof['outputs'].items():
            path=target_path(tree,name)
            if sha(path.read_bytes())!=digest:
                raise ValueError('Staged peripheral source drift')
        return proof
    originals={}
    for name,digest in BASES.items():
        path=target_path(tree,name)
        if sha(path.read_bytes())!=digest:
            raise ValueError('CP peripheral base identity differs: '+name)
        originals[name]=path.read_bytes()
    board=originals['hw/core/null-machine.c'].decode()
    include='#include "hw/core/qdev-properties.h"'
    gate='    if (g_getenv("QEMU_CP_GIC")) {'
    if board.count(ANCHOR)!=1 or board.count(include)!=1 or board.count(gate)!=1:
        raise ValueError('Unknown CP peripheral board anchors')
    board=board.replace(include,include+'\n#include "hw/i2c/designware_i2c.h"\n#include "hw/char/pl011.h"\n#include "hw/core/clock.h"\n#include "hw/core/qdev-clock.h"\n#include "hw/misc/a7c2-cp/native-link-board.h"')
    watchdog_anchor='    if (g_getenv("QEMU_CP_WATCHDOG")) {'
    watchdog_new='        DeviceState *wdt = qdev_new("sony-cp-wdt");'
    if board.count(watchdog_anchor)!=1 or board.count(watchdog_new)!=1:
        raise ValueError('Unknown original watchdog ownership anchors')
    board=board.replace(watchdog_anchor,'    DeviceState *cp_wdt = NULL;\n'+watchdog_anchor)
    board=board.replace(watchdog_new,watchdog_new+'\n        cp_wdt = wdt;')
    board=board.replace(ANCHOR,INSERT+ANCHOR)
    board=board.replace(gate,'''    if (g_getenv("QEMU_CP_BOOT_PERIPHERALS") && !g_getenv("QEMU_CP_GIC")) {
        error_report("CP peripherals require the explicit CP GIC model");
        exit(1);
    }
'''+gate)
    group_anchor='    if (g_getenv("QEMU_CP_TIMERS")) {'
    board=once(board,group_anchor,'''    const char *component_groups = g_getenv("QEMU_NATIVE_COMPONENT_GIC_GROUPS");
    if (component_groups) {
        if (strcmp(component_groups, "virtual-native-component-gic-groups-v1") || !native_link_enabled("cp")) {
            error_report("Unknown component secure GIC group profile");
            exit(1);
        }
        DeviceState *groups = qdev_new("a7c2-component-gic-groups");
        object_property_set_link(OBJECT(groups), "controller", OBJECT(gic), &error_fatal);
        SysBusDevice *groups_bus = SYS_BUS_DEVICE(groups);
        sysbus_realize_and_unref(groups_bus, &error_fatal);
        sysbus_mmio_map(groups_bus, 0, 0x0b020000);
    }
'''+group_anchor)
    board=once(board,'static void cp_attach_gic(MachineState *mch)','static DeviceState *cp_attach_gic(MachineState *mch)')
    board=once(board,'    }\n}\n\nstatic void machine_none_init',
                     '    }\n    return gic;\n}\n\nstatic void machine_none_init')
    board=once(board,'    const char *notify = g_getenv("QEMU_AP_CP_GPIO_LINES");',
                     '''    bool native_link = native_link_enabled("cp");
    const char *key_profile = g_getenv("QEMU_CP_KEY_GPIO_PROFILE");
    if (key_profile && (strcmp(key_profile, "virtual-cp-key-gpio-v1") || !native_link)) {
        error_report("Virtual keyboard GPIO requires explicit native CP profile");
        exit(1);
    }
    DeviceState *notify_device = NULL;
    const char *notify = g_getenv("QEMU_AP_CP_GPIO_LINES");''')
    board=once(board,'        qdev_prop_set_string(dev, "side", side);',
                     '        notify_device = dev;\n        qdev_prop_set_bit(dev, "native-cp-inputs", native_link);\n        qdev_prop_set_bit(dev, "edge-doorbells", native_link);\n        qdev_prop_set_bit(dev, "native-key-inputs", key_profile != NULL);\n        qdev_prop_set_string(dev, "side", side);')
    board=once(board,'        sysbus_mmio_map(bus, 1, 0xf102f000);',
                     '        sysbus_mmio_map(bus, 1, 0xf102f000);\n        if (native_link) {\n            sysbus_mmio_map(bus, 2, 0xf102d000);\n        }')
    oom='''        memory_region_init_ram(oom, NULL, "cp-uipc-oom", 0x101000,
                               &error_fatal);'''
    board=once(board,oom,'''        if (native_link) {
            g_free(oom);
            oom = a7c2_native_local_oom(mch, &error_fatal);
        } else {
'''+oom+'''\n        }''')
    board=once(board,gate,'''    if (native_link) {
        native_link_peer_memory(mch, "cp");
    }
'''+gate)
    board=once(board,'        cp_attach_gic(mch);','''        DeviceState *gic = cp_attach_gic(mch);
        if (native_link && notify_device) {
            /* Original IRQ records EB020c/EB0228 and raw GICD path. */
            sysbus_connect_irq(SYS_BUS_DEVICE(notify_device), 0,
                               qdev_get_gpio_in(gic, 0x122 - 32));
            sysbus_connect_irq(SYS_BUS_DEVICE(notify_device), 1,
                               qdev_get_gpio_in(gic, 0x121 - 32));
            if (key_profile) {
                DeviceState *keys = qdev_new("a7c2-cp-key-gpio");
                object_property_add_child(OBJECT(mch), "native-key-gpio", OBJECT(keys));
                qdev_prop_set_string(keys, "profile", key_profile);
                SysBusDevice *keys_bus = SYS_BUS_DEVICE(keys);
                sysbus_realize_and_unref(keys_bus, &error_fatal);
                const unsigned key_ports[] = {6, 7, 11};
                for (unsigned bank = 0; bank < 3; bank++) {
                    sysbus_mmio_map(keys_bus, bank, 0xf101d000 + key_ports[bank] * 0x1000);
                    qdev_connect_gpio_out_named(keys, "key-17", bank,
                        qdev_get_gpio_in_named(notify_device, "keyboard-input", bank));
                }
                device_cold_reset(keys);
            }
        }''')
    board=once(board,'        if (g_getenv("QEMU_CP_EDMA_DIRECT")) {',
                     (HERE/'native-link-cp.inc').read_text()+'        if (g_getenv("QEMU_CP_EDMA_DIRECT")) {')
    virt=originals['hw/arm/virt.c'].decode()
    virt=once(virt,'#include "qemu/osdep.h"\n','#include "qemu/osdep.h"\n#include "hw/misc/a7c2-cp/native-link-board.h"\n')
    virt=once(virt,'    create_gic(vms, sysmem);\n','    create_gic(vms, sysmem);\n'+(HERE/'native-link-ap.inc').read_text())
    virt=once(virt,'        qdev_prop_set_string(dev, "side", "ap");',
                   '        qdev_prop_set_bit(dev, "edge-doorbells", native_link_enabled("ap"));\n        qdev_prop_set_bit(dev, "native-ap-output-readback", native_link_enabled("ap"));\n        qdev_prop_set_string(dev, "side", "ap");')
    config=originals['hw/arm/Kconfig'].decode()
    config_anchor='config ARM_VIRT\n    bool\n'
    if config.count(config_anchor)!=1:raise ValueError('Unknown ARM_VIRT Kconfig anchor')
    planned={'hw/core/null-machine.c':board.encode(),'hw/arm/virt.c':virt.encode(),
        'hw/arm/Kconfig':config.replace(config_anchor,config_anchor+'    select DESIGNWARE_I2C\n    select PL330\n    select PL080\n    select PL011\n').encode(),
        'hw/misc/meson.build':originals['hw/misc/meson.build']+b"system_ss.add(when: 'CONFIG_ARM_VIRT', if_true: files('a7c2-cp/scu.c', 'a7c2-cp/scu-qemu.c', 'a7c2-cp/scu-state-a-qemu.c', 'a7c2-cp/srst-misc-clr.c', 'a7c2-cp/srst-misc-clr-qemu.c', 'a7c2-cp/adc-clkctl.c', 'a7c2-cp/adc-clkctl-qemu.c', 'a7c2-cp/htp.c', 'a7c2-cp/htp-qemu.c', 'a7c2-cp/f493.c', 'a7c2-cp/f493-qemu.c', 'a7c2-cp/f493-bankctl-qemu.c', 'a7c2-cp/f493-counter-qemu.c', 'a7c2-cp/f55a-word-qemu.c', 'a7c2-cp/p2s-config-qemu.c', 'a7c2-cp/aif-clock-qemu.c', 'a7c2-cp/gpio1-func.c', 'a7c2-cp/gpio1-func-qemu.c', 'a7c2-cp/pl080-route-qemu.c', 'a7c2-cp/tpu.c', 'a7c2-cp/tpu-qemu.c', 'a7c2-cp/native-edma-qemu.c', 'a7c2-cp/native-peer-ram-qemu.c', 'a7c2-cp/registers.c', 'a7c2-cp/lli.c', 'a7c2-cp/sony_atu.c', 'a7c2-cp/atu_core.c', 'a7c2-cp/component-gic-groups-qemu.c', 'a7c2-cp/native-key-gpio-qemu.c'))\n"}
    sources={}
    for name in FILES:
        target='hw/gpio/notify-qemu.c' if name=='native-notify-qemu.c' else 'hw/misc/a7c2-cp/'+name
        if target_path(tree,target).exists() and target not in BASES:raise ValueError('Unowned peripheral destination')
        data=target_path(HERE,name).read_bytes();planned[target]=data;sources[name]=sha(data)
    runtime_sources={}
    for name,filename in RUNTIME_SOURCES.items():
        target='hw/misc/a7c2-cp/'+filename
        if target_path(tree,target).exists():raise ValueError('Unowned shared runtime model destination')
        path=target_path(PRODUCT,name)
        data=path.read_bytes();planned[target]=data;runtime_sources[name]=sha(data)
    backup=tree/'cp-peripherals-before';backup.mkdir()
    for name,data in originals.items():
        path=backup/name;path.parent.mkdir(parents=True,exist_ok=True);path.write_bytes(data)
        if path.read_bytes()!=data:raise ValueError('Peripheral backup readback differs')
    for name,data in planned.items():
        path=target_path(tree,name);path.parent.mkdir(parents=True,exist_ok=True);path.write_bytes(data)
        if path.read_bytes()!=data:raise ValueError('Peripheral source readback differs')
    proof=dict(schema=SCHEMA,profile=PROFILE,default_off=True,aif_clock=AIF_CLOCK,
        parent_stage_sha256=parent_digest,base_sha256=BASES,inherited_sources=inherited,sources=sources,runtime_sources=runtime_sources,
        outputs={name:sha(data) for name,data in planned.items()},upstream_sources=UPSTREAM,
        i2c_bases=[0xf1012000+i*0x1000 for i in range(5)],i2c_intids=list(range(429,434)),
        clock_bits=list(range(18,23)),reset_bits=list(range(24,29)),
        watchdog_original_semantics_preserved=True,shared_srst4_proxy=True,watchdog_misc_shadowed=False,
        cp_dfs_base=0xf1388f48,cp_dfs_bytes=0x14,cp_dfs_physical_compatible=False,cp_dfs_clocks_changed=False,
        htp_reg5d0_base=0xf54005d0,htp_reg5d0_bytes=4,
        htp_reg5d4_base=0xf54005d4,htp_reg5d4_bytes=4,
        htp_reg5e0_base=0xf54005e0,htp_reg5e0_bytes=4,
        htp_reg5e4_base=0xf54005e4,htp_reg5e4_bytes=4,
        htp_regdd4_base=0xf5400dd4,htp_regdd4_bytes=4,
        htp_regdd0_base=0xf5400dd0,htp_regdd0_bytes=4,
        htp_reg5d4_window_base=0xf54005c0,htp_reg5d4_window_bytes=0x30,
        htp_regdd4_window_base=0xf5400dc0,htp_regdd4_window_bytes=0x20,
        htp_reg5d0_reset_known=False,htp_reg5d0_ready_or_ack=False,
        htp_reg5d4_reset_known=False,htp_reg5d4_ready_or_ack=False,
        htp_reg5e0_reset_known=False,htp_reg5e0_ready_or_ack=False,
        htp_reg5e4_reset_known=False,htp_reg5e4_ready_or_ack=False,
        htp_regdd4_reset_known=False,htp_regdd4_ready_or_ack=False,
        htp_regdd0_reset_known=False,htp_regdd0_ready_or_ack=False,
        htp_frcrtg2_base=0xf5408038,htp_frcrtg2_bytes=4,
        htp_frcrtg2_mask=0x0001c000,htp_frcrtg2_functional_reset=0,
        htp_frcrtg2_window_base=0xf5408030,htp_frcrtg2_window_bytes=0x10,
        htp_frcrtg2_physical_reset_known=False,htp_frcrtg2_ready_or_ack=False,
        htp_reg8030_base=0xf5408030,htp_reg8030_mask=0x02400000,htp_reg8030_functional_reset=0,
        htp_reg8034_base=0xf5408034,htp_reg8034_mask=0x01200000,htp_reg8034_functional_reset=0,
        htp_reg803x_opaque_config=True,htp_reg803x_physical_reset_known=False,htp_reg803x_ready_or_ack=False,
        htp_mtg_sel_base=0xf5411000,htp_mtg_sel_bytes=4,
        htp_mtg_sel_mask=3,htp_mtg_sel_functional_reset=0,
        htp_mtg_sel_window_base=0xf5410ff0,htp_mtg_sel_window_bytes=0x30,
        htp_mtg_sel_physical_reset_known=False,htp_mtg_sel_ready_or_ack=False,
        htp_mtg_sel_hd_period_base=0xf5411010,htp_mtg_sel_hd_period_bytes=4,
        htp_mtg_sel_hd_period_reset_known=False,htp_mtg_sel_hd_period_ready_or_ack=False,
        htp_mtg_sel_24_period_base=0xf5411014,htp_mtg_sel_24_period_bytes=4,
        htp_mtg_sel_24_period_reset_known=False,htp_mtg_sel_24_period_ready_or_ack=False,
        htp_mtg_ref_det_base=0xf5410004,htp_mtg_ref_det_bytes=4,
        htp_mtg_ref_det_mask=0x000f0f0f,htp_mtg_ref_det_functional_reset=0,
        htp_mtg_ref_det_window_base=0xf5410000,htp_mtg_ref_det_window_bytes=0x20,
        htp_mtg_ref_det_physical_reset_known=False,htp_mtg_ref_det_ready_or_ack=False,
        htp_mtg_ref_hd_base=0xf5410008,htp_mtg_ref_hd_bytes=4,
        htp_mtg_ref_hd_reset_known=False,htp_mtg_ref_hd_ready_or_ack=False,
        htp_mtg_ref_24_base=0xf541000c,htp_mtg_ref_24_bytes=4,
        htp_mtg_ref_24_reset_known=False,htp_mtg_ref_24_ready_or_ack=False,
        htp_mtg_cdc_recv_sel_base=0xf5410210,htp_mtg_cdc_recv_sel_bytes=4,
        htp_mtg_cdc_recv_sel_mask=0xf,htp_mtg_cdc_recv_sel_functional_reset=0,
        htp_mtg_cdc_recv_sel_window_base=0xf541020c,htp_mtg_cdc_recv_sel_window_bytes=0x10,
        htp_mtg_cdc_recv_sel_physical_reset_known=False,htp_mtg_cdc_recv_sel_ready_or_ack=False,
        htp_mtg_cdc_recv_ofst_base=0xf5410214,htp_mtg_cdc_recv_ofst_bytes=4,
        htp_mtg_cdc_recv_ofst_mask=0x803fffff,htp_mtg_cdc_recv_ofst_functional_reset=0,
        htp_mtg_cdc_recv_ofst_physical_reset_known=False,htp_mtg_cdc_recv_ofst_ready_or_ack=False,
        htp_mtg_syn_recv_period_base=0xf5410a30,htp_mtg_syn_recv_period_bytes=4,
        htp_mtg_syn_recv_period_mask=0x803fffff,htp_mtg_syn_recv_period_functional_reset=0,
        htp_mtg_syn_recv_period_window_base=0xf5410a2c,htp_mtg_syn_recv_period_window_bytes=0x20,
        htp_mtg_syn_recv_period_physical_reset_known=False,htp_mtg_syn_recv_period_ready_or_ack=False,
        htp_mtg_syn_recv_window_base=0xf5410a34,htp_mtg_syn_recv_window_bytes=4,
        htp_mtg_syn_recv_window_mask=0x003fffff,htp_mtg_syn_recv_window_functional_reset=0,
        htp_mtg_syn_recv_window_physical_reset_known=False,htp_mtg_syn_recv_window_ready_or_ack=False,
        htp_mtg_syn_recv_hsmode_base=0xf5410a38,htp_mtg_syn_recv_hsmode_bytes=4,
        htp_mtg_syn_recv_hsmode_mask=0x003f003f,htp_mtg_syn_recv_hsmode_functional_reset=0,
        htp_mtg_syn_recv_hsmode_physical_reset_known=False,htp_mtg_syn_recv_hsmode_ready_or_ack=False,
        htp_mtg_syn_recv_hsperiod_base=0xf5410a3c,htp_mtg_syn_recv_hsperiod_bytes=4,
        htp_mtg_syn_recv_hsperiod_mask=0x003fffff,htp_mtg_syn_recv_hsperiod_functional_reset=0,
        htp_mtg_syn_recv_hsperiod_physical_reset_known=False,htp_mtg_syn_recv_hsperiod_ready_or_ack=False,
        htp_mtg_syn_finv_1_base=0xf5410808,htp_mtg_syn_finv_1_bytes=4,
        htp_mtg_syn_finv_1_mask=0x00100000,htp_mtg_syn_finv_1_functional_reset=0,
        htp_mtg_syn_finv_1_window_base=0xf5410808,htp_mtg_syn_finv_1_window_bytes=0x14,
        htp_mtg_syn_finv_1_physical_reset_known=False,htp_mtg_syn_finv_1_ready_or_ack=False,
        htp_mtg_syn_async_0_base=0xf541080c,htp_mtg_syn_async_0_bytes=4,
        htp_mtg_syn_async_0_mask=0x01000000,htp_mtg_syn_async_0_functional_reset=0,
        htp_mtg_syn_async_0_window_base=0xf5410808,htp_mtg_syn_async_0_window_bytes=0x14,
        htp_mtg_syn_async_0_physical_reset_known=False,htp_mtg_syn_async_0_ready_or_ack=False,
        htp_mtg_syn_async_1_base=0xf5410810,htp_mtg_syn_async_1_bytes=4,
        htp_mtg_syn_async_1_mask=0x00103020,htp_mtg_syn_async_1_functional_reset=0,
        htp_mtg_syn_async_1_window_base=0xf5410808,htp_mtg_syn_async_1_window_bytes=0x14,
        htp_mtg_syn_async_1_physical_reset_known=False,htp_mtg_syn_async_1_ready_or_ack=False,
        htp_mtg_syn_async_2_base=0xf5410814,htp_mtg_syn_async_2_bytes=4,
        htp_mtg_syn_async_2_mask=0x01010100,htp_mtg_syn_async_2_functional_reset=0,
        htp_mtg_syn_async_2_window_base=0xf5410808,htp_mtg_syn_async_2_window_bytes=0x14,
        htp_mtg_syn_async_2_physical_reset_known=False,htp_mtg_syn_async_2_ready_or_ack=False,
        htp_mtg_syn_dmyvbb0_period_base=0xf5410900,htp_mtg_syn_dmyvbb0_period_bytes=4,
        htp_mtg_syn_dmyvbb0_period_mask=0x83ffffff,htp_mtg_syn_dmyvbb0_period_functional_reset=0,
        htp_mtg_syn_dmyvbb0_period_window_base=0xf54108fc,htp_mtg_syn_dmyvbb0_period_window_bytes=0x18,
        htp_mtg_syn_dmyvbb0_period_physical_reset_known=False,htp_mtg_syn_dmyvbb0_period_ready_or_ack=False,
        htp_mtg_syn_dmyvbb0_window_base=0xf5410904,htp_mtg_syn_dmyvbb0_window_bytes=4,
        htp_mtg_syn_dmyvbb0_window_mask=0x03ffffff,htp_mtg_syn_dmyvbb0_window_functional_reset=0,
        htp_mtg_syn_dmyvbb0_window_window_base=0xf54108fc,htp_mtg_syn_dmyvbb0_window_window_bytes=0x18,
        htp_mtg_syn_dmyvbb0_window_physical_reset_known=False,htp_mtg_syn_dmyvbb0_window_ready_or_ack=False,
        htp_mtg_syn_dmyvbb0_hsmode_base=0xf5410908,htp_mtg_syn_dmyvbb0_hsmode_bytes=4,
        htp_mtg_syn_dmyvbb0_hsmode_mask=0x003f003f,htp_mtg_syn_dmyvbb0_hsmode_functional_reset=0,
        htp_mtg_syn_dmyvbb0_hsmode_window_base=0xf54108fc,htp_mtg_syn_dmyvbb0_hsmode_window_bytes=0x18,
        htp_mtg_syn_dmyvbb0_hsmode_physical_reset_known=False,htp_mtg_syn_dmyvbb0_hsmode_ready_or_ack=False,
        htp_mtg_syn_dmyvbb0_hsperiod_base=0xf541090c,htp_mtg_syn_dmyvbb0_hsperiod_bytes=4,
        htp_mtg_syn_dmyvbb0_hsperiod_mask=0x03ffffff,htp_mtg_syn_dmyvbb0_hsperiod_functional_reset=0,
        htp_mtg_syn_dmyvbb0_hsperiod_window_base=0xf54108fc,htp_mtg_syn_dmyvbb0_hsperiod_window_bytes=0x18,
        htp_mtg_syn_dmyvbb0_hsperiod_physical_reset_known=False,htp_mtg_syn_dmyvbb0_hsperiod_ready_or_ack=False,
        htp_mtg_cdc_abb_sel_base=0xf5410200,htp_mtg_cdc_abb_sel_bytes=4,
        htp_mtg_cdc_abb_sel_mask=0xf,htp_mtg_cdc_abb_sel_functional_reset=0,
        htp_mtg_cdc_abb_sel_window_base=0xf54101fc,htp_mtg_cdc_abb_sel_window_bytes=0x10,
        htp_mtg_cdc_abb_sel_physical_reset_known=False,htp_mtg_cdc_abb_sel_ready_or_ack=False,
        htp_mtg_cdc_abb_ofst_base=0xf5410204,htp_mtg_cdc_abb_ofst_bytes=4,
        htp_mtg_cdc_abb_ofst_mask=0x803fffff,htp_mtg_cdc_abb_ofst_functional_reset=0,
        htp_mtg_cdc_abb_ofst_physical_reset_known=False,htp_mtg_cdc_abb_ofst_ready_or_ack=False,
        htp_mtg_cdc_aud_sel_base=0xf5410208,htp_mtg_cdc_aud_sel_bytes=4,
        htp_mtg_cdc_aud_sel_mask=0xf,htp_mtg_cdc_aud_sel_functional_reset=0,
        htp_mtg_cdc_aud_sel_window_base=0xf54101fc,htp_mtg_cdc_aud_sel_window_bytes=0x10,
        htp_mtg_cdc_aud_sel_physical_reset_known=False,htp_mtg_cdc_aud_sel_ready_or_ack=False,
        htp_mtg_cdc_aud_ofst_base=0xf541020c,htp_mtg_cdc_aud_ofst_bytes=4,
        htp_mtg_cdc_aud_ofst_mask=0x803fffff,htp_mtg_cdc_aud_ofst_functional_reset=0,
        htp_mtg_cdc_aud_ofst_window_base=0xf541020c,htp_mtg_cdc_aud_ofst_window_bytes=0x10,
        htp_mtg_cdc_aud_ofst_physical_reset_known=False,htp_mtg_cdc_aud_ofst_ready_or_ack=False,
        htp_mtg_syn_abb_period_base=0xf5410a18,htp_mtg_syn_abb_period_bytes=4,
        htp_mtg_syn_abb_period_mask=0x803fffff,htp_mtg_syn_abb_period_functional_reset=0,
        htp_mtg_syn_abb_period_window_base=0xf5410a14,htp_mtg_syn_abb_period_window_bytes=0x10,
        htp_mtg_syn_abb_period_physical_reset_known=False,htp_mtg_syn_abb_period_ready_or_ack=False,
        htp_mtg_syn_abb_window_base=0xf5410a1c,htp_mtg_syn_abb_window_bytes=4,
        htp_mtg_syn_abb_window_mask=0x003fffff,htp_mtg_syn_abb_window_functional_reset=0,
        htp_mtg_syn_abb_window_physical_reset_known=False,htp_mtg_syn_abb_window_ready_or_ack=False,
        htp_mtg_cdc_dmyvbb0_sel_base=0xf5410168,htp_mtg_cdc_dmyvbb0_sel_bytes=4,
        htp_mtg_cdc_dmyvbb0_sel_mask=0xf,htp_mtg_cdc_dmyvbb0_sel_functional_reset=0,
        htp_mtg_cdc_dmyvbb0_sel_window_base=0xf5410164,htp_mtg_cdc_dmyvbb0_sel_window_bytes=0x10,
        htp_mtg_cdc_dmyvbb0_sel_physical_reset_known=False,htp_mtg_cdc_dmyvbb0_sel_ready_or_ack=False,
        htp_mtg_cdc_dmyvbb0_ofst_base=0xf541016c,htp_mtg_cdc_dmyvbb0_ofst_bytes=4,
        htp_mtg_cdc_dmyvbb0_ofst_mask=0x83ffffff,htp_mtg_cdc_dmyvbb0_ofst_functional_reset=0,
        htp_mtg_cdc_dmyvbb0_ofst_physical_reset_known=False,htp_mtg_cdc_dmyvbb0_ofst_ready_or_ack=False,
        htp_mtg_cdc_reglt1_sel_base=0xf5410250,htp_mtg_cdc_reglt1_sel_bytes=4,
        htp_mtg_cdc_reglt1_sel_mask=0xf,htp_mtg_cdc_reglt1_sel_functional_reset=0,
        htp_mtg_cdc_reglt1_sel_window_base=0xf541024c,htp_mtg_cdc_reglt1_sel_window_bytes=0x10,
        htp_mtg_cdc_reglt1_sel_physical_reset_known=False,htp_mtg_cdc_reglt1_sel_ready_or_ack=False,
        htp_mtg_cdc_reglt1_ofst_base=0xf5410254,htp_mtg_cdc_reglt1_ofst_bytes=4,
        htp_mtg_cdc_reglt1_ofst_mask=0x83ffffff,htp_mtg_cdc_reglt1_ofst_functional_reset=0,
        htp_mtg_cdc_reglt1_ofst_physical_reset_known=False,htp_mtg_cdc_reglt1_ofst_ready_or_ack=False,
        htp_mtg_syn_reglt1_period_base=0xf5410a98,htp_mtg_syn_reglt1_period_bytes=4,
        htp_mtg_syn_reglt1_period_mask=0x83ffffff,htp_mtg_syn_reglt1_period_functional_reset=0,
        htp_mtg_syn_reglt1_period_window_base=0xf5410a94,htp_mtg_syn_reglt1_period_window_bytes=0x10,
        htp_mtg_syn_reglt1_period_physical_reset_known=False,htp_mtg_syn_reglt1_period_ready_or_ack=False,
        htp_mtg_syn_reglt1_window_base=0xf5410a9c,htp_mtg_syn_reglt1_window_bytes=4,
        htp_mtg_syn_reglt1_window_mask=0x03ffffff,htp_mtg_syn_reglt1_window_functional_reset=0,
        htp_mtg_syn_reglt1_window_physical_reset_known=False,htp_mtg_syn_reglt1_window_ready_or_ack=False,
        htp_mtg_syn_finv_0_base=0xf5410804,htp_mtg_syn_finv_0_bytes=4,
        htp_mtg_syn_finv_0_mask=0x10000000,htp_mtg_syn_finv_0_functional_reset=0,
        htp_mtg_syn_finv_0_window_base=0xf5410804,htp_mtg_syn_finv_0_window_bytes=4,
        htp_mtg_syn_finv_0_physical_reset_known=False,htp_mtg_syn_finv_0_ready_or_ack=False,
        htp_mtg_syn_aud_period_base=0xf5410a20,htp_mtg_syn_aud_period_bytes=4,
        htp_mtg_syn_aud_period_mask=0x003fffff,htp_mtg_syn_aud_period_functional_reset=0,
        htp_mtg_syn_aud_period_window_base=0xf5410a14,htp_mtg_syn_aud_period_window_bytes=0x10,
        htp_mtg_syn_aud_period_physical_reset_known=False,htp_mtg_syn_aud_period_ready_or_ack=False,
        htp_mtg_syn_aud_window_base=0xf5410a24,htp_mtg_syn_aud_window_bytes=4,
        htp_mtg_syn_aud_window_mask=0x003fffff,htp_mtg_syn_aud_window_functional_reset=0,
        htp_mtg_syn_aud_window_window_base=0xf5410a24,htp_mtg_syn_aud_window_window_bytes=8,
        htp_mtg_syn_aud_window_physical_reset_known=False,htp_mtg_syn_aud_window_ready_or_ack=False,
        htp_mtg_syn_aud_halfperiod_base=0xf5410a28,htp_mtg_syn_aud_halfperiod_bytes=4,
        htp_mtg_syn_aud_halfperiod_mask=0x003fffff,htp_mtg_syn_aud_halfperiod_functional_reset=0,
        htp_mtg_syn_aud_halfperiod_window_base=0xf5410a24,htp_mtg_syn_aud_halfperiod_window_bytes=8,
        htp_mtg_syn_aud_halfperiod_physical_reset_known=False,htp_mtg_syn_aud_halfperiod_ready_or_ack=False,
        htp_mtg_cdc_dmyvbb3_sel_base=0xf5410180,htp_mtg_cdc_dmyvbb3_sel_bytes=4,
        htp_mtg_cdc_dmyvbb3_sel_mask=0xf,htp_mtg_cdc_dmyvbb3_sel_functional_reset=0,
        htp_mtg_cdc_dmyvbb3_sel_window_base=0xf5410180,htp_mtg_cdc_dmyvbb3_sel_window_bytes=8,
        htp_mtg_cdc_dmyvbb3_sel_physical_reset_known=False,htp_mtg_cdc_dmyvbb3_sel_ready_or_ack=False,
        htp_mtg_cdc_dmyvbb3_ofst_base=0xf5410184,htp_mtg_cdc_dmyvbb3_ofst_bytes=4,
        htp_mtg_cdc_dmyvbb3_ofst_mask=0x83ffffff,htp_mtg_cdc_dmyvbb3_ofst_functional_reset=0,
        htp_mtg_cdc_dmyvbb3_ofst_window_base=0xf5410180,htp_mtg_cdc_dmyvbb3_ofst_window_bytes=8,
        htp_mtg_cdc_dmyvbb3_ofst_physical_reset_known=False,htp_mtg_cdc_dmyvbb3_ofst_ready_or_ack=False,
        htp_mtg_syn_dmyvbb3_period_base=0xf5410930,htp_mtg_syn_dmyvbb3_period_bytes=4,
        htp_mtg_syn_dmyvbb3_period_mask=0x83ffffff,htp_mtg_syn_dmyvbb3_period_functional_reset=0,
        htp_mtg_syn_dmyvbb3_period_window_base=0xf5410930,htp_mtg_syn_dmyvbb3_period_window_bytes=0x10,
        htp_mtg_syn_dmyvbb3_period_physical_reset_known=False,htp_mtg_syn_dmyvbb3_period_ready_or_ack=False,
        htp_mtg_syn_dmyvbb3_window_base=0xf5410934,htp_mtg_syn_dmyvbb3_window_bytes=4,
        htp_mtg_syn_dmyvbb3_window_mask=0x03ffffff,htp_mtg_syn_dmyvbb3_window_functional_reset=0,
        htp_mtg_syn_dmyvbb3_window_window_base=0xf5410930,htp_mtg_syn_dmyvbb3_window_window_bytes=0x10,
        htp_mtg_syn_dmyvbb3_window_physical_reset_known=False,htp_mtg_syn_dmyvbb3_window_ready_or_ack=False,
        htp_mtg_syn_dmyvbb3_hsmode_base=0xf5410938,htp_mtg_syn_dmyvbb3_hsmode_bytes=4,
        htp_mtg_syn_dmyvbb3_hsmode_mask=0x003f003f,htp_mtg_syn_dmyvbb3_hsmode_functional_reset=0,
        htp_mtg_syn_dmyvbb3_hsmode_window_base=0xf5410930,htp_mtg_syn_dmyvbb3_hsmode_window_bytes=0x10,
        htp_mtg_syn_dmyvbb3_hsmode_physical_reset_known=False,htp_mtg_syn_dmyvbb3_hsmode_ready_or_ack=False,
        htp_mtg_syn_dmyvbb3_hsperiod_base=0xf541093c,htp_mtg_syn_dmyvbb3_hsperiod_bytes=4,
        htp_mtg_syn_dmyvbb3_hsperiod_mask=0x03ffffff,htp_mtg_syn_dmyvbb3_hsperiod_functional_reset=0,
        htp_mtg_syn_dmyvbb3_hsperiod_window_base=0xf5410930,htp_mtg_syn_dmyvbb3_hsperiod_window_bytes=0x10,
        htp_mtg_syn_dmyvbb3_hsperiod_physical_reset_known=False,htp_mtg_syn_dmyvbb3_hsperiod_ready_or_ack=False,
        htp_mtg_group_count=10,htp_mtg_group_sel_window_base=0xf5410118,htp_mtg_group_sel_window_bytes=0x4c,
        htp_mtg_group_period_window_base=0xf5410858,htp_mtg_group_period_window_bytes=0xa0,
        htp_mtg_group_g9_ofst_in_dmyvbb0_sel_window=True,
        htp_mtg_group_finv_1_bits=0,htp_mtg_group_async_1_bits=0x3020,
        htp_mtg_groups=[dict(g) for g in HTP_MTG_GROUPS],
        htp_mtg_group_physical_reset_known=False,htp_mtg_group_ready_or_ack=False,
        htp_special_group_count=2,
        htp_lnzcv_sel_window_base=0xf5410228,htp_lnzcv_sel_window_bytes=8,
        htp_lnzcv_period_window_base=0xf5410a58,htp_lnzcv_period_window_bytes=8,
        htp_zpd_sel_window_base=0xf5410248,htp_zpd_sel_window_bytes=4,
        htp_zpd_period_window_base=0xf5410a88,htp_zpd_period_window_bytes=0xc,
        htp_zpd_ofst_through_reglt1_sel_window=True,
        htp_zpd_hsperiod_through_reglt1_period_window=True,
        htp_special_groups=[dict(g) for g in HTP_SPECIAL_GROUPS],
        htp_special_physical_reset_known=False,htp_special_ready_or_ack=False,
        htp_bit_table_window_base=0xf5410828,htp_bit_table_window_bytes=0x10,
        htp_bit_table=[dict(g) for g in HTP_BIT_TABLE],
        htp_bit_table_physical_reset_known=False,htp_bit_table_ready_or_ack=False,
        htp_mtg_jpeg_iec_syncsel=dict(HTP_MTG_JPEG_IEC_SYNCSEL),
        htp_ext_r130_property=HTP_EXT_R130_PROPERTY,
        htp_ext_r130_windows=[list(w) for w in HTP_EXT_R130_WINDOWS],
        htp_r130_groups=[dict(g) for g in HTP_R130_GROUPS],
        htp_ext_r131_property=HTP_EXT_R131_PROPERTY,
        htp_ext_r131_windows=[list(w) for w in HTP_EXT_R131_WINDOWS],
        htp_r131_groups=[dict(g) for g in HTP_R131_GROUPS],
        htp_ext_r132_property=HTP_EXT_R132_PROPERTY,
        htp_ext_r132_windows=[list(w) for w in HTP_EXT_R132_WINDOWS],
        htp_r132_groups=[dict(g) for g in HTP_R132_GROUPS],
        htp_ext_r133_property=HTP_EXT_R133_PROPERTY,
        htp_ext_r133_windows=[list(w) for w in HTP_EXT_R133_WINDOWS],
        htp_r133_groups=[dict(g) for g in HTP_R133_GROUPS],
        htp_ext_r134_property=HTP_EXT_R134_PROPERTY,
        htp_r134_bank_count=HTP_R134_BANK_COUNT,
        htp_r134_bank_slots=HTP_R134_BANK_SLOTS,
        htp_r134_word_count=HTP_R134_WORD_COUNT,
        htp_r134_window_count=HTP_R134_WINDOW_COUNT,
        htp_r134_bank_counts=list(HTP_R134_BANK_COUNTS),
        htp_ext_r134_banks=[[[b,s] for b,s in bank] for bank in HTP_EXT_R134_BANKS],
        htp_r134_groups=[dict(g) for g in HTP_R134_GROUPS],
        htp_ext_r136_property=HTP_EXT_R136_PROPERTY,
        htp_r136_bank_count=HTP_R136_BANK_COUNT,
        htp_r136_bank_slots=HTP_R136_BANK_SLOTS,
        htp_r136_word_count=HTP_R136_WORD_COUNT,
        htp_r136_bank_counts=list(HTP_R136_BANK_COUNTS),
        htp_ext_r136_banks=[[[b,s] for b,s in bank] for bank in HTP_EXT_R136_BANKS],
        htp_r136_groups=[dict(g) for g in HTP_R136_GROUPS],
        htp_ext_r138_property=HTP_EXT_R138_PROPERTY,
        htp_r138_bank_count=HTP_R138_BANK_COUNT,
        htp_r138_bank_slots=HTP_R138_BANK_SLOTS,
        htp_r138_word_count=HTP_R138_WORD_COUNT,
        htp_r138_bank_counts=list(HTP_R138_BANK_COUNTS),
        htp_ext_r138_banks=[[[b,s] for b,s in bank] for bank in HTP_EXT_R138_BANKS],
        htp_r138_groups=[dict(g) for g in HTP_R138_GROUPS],
        htp_ext_r142_property=HTP_EXT_R142_PROPERTY,
        htp_r142_bank_count=HTP_R142_BANK_COUNT,
        htp_r142_bank_slots=HTP_R142_BANK_SLOTS,
        htp_r142_word_count=HTP_R142_WORD_COUNT,
        htp_r142_bank_counts=list(HTP_R142_BANK_COUNTS),
        htp_ext_r142_banks=[[[b,s] for b,s in bank] for bank in HTP_EXT_R142_BANKS],
        htp_r142_groups=[dict(g) for g in HTP_R142_GROUPS],
        htp_ext_r144_property=HTP_EXT_R144_PROPERTY,
        htp_r144_bank_count=HTP_R144_BANK_COUNT,
        htp_r144_bank_slots=HTP_R144_BANK_SLOTS,
        htp_r144_word_count=HTP_R144_WORD_COUNT,
        htp_r144_bank_counts=list(HTP_R144_BANK_COUNTS),
        htp_ext_r144_banks=[[[b,s] for b,s in bank] for bank in HTP_EXT_R144_BANKS],
        htp_r144_groups=[dict(g) for g in HTP_R144_GROUPS],
        htp_ext_r145_property=HTP_EXT_R145_PROPERTY,
        htp_r145_bank_count=HTP_R145_BANK_COUNT,
        htp_r145_bank_slots=HTP_R145_BANK_SLOTS,
        htp_r145_word_count=HTP_R145_WORD_COUNT,
        htp_r145_bank_counts=list(HTP_R145_BANK_COUNTS),
        htp_ext_r145_banks=[[[b,s] for b,s in bank] for bank in HTP_EXT_R145_BANKS],
        htp_r145_groups=[dict(g) for g in HTP_R145_GROUPS],
        htp_ext_r149_property=HTP_EXT_R149_PROPERTY,
        htp_r149_bank_count=HTP_R149_BANK_COUNT,
        htp_r149_bank_slots=HTP_R149_BANK_SLOTS,
        htp_r149_word_count=HTP_R149_WORD_COUNT,
        htp_r149_bank_counts=list(HTP_R149_BANK_COUNTS),
        htp_ext_r149_banks=[[[b,s] for b,s in bank] for bank in HTP_EXT_R149_BANKS],
        htp_r149_groups=[dict(g) for g in HTP_R149_GROUPS],
        htp_ext_r151_property=HTP_EXT_R151_PROPERTY,
        htp_r151_bank_count=HTP_R151_BANK_COUNT,
        htp_r151_bank_slots=HTP_R151_BANK_SLOTS,
        htp_r151_word_count=HTP_R151_WORD_COUNT,
        htp_r151_bank_counts=list(HTP_R151_BANK_COUNTS),
        htp_ext_r151_banks=[[[b,s] for b,s in bank] for bank in HTP_EXT_R151_BANKS],
        htp_r151_groups=[dict(g) for g in HTP_R151_GROUPS],
        htp_ext_r152_property=HTP_EXT_R152_PROPERTY,
        htp_r152_bank_count=HTP_R152_BANK_COUNT,
        htp_r152_bank_slots=HTP_R152_BANK_SLOTS,
        htp_r152_word_count=HTP_R152_WORD_COUNT,
        htp_r152_bank_counts=list(HTP_R152_BANK_COUNTS),
        htp_ext_r152_banks=[[[b,s] for b,s in bank] for bank in HTP_EXT_R152_BANKS],
        htp_r152_groups=[dict(g) for g in HTP_R152_GROUPS],
        htp_ext_r154_property=HTP_EXT_R154_PROPERTY,
        htp_r154_bank_count=HTP_R154_BANK_COUNT,
        htp_r154_bank_slots=HTP_R154_BANK_SLOTS,
        htp_r154_word_count=HTP_R154_WORD_COUNT,
        htp_r154_bank_counts=list(HTP_R154_BANK_COUNTS),
        htp_ext_r154_banks=[[[b,s] for b,s in bank] for bank in HTP_EXT_R154_BANKS],
        htp_r154_groups=[dict(g) for g in HTP_R154_GROUPS],
        htp_ext_r156_property=HTP_EXT_R156_PROPERTY,
        htp_r156_bank_count=HTP_R156_BANK_COUNT,
        htp_r156_bank_slots=HTP_R156_BANK_SLOTS,
        htp_r156_word_count=HTP_R156_WORD_COUNT,
        htp_r156_bank_counts=list(HTP_R156_BANK_COUNTS),
        htp_ext_r156_banks=[[[b,s] for b,s in bank] for bank in HTP_EXT_R156_BANKS],
        htp_r156_groups=[dict(g) for g in HTP_R156_GROUPS],
        htp_ext_r160_property=HTP_EXT_R160_PROPERTY,
        htp_r160_bank_count=HTP_R160_BANK_COUNT,
        htp_r160_bank_slots=HTP_R160_BANK_SLOTS,
        htp_r160_word_count=HTP_R160_WORD_COUNT,
        htp_r160_bank_counts=list(HTP_R160_BANK_COUNTS),
        htp_ext_r160_banks=[[[b,s] for b,s in bank] for bank in HTP_EXT_R160_BANKS],
        htp_r160_groups=[dict(g) for g in HTP_R160_GROUPS],
        htp_ext_r158_property=HTP_EXT_R158_PROPERTY,
        htp_r158_bank_count=HTP_R158_BANK_COUNT,
        htp_r158_bank_slots=HTP_R158_BANK_SLOTS,
        htp_r158_word_count=HTP_R158_WORD_COUNT,
        htp_r158_bank_counts=list(HTP_R158_BANK_COUNTS),
        htp_ext_r158_banks=[[[b,s] for b,s in bank] for bank in HTP_EXT_R158_BANKS],
        htp_r158_groups=[dict(g) for g in HTP_R158_GROUPS],
        htp_ext_r157_property=HTP_EXT_R157_PROPERTY,
        htp_r157_bank_count=HTP_R157_BANK_COUNT,
        htp_r157_bank_slots=HTP_R157_BANK_SLOTS,
        htp_r157_word_count=HTP_R157_WORD_COUNT,
        htp_r157_bank_counts=list(HTP_R157_BANK_COUNTS),
        htp_ext_r157_banks=[[[b,s] for b,s in bank] for bank in HTP_EXT_R157_BANKS],
        htp_r157_groups=[dict(g) for g in HTP_R157_GROUPS],
        htp_ext_r161_property=HTP_EXT_R161_PROPERTY,
        htp_r161_bank_count=HTP_R161_BANK_COUNT,
        htp_r161_bank_slots=HTP_R161_BANK_SLOTS,
        htp_r161_word_count=HTP_R161_WORD_COUNT,
        htp_r161_bank_counts=list(HTP_R161_BANK_COUNTS),
        htp_ext_r161_banks=[[[b,s] for b,s in bank] for bank in HTP_EXT_R161_BANKS],
        htp_r161_groups=[dict(g) for g in HTP_R161_GROUPS],
        htp_ext_r163_property=HTP_EXT_R163_PROPERTY,
        htp_r163_bank_count=HTP_R163_BANK_COUNT,
        htp_r163_bank_slots=HTP_R163_BANK_SLOTS,
        htp_r163_word_count=HTP_R163_WORD_COUNT,
        htp_r163_bank_counts=list(HTP_R163_BANK_COUNTS),
        htp_ext_r163_banks=[[[b,s] for b,s in bank] for bank in HTP_EXT_R163_BANKS],
        htp_r163_groups=[dict(g) for g in HTP_R163_GROUPS],
        htp_ext_r164_property=HTP_EXT_R164_PROPERTY,
        htp_r164_bank_count=HTP_R164_BANK_COUNT,
        htp_r164_bank_slots=HTP_R164_BANK_SLOTS,
        htp_r164_word_count=HTP_R164_WORD_COUNT,
        htp_r164_bank_counts=list(HTP_R164_BANK_COUNTS),
        htp_ext_r164_banks=[[[b,s] for b,s in bank] for bank in HTP_EXT_R164_BANKS],
        htp_r164_groups=[dict(g) for g in HTP_R164_GROUPS],
        htp_ext_r165_property=HTP_EXT_R165_PROPERTY,
        htp_r165_bank_count=HTP_R165_BANK_COUNT,
        htp_r165_bank_slots=HTP_R165_BANK_SLOTS,
        htp_r165_word_count=HTP_R165_WORD_COUNT,
        htp_r165_bank_counts=list(HTP_R165_BANK_COUNTS),
        htp_ext_r165_banks=[[[b,s] for b,s in bank] for bank in HTP_EXT_R165_BANKS],
        htp_r165_groups=[dict(g) for g in HTP_R165_GROUPS],
        htp_ext_r168_property=HTP_EXT_R168_PROPERTY,
        htp_r168_bank_count=HTP_R168_BANK_COUNT,
        htp_r168_bank_slots=HTP_R168_BANK_SLOTS,
        htp_r168_word_count=HTP_R168_WORD_COUNT,
        htp_r168_bank_counts=list(HTP_R168_BANK_COUNTS),
        htp_ext_r168_banks=[[[b,s] for b,s in bank] for bank in HTP_EXT_R168_BANKS],
        htp_r168_groups=[dict(g) for g in HTP_R168_GROUPS],
        htp_ext_r166_property=HTP_EXT_R166_PROPERTY,
        htp_r166_bank_count=HTP_R166_BANK_COUNT,
        htp_r166_bank_slots=HTP_R166_BANK_SLOTS,
        htp_r166_word_count=HTP_R166_WORD_COUNT,
        htp_r166_bank_counts=list(HTP_R166_BANK_COUNTS),
        htp_ext_r166_banks=[[[b,s] for b,s in bank] for bank in HTP_EXT_R166_BANKS],
        htp_r166_groups=[dict(g) for g in HTP_R166_GROUPS],
        htp_ext_r169_property=HTP_EXT_R169_PROPERTY,
        htp_r169_bank_count=HTP_R169_BANK_COUNT,
        htp_r169_bank_slots=HTP_R169_BANK_SLOTS,
        htp_r169_word_count=HTP_R169_WORD_COUNT,
        htp_r169_bank_counts=list(HTP_R169_BANK_COUNTS),
        htp_ext_r169_banks=[[[b,s] for b,s in bank] for bank in HTP_EXT_R169_BANKS],
        htp_r169_groups=[dict(g) for g in HTP_R169_GROUPS],
        htp_ext_r170_property=HTP_EXT_R170_PROPERTY,
        htp_r170_bank_count=HTP_R170_BANK_COUNT,
        htp_r170_bank_slots=HTP_R170_BANK_SLOTS,
        htp_r170_word_count=HTP_R170_WORD_COUNT,
        htp_r170_bank_counts=list(HTP_R170_BANK_COUNTS),
        htp_ext_r170_banks=[[[b,s] for b,s in bank] for bank in HTP_EXT_R170_BANKS],
        htp_r170_groups=[dict(g) for g in HTP_R170_GROUPS],
        htp_ext_r171_property=HTP_EXT_R171_PROPERTY,
        htp_r171_bank_count=HTP_R171_BANK_COUNT,
        htp_r171_bank_slots=HTP_R171_BANK_SLOTS,
        htp_r171_word_count=HTP_R171_WORD_COUNT,
        htp_r171_bank_counts=list(HTP_R171_BANK_COUNTS),
        htp_ext_r171_banks=[[[b,s] for b,s in bank] for bank in HTP_EXT_R171_BANKS],
        htp_r171_groups=[dict(g) for g in HTP_R171_GROUPS],
        htp_r67_groups=[dict(g) for g in HTP_R67_GROUPS],
        htp_vph_pnl_sel_window_base=0xf54101b8,htp_vph_pnl_sel_window_bytes=0x10,
        htp_vph_pnl_period_window_base=0xf54109a0,htp_vph_pnl_period_window_bytes=0x10,
        htp_dmyvbb1_sel_window_base=0xf5410170,htp_dmyvbb1_sel_window_bytes=0x10,
        htp_dmyvbb1_period_window_base=0xf5410910,htp_dmyvbb1_period_window_bytes=0x20,
        htp_fcs_sel_window_base=0xf5410240,htp_fcs_sel_window_bytes=8,
        htp_fcs_period_window_base=0xf5410a80,htp_fcs_period_window_bytes=8,
        htp_fcs_5000_window_base=0xf5405000,htp_fcs_5000_window_bytes=4,
        htp_reg818_mask=1,htp_r67_physical_reset_known=False,htp_r67_ready_or_ack=False,
        htp_r68_groups=[dict(g) for g in HTP_R68_GROUPS],
        htp_r68_covered_by=[list(x) for x in HTP_R68_COVERED_BY],
        htp_ext_device=HTP_EXT_DEVICE,htp_ext_windows=[list(w) for w in HTP_EXT_WINDOWS],
        htp_ext_state='link:htp',htp_main_regions=32,
        htp_r69_groups=[dict(g) for g in HTP_R69_GROUPS],
        htp_r79_groups=[dict(g) for g in HTP_R79_GROUPS],
        htp_r80_groups=[dict(g) for g in HTP_R80_GROUPS],
        htp_r107_groups=[dict(g) for g in HTP_R107_GROUPS],
        htp_r108_groups=[dict(g) for g in HTP_R108_GROUPS],
        htp_r104_groups=[dict(g) for g in HTP_R104_GROUPS],
        f493_config=dict(F493_CONFIG),
        f493_counter=dict(F493_COUNTER),
        f493_bankctl=dict(F493_BANKCTL),
        f55a_word=dict(F55A_WORD),p2s_config=dict(P2S_CONFIG),
        **JPEG_WORDS,
        scu_clksel5=dict(SCU_CLKSEL5),
        scu_state_a=dict(SCU_STATE_A),
        srst_misc_clr=dict(SRST_MISC_CLR),
        adc_clkctl=dict(ADC_CLKCTL),
        gpio1_func=dict(GPIO1_FUNC),
        htp_r68_physical_reset_known=False,htp_r68_ready_or_ack=False,
        p1_spi_component_profile='virtual-p1-pl022-component-v1',p1_spi_component_default_off=True,p1_spi_peer_verified=False,
        p1_dma_max_bytes=24*1024*1024,
        tpu_bases=[0xf100b000+i*0x1000 for i in range(6)],tpu_configuration_only=True,tpu_runtime_supported=False,
        pl330_bases=[0xf1056000,0xf1057000],pl330_event_intids=[list(range(312,320)),list(range(345,353))],
        pl330_abort_intids=[344,377],pl080_bases=[0xf1058000,0xf1059000],
        pl080_channel_intids=list(range(378,394)),pl080_aggregate_irq_directly_wired=False,
        pl080_scu_reset_route_verified=False,
        uart_bases=[0xf1000000+i*0x1000 for i in range(5)],
        uart_clock_hz=12000000,uart_irq_wired=False,
        native_link_profile='virtual-native-ap-cp-link-v1',native_link_default_off=True,
        native_cp_intids=[0x122,0x121],native_ap_intids=[92,91],native_ap_edma_intid=198,
        native_cp_bank16_reset_inen_virtual=4,native_edge_policy='both-validated-peer-output-transitions',
        native_physical_edge_encoding_verified=False,native_local_ram_unified=False,
        component_secure_groups_profile='virtual-native-component-gic-groups-v1',component_secure_groups_default_off=True,
        component_secure_groups_base=0x0b020000,component_secure_groups_bytes=0x40,
        key_gpio_profile='virtual-cp-key-gpio-v1',key_gpio_default_off=True,key_gpio_physical_mapping_verified=False,
        key_gpio_ports=[6,7,11],key_gpio17_pins=[9,12,18],key_gpio_virtual_policy='F1..F13 pressed-low released-high',
        ap_gpio_output_readback_profile='virtual-native-ap-gpio-output-readback-v1',
        ap_gpio_output_readback_default_off=True,ap_gpio_output_readback_mask=0x300,
        ap_gpio_output_source='local-port18-wdata-latch',ap_gpio_output_physical_readback_verified=False,
        physical_compatible=False,virtual_reset_measured=False,forced_slave_ack=False)
    with receipt.open('x') as stream:stream.write(json.dumps(proof,indent=2,sort_keys=True)+'\n')
    return proof


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('qemu_source',type=Path)
    print(json.dumps(stage(parser.parse_args().qemu_source),indent=2))
