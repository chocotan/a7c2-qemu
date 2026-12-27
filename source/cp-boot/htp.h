/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef A7C2_CP_HTP_H
#define A7C2_CP_HTP_H

#include <stdbool.h>
#include <stdint.h>

#define CP_HTP_WINDOW_BASE 0xf54005c0u
#define CP_HTP_WINDOW_SIZE 0x30u
#define CP_HTP_REG5D0_OFFSET 0x10u
#define CP_HTP_REG5D0_ADDRESS (CP_HTP_WINDOW_BASE + CP_HTP_REG5D0_OFFSET)
#define CP_HTP_REG5D4_OFFSET 0x14u
#define CP_HTP_REG5D4_ADDRESS (CP_HTP_WINDOW_BASE + CP_HTP_REG5D4_OFFSET)
#define CP_HTP_REG5E0_OFFSET 0x20u
#define CP_HTP_REG5E0_ADDRESS (CP_HTP_WINDOW_BASE + CP_HTP_REG5E0_OFFSET)
#define CP_HTP_REG5E4_OFFSET 0x24u
#define CP_HTP_REG5E4_ADDRESS (CP_HTP_WINDOW_BASE + CP_HTP_REG5E4_OFFSET)
/* Shared dd0/dd4 window; only those two words are implemented. */
#define CP_HTP_DD4_WINDOW_BASE (CP_HTP_WINDOW_BASE + 0x800u)
#define CP_HTP_DD4_WINDOW_SIZE 0x20u
#define CP_HTP_REGDD0_OFFSET 0x810u
#define CP_HTP_REGDD0_ADDRESS (CP_HTP_WINDOW_BASE + CP_HTP_REGDD0_OFFSET)
#define CP_HTP_REGDD4_OFFSET 0x814u
#define CP_HTP_REGDD4_ADDRESS (CP_HTP_WINDOW_BASE + CP_HTP_REGDD4_OFFSET)
#define CP_HTP_8038_WINDOW_BASE (CP_HTP_WINDOW_BASE + 0x7a70u)
#define CP_HTP_8038_WINDOW_SIZE 0x10u
#define CP_HTP_REG8030_OFFSET 0x7a70u
#define CP_HTP_REG8030_ADDRESS (CP_HTP_WINDOW_BASE + CP_HTP_REG8030_OFFSET)
#define CP_HTP_REG8034_OFFSET 0x7a74u
#define CP_HTP_REG8034_ADDRESS (CP_HTP_WINDOW_BASE + CP_HTP_REG8034_OFFSET)
#define CP_HTP_REG8038_OFFSET 0x7a78u
#define CP_HTP_REG8038_ADDRESS (CP_HTP_WINDOW_BASE + CP_HTP_REG8038_OFFSET)
/* r66: opaque configuration words, names are not required for the observed RMW path. */
#define CP_HTP_REG8030_MASK 0x02400000u /* bit22 clear, bit25 set */
#define CP_HTP_REG8034_MASK 0x01200000u /* bit21 and bit24 set */
#define CP_HTP_FRCRTG2_SEL_MASK 0x0001c000u /* existing bit14 plus bits15/16 */
#define CP_HTP_MTG_SEL_WINDOW_BASE (CP_HTP_WINDOW_BASE + 0x10a30u)
#define CP_HTP_MTG_SEL_WINDOW_SIZE 0x30u
#define CP_HTP_MTG_SEL_OFFSET 0x10a40u
#define CP_HTP_MTG_SEL_ADDRESS (CP_HTP_WINDOW_BASE + CP_HTP_MTG_SEL_OFFSET)
#define CP_HTP_MTG_SEL_MASK 0x3u
#define CP_HTP_MTG_SEL_HD_PERIOD_OFFSET 0x10a50u
#define CP_HTP_MTG_SEL_HD_PERIOD_ADDRESS \
    (CP_HTP_WINDOW_BASE + CP_HTP_MTG_SEL_HD_PERIOD_OFFSET)
#define CP_HTP_MTG_SEL_24_PERIOD_OFFSET 0x10a54u
#define CP_HTP_MTG_SEL_24_PERIOD_ADDRESS \
    (CP_HTP_WINDOW_BASE + CP_HTP_MTG_SEL_24_PERIOD_OFFSET)
#define CP_HTP_MTG_REF_DET_WINDOW_BASE (CP_HTP_WINDOW_BASE + 0xfa40u)
/* r69: the first word of this window, 0xf5410000, is the bit0 strobe word of b9b0cc/b9b0e0
 * (R, W set bit0, R, R, W clear bit0, R; read-backs discarded, not ready). */
#define CP_HTP_STROBE0000_OFFSET 0xfa40u
#define CP_HTP_STROBE0000_MASK 0x00000001u
#define CP_HTP_MTG_REF_DET_WINDOW_SIZE 0x20u
#define CP_HTP_MTG_REF_DET_OFFSET 0xfa44u
#define CP_HTP_MTG_REF_DET_ADDRESS (CP_HTP_WINDOW_BASE + CP_HTP_MTG_REF_DET_OFFSET)
#define CP_HTP_MTG_REF_DET_MASK 0x000f0f0fu
#define CP_HTP_MTG_REF_HD_OFFSET 0xfa48u
#define CP_HTP_MTG_REF_HD_ADDRESS (CP_HTP_WINDOW_BASE + CP_HTP_MTG_REF_HD_OFFSET)
#define CP_HTP_MTG_REF_24_OFFSET 0xfa4cu
#define CP_HTP_MTG_REF_24_ADDRESS (CP_HTP_WINDOW_BASE + CP_HTP_MTG_REF_24_OFFSET)
#define CP_HTP_MTG_CDC_RECV_SEL_WINDOW_BASE (CP_HTP_WINDOW_BASE + 0xfc4cu)
#define CP_HTP_MTG_CDC_RECV_SEL_WINDOW_SIZE 0x10u
#define CP_HTP_MTG_CDC_RECV_SEL_OFFSET 0xfc50u
#define CP_HTP_MTG_CDC_RECV_SEL_ADDRESS \
    (CP_HTP_WINDOW_BASE + CP_HTP_MTG_CDC_RECV_SEL_OFFSET)
#define CP_HTP_MTG_CDC_RECV_SEL_MASK 0xfu
#define CP_HTP_MTG_CDC_RECV_OFST_OFFSET 0xfc54u
#define CP_HTP_MTG_CDC_RECV_OFST_ADDRESS \
    (CP_HTP_WINDOW_BASE + CP_HTP_MTG_CDC_RECV_OFST_OFFSET)
#define CP_HTP_MTG_CDC_RECV_OFST_MASK 0x803fffffu
#define CP_HTP_MTG_SYN_RECV_PERIOD_WINDOW_BASE (CP_HTP_WINDOW_BASE + 0x1046cu)
#define CP_HTP_MTG_SYN_RECV_PERIOD_WINDOW_SIZE 0x20u
#define CP_HTP_MTG_SYN_RECV_PERIOD_OFFSET 0x10470u
#define CP_HTP_MTG_SYN_RECV_PERIOD_ADDRESS \
    (CP_HTP_WINDOW_BASE + CP_HTP_MTG_SYN_RECV_PERIOD_OFFSET)
#define CP_HTP_MTG_SYN_RECV_PERIOD_MASK 0x803fffffu
#define CP_HTP_MTG_SYN_RECV_WINDOW_OFFSET 0x10474u
#define CP_HTP_MTG_SYN_RECV_WINDOW_ADDRESS \
    (CP_HTP_WINDOW_BASE + CP_HTP_MTG_SYN_RECV_WINDOW_OFFSET)
#define CP_HTP_MTG_SYN_RECV_WINDOW_MASK 0x003fffffu
#define CP_HTP_MTG_SYN_RECV_HSMODE_OFFSET 0x10478u
#define CP_HTP_MTG_SYN_RECV_HSMODE_ADDRESS \
    (CP_HTP_WINDOW_BASE + CP_HTP_MTG_SYN_RECV_HSMODE_OFFSET)
#define CP_HTP_MTG_SYN_RECV_HSMODE_MASK 0x003f003fu
#define CP_HTP_MTG_SYN_RECV_HSPERIOD_OFFSET 0x1047cu
#define CP_HTP_MTG_SYN_RECV_HSPERIOD_ADDRESS \
    (CP_HTP_WINDOW_BASE + CP_HTP_MTG_SYN_RECV_HSPERIOD_OFFSET)
#define CP_HTP_MTG_SYN_RECV_HSPERIOD_MASK 0x003fffffu
#define CP_HTP_MTG_CDC_ABB_SEL_WINDOW_BASE (CP_HTP_WINDOW_BASE + 0xfc3cu)
#define CP_HTP_MTG_CDC_ABB_SEL_WINDOW_SIZE 0x10u
#define CP_HTP_MTG_CDC_ABB_SEL_OFFSET 0xfc40u
#define CP_HTP_MTG_CDC_ABB_SEL_ADDRESS \
    (CP_HTP_WINDOW_BASE + CP_HTP_MTG_CDC_ABB_SEL_OFFSET)
#define CP_HTP_MTG_CDC_ABB_SEL_MASK 0xfu
#define CP_HTP_MTG_CDC_ABB_OFST_OFFSET 0xfc44u
#define CP_HTP_MTG_CDC_ABB_OFST_ADDRESS \
    (CP_HTP_WINDOW_BASE + CP_HTP_MTG_CDC_ABB_OFST_OFFSET)
#define CP_HTP_MTG_CDC_ABB_OFST_MASK 0x803fffffu
#define CP_HTP_MTG_CDC_AUD_SEL_OFFSET 0xfc48u
#define CP_HTP_MTG_CDC_AUD_SEL_ADDRESS \
    (CP_HTP_WINDOW_BASE + CP_HTP_MTG_CDC_AUD_SEL_OFFSET)
#define CP_HTP_MTG_CDC_AUD_SEL_MASK 0xfu
#define CP_HTP_MTG_CDC_AUD_OFST_OFFSET 0xfc4cu
#define CP_HTP_MTG_CDC_AUD_OFST_ADDRESS \
    (CP_HTP_WINDOW_BASE + CP_HTP_MTG_CDC_AUD_OFST_OFFSET)
#define CP_HTP_MTG_CDC_AUD_OFST_MASK 0x803fffffu
#define CP_HTP_MTG_SYN_ABB_PERIOD_WINDOW_BASE (CP_HTP_WINDOW_BASE + 0x10454u)
#define CP_HTP_MTG_SYN_ABB_PERIOD_WINDOW_SIZE 0x10u
#define CP_HTP_MTG_SYN_ABB_PERIOD_OFFSET 0x10458u
#define CP_HTP_MTG_SYN_ABB_PERIOD_ADDRESS \
    (CP_HTP_WINDOW_BASE + CP_HTP_MTG_SYN_ABB_PERIOD_OFFSET)
#define CP_HTP_MTG_SYN_ABB_PERIOD_MASK 0x803fffffu
#define CP_HTP_MTG_SYN_ABB_WINDOW_OFFSET 0x1045cu
#define CP_HTP_MTG_SYN_ABB_WINDOW_ADDRESS \
    (CP_HTP_WINDOW_BASE + CP_HTP_MTG_SYN_ABB_WINDOW_OFFSET)
#define CP_HTP_MTG_SYN_ABB_WINDOW_MASK 0x003fffffu
#define CP_HTP_MTG_SYN_REGLT1_PERIOD_WINDOW_BASE (CP_HTP_WINDOW_BASE + 0x104d4u)
#define CP_HTP_MTG_SYN_REGLT1_PERIOD_WINDOW_SIZE 0x10u
#define CP_HTP_MTG_SYN_REGLT1_PERIOD_OFFSET 0x104d8u
#define CP_HTP_MTG_SYN_REGLT1_PERIOD_ADDRESS \
    (CP_HTP_WINDOW_BASE + CP_HTP_MTG_SYN_REGLT1_PERIOD_OFFSET)
#define CP_HTP_MTG_SYN_REGLT1_PERIOD_MASK 0x83ffffffu
#define CP_HTP_MTG_SYN_REGLT1_WINDOW_OFFSET 0x104dcu
#define CP_HTP_MTG_SYN_REGLT1_WINDOW_ADDRESS \
    (CP_HTP_WINDOW_BASE + CP_HTP_MTG_SYN_REGLT1_WINDOW_OFFSET)
#define CP_HTP_MTG_SYN_REGLT1_WINDOW_MASK 0x03ffffffu
#define CP_HTP_MTG_CDC_DMYVBB0_SEL_WINDOW_BASE (CP_HTP_WINDOW_BASE + 0xfba4u)
#define CP_HTP_MTG_CDC_DMYVBB0_SEL_WINDOW_SIZE 0x10u
#define CP_HTP_MTG_CDC_DMYVBB0_SEL_OFFSET 0xfba8u
#define CP_HTP_MTG_CDC_DMYVBB0_SEL_ADDRESS \
    (CP_HTP_WINDOW_BASE + CP_HTP_MTG_CDC_DMYVBB0_SEL_OFFSET)
#define CP_HTP_MTG_CDC_DMYVBB0_SEL_MASK 0xfu
#define CP_HTP_MTG_CDC_DMYVBB0_OFST_OFFSET 0xfbacu
#define CP_HTP_MTG_CDC_DMYVBB0_OFST_ADDRESS \
    (CP_HTP_WINDOW_BASE + CP_HTP_MTG_CDC_DMYVBB0_OFST_OFFSET)
#define CP_HTP_MTG_CDC_DMYVBB0_OFST_MASK 0x83ffffffu
#define CP_HTP_MTG_CDC_REGLT1_SEL_WINDOW_BASE (CP_HTP_WINDOW_BASE + 0xfc8cu)
#define CP_HTP_MTG_CDC_REGLT1_SEL_WINDOW_SIZE 0x10u
#define CP_HTP_MTG_CDC_REGLT1_SEL_OFFSET 0xfc90u
#define CP_HTP_MTG_CDC_REGLT1_SEL_ADDRESS \
    (CP_HTP_WINDOW_BASE + CP_HTP_MTG_CDC_REGLT1_SEL_OFFSET)
#define CP_HTP_MTG_CDC_REGLT1_SEL_MASK 0xfu
#define CP_HTP_MTG_CDC_REGLT1_OFST_OFFSET 0xfc94u
#define CP_HTP_MTG_CDC_REGLT1_OFST_ADDRESS \
    (CP_HTP_WINDOW_BASE + CP_HTP_MTG_CDC_REGLT1_OFST_OFFSET)
#define CP_HTP_MTG_CDC_REGLT1_OFST_MASK 0x83ffffffu
#define CP_HTP_MTG_SYN_FINV_1_OFFSET 0x10248u
#define CP_HTP_MTG_SYN_FINV_1_ADDRESS \
    (CP_HTP_WINDOW_BASE + CP_HTP_MTG_SYN_FINV_1_OFFSET)
#define CP_HTP_MTG_SYN_FINV_1_MASK (0x00100000u | CP_HTP_MTG_GROUP_FINV_1_BITS)
#define CP_HTP_MTG_SYN_ASYNC_1_OFFSET 0x10250u
#define CP_HTP_MTG_SYN_ASYNC_1_ADDRESS \
    (CP_HTP_WINDOW_BASE + CP_HTP_MTG_SYN_ASYNC_1_OFFSET)
#define CP_HTP_MTG_SYN_ASYNC_1_MASK (0x00100000u | CP_HTP_MTG_GROUP_ASYNC_1_BITS) /* r67b: bit20 and group bits 5/12/13 only; DMYVBB1 bit21 and FCS bit28 wrapper args are 0, so they stay closed */
#define CP_HTP_MTG_SYN_ASYNC_2_OFFSET 0x10254u
#define CP_HTP_MTG_SYN_ASYNC_2_ADDRESS \
    (CP_HTP_WINDOW_BASE + CP_HTP_MTG_SYN_ASYNC_2_OFFSET)
/* r64: MTG_LNZCV sets ASYNC_2 bit8 and ZPD sets bit16, in addition to the
 * pre-existing bit24 use. All other ASYNC_2 bits stay rejected. */
#define CP_HTP_MTG_SYN_ASYNC_2_MASK 0x01010100u
#define CP_HTP_MTG_SYN_DMYVBB0_PERIOD_WINDOW_BASE (CP_HTP_WINDOW_BASE + 0x1033cu)
#define CP_HTP_MTG_SYN_DMYVBB0_PERIOD_WINDOW_SIZE 0x18u
#define CP_HTP_MTG_SYN_DMYVBB0_PERIOD_OFFSET 0x10340u
#define CP_HTP_MTG_SYN_DMYVBB0_PERIOD_ADDRESS \
    (CP_HTP_WINDOW_BASE + CP_HTP_MTG_SYN_DMYVBB0_PERIOD_OFFSET)
#define CP_HTP_MTG_SYN_DMYVBB0_PERIOD_MASK 0x83ffffffu
#define CP_HTP_MTG_SYN_DMYVBB0_WINDOW_OFFSET 0x10344u
#define CP_HTP_MTG_SYN_DMYVBB0_WINDOW_ADDRESS \
    (CP_HTP_WINDOW_BASE + CP_HTP_MTG_SYN_DMYVBB0_WINDOW_OFFSET)
#define CP_HTP_MTG_SYN_DMYVBB0_WINDOW_MASK 0x03ffffffu
#define CP_HTP_MTG_SYN_DMYVBB0_HSMODE_OFFSET 0x10348u
#define CP_HTP_MTG_SYN_DMYVBB0_HSMODE_ADDRESS \
    (CP_HTP_WINDOW_BASE + CP_HTP_MTG_SYN_DMYVBB0_HSMODE_OFFSET)
#define CP_HTP_MTG_SYN_DMYVBB0_HSMODE_MASK 0x003f003fu
#define CP_HTP_MTG_SYN_DMYVBB0_HSPERIOD_OFFSET 0x1034cu
#define CP_HTP_MTG_SYN_DMYVBB0_HSPERIOD_ADDRESS \
    (CP_HTP_WINDOW_BASE + CP_HTP_MTG_SYN_DMYVBB0_HSPERIOD_OFFSET)
#define CP_HTP_MTG_SYN_DMYVBB0_HSPERIOD_MASK 0x03ffffffu
#define CP_HTP_MTG_SYN_ASYNC_0_WINDOW_BASE (CP_HTP_WINDOW_BASE + 0x10248u)
#define CP_HTP_MTG_SYN_ASYNC_0_WINDOW_SIZE 0x14u
#define CP_HTP_MTG_SYN_ASYNC_0_OFFSET 0x1024cu
#define CP_HTP_MTG_SYN_ASYNC_0_ADDRESS \
    (CP_HTP_WINDOW_BASE + CP_HTP_MTG_SYN_ASYNC_0_OFFSET)
#define CP_HTP_MTG_SYN_ASYNC_0_MASK 0x01000000u /* bit24 only; r67b: VPH_PNL writes bit8 as zero, so bit8 stays closed */
/* b9e62e/b9e6ba only touch FINV_0 bit28 and the low 22 bits of the three
 * AUD words; their other bits are left rejected until closed by evidence. */
#define CP_HTP_MTG_SYN_FINV_0_OFFSET 0x10244u
#define CP_HTP_MTG_SYN_FINV_0_ADDRESS \
    (CP_HTP_WINDOW_BASE + CP_HTP_MTG_SYN_FINV_0_OFFSET)
#define CP_HTP_MTG_SYN_FINV_0_MASK 0x10000000u /* bit28 only; r67b: VPH_PNL writes bit8 as zero, so bit8 stays closed */
#define CP_HTP_MTG_SYN_FINV_0_WINDOW_BASE (CP_HTP_WINDOW_BASE + 0x10244u)
#define CP_HTP_MTG_SYN_FINV_0_WINDOW_SIZE 0x4u
#define CP_HTP_MTG_SYN_AUD_PERIOD_OFFSET 0x10460u
#define CP_HTP_MTG_SYN_AUD_PERIOD_ADDRESS \
    (CP_HTP_WINDOW_BASE + CP_HTP_MTG_SYN_AUD_PERIOD_OFFSET)
#define CP_HTP_MTG_SYN_AUD_PERIOD_MASK 0x003fffffu
#define CP_HTP_MTG_SYN_AUD_WINDOW_OFFSET 0x10464u
#define CP_HTP_MTG_SYN_AUD_WINDOW_ADDRESS \
    (CP_HTP_WINDOW_BASE + CP_HTP_MTG_SYN_AUD_WINDOW_OFFSET)
#define CP_HTP_MTG_SYN_AUD_WINDOW_MASK 0x003fffffu
#define CP_HTP_MTG_SYN_AUD_HALFPERIOD_OFFSET 0x10468u
#define CP_HTP_MTG_SYN_AUD_HALFPERIOD_ADDRESS \
    (CP_HTP_WINDOW_BASE + CP_HTP_MTG_SYN_AUD_HALFPERIOD_OFFSET)
#define CP_HTP_MTG_SYN_AUD_HALFPERIOD_MASK 0x003fffffu
#define CP_HTP_MTG_SYN_AUD_WINDOW_WINDOW_BASE (CP_HTP_WINDOW_BASE + 0x10464u)
#define CP_HTP_MTG_SYN_AUD_WINDOW_WINDOW_SIZE 0x8u
/* b98ed2/b9cfaa/b9d04e/b9cf4a only touch DMYVBB3 SEL low 4 bits, OFST low 26 bits
 * + bit31, PERIOD low 26 bits + bit31, WINDOW/HSPERIOD low 26 bits and HSMODE
 * bits[5:0]+[21:16]; their other bits stay rejected until closed by evidence. */
#define CP_HTP_MTG_CDC_DMYVBB3_SEL_OFFSET 0xfbc0u
#define CP_HTP_MTG_CDC_DMYVBB3_SEL_ADDRESS \
    (CP_HTP_WINDOW_BASE + CP_HTP_MTG_CDC_DMYVBB3_SEL_OFFSET)
#define CP_HTP_MTG_CDC_DMYVBB3_SEL_MASK 0xfu
#define CP_HTP_MTG_CDC_DMYVBB3_OFST_OFFSET 0xfbc4u
#define CP_HTP_MTG_CDC_DMYVBB3_OFST_ADDRESS \
    (CP_HTP_WINDOW_BASE + CP_HTP_MTG_CDC_DMYVBB3_OFST_OFFSET)
#define CP_HTP_MTG_CDC_DMYVBB3_OFST_MASK 0x83ffffffu
#define CP_HTP_MTG_CDC_DMYVBB3_SEL_WINDOW_BASE (CP_HTP_WINDOW_BASE + 0xfbc0u)
#define CP_HTP_MTG_CDC_DMYVBB3_SEL_WINDOW_SIZE 0x8u
#define CP_HTP_MTG_SYN_DMYVBB3_PERIOD_OFFSET 0x10370u
#define CP_HTP_MTG_SYN_DMYVBB3_PERIOD_ADDRESS \
    (CP_HTP_WINDOW_BASE + CP_HTP_MTG_SYN_DMYVBB3_PERIOD_OFFSET)
#define CP_HTP_MTG_SYN_DMYVBB3_PERIOD_MASK 0x83ffffffu
#define CP_HTP_MTG_SYN_DMYVBB3_WINDOW_OFFSET 0x10374u
#define CP_HTP_MTG_SYN_DMYVBB3_WINDOW_ADDRESS \
    (CP_HTP_WINDOW_BASE + CP_HTP_MTG_SYN_DMYVBB3_WINDOW_OFFSET)
#define CP_HTP_MTG_SYN_DMYVBB3_WINDOW_MASK 0x03ffffffu
#define CP_HTP_MTG_SYN_DMYVBB3_HSMODE_OFFSET 0x10378u
#define CP_HTP_MTG_SYN_DMYVBB3_HSMODE_ADDRESS \
    (CP_HTP_WINDOW_BASE + CP_HTP_MTG_SYN_DMYVBB3_HSMODE_OFFSET)
#define CP_HTP_MTG_SYN_DMYVBB3_HSMODE_MASK 0x003f003fu
#define CP_HTP_MTG_SYN_DMYVBB3_HSPERIOD_OFFSET 0x1037cu
#define CP_HTP_MTG_SYN_DMYVBB3_HSPERIOD_ADDRESS \
    (CP_HTP_WINDOW_BASE + CP_HTP_MTG_SYN_DMYVBB3_HSPERIOD_OFFSET)
#define CP_HTP_MTG_SYN_DMYVBB3_HSPERIOD_MASK 0x03ffffffu
#define CP_HTP_MTG_SYN_DMYVBB3_PERIOD_WINDOW_BASE (CP_HTP_WINDOW_BASE + 0x10370u)
#define CP_HTP_MTG_SYN_DMYVBB3_PERIOD_WINDOW_SIZE 0x10u
/* r63: the ten isomorphic MTG groups of the 0x47006c init (scu-ahead-r62.md section 5),
 * named by the b83e08 binding sites of mtg-special-ahead-r63.md: IIF0, IIF1, CAMLV,
 * CAM0_1, CAM0_2, CAM1_1, CAM1_2, DMYCAMLV, DMYCAM0, DMYCAM1 (MTG_REG_CDC_<n>_SEL/OFST,
 * MTG_REG_SYN_<n>_PERIOD/WINDOW/HSMODE/HSPERIOD). Each group has a SEL/OFST
 * pair (8-byte stride from 0xf5410118) and a PERIOD/WINDOW/HSMODE/HSPERIOD quad (16-byte
 * stride from 0xf5410858); g0/g1 use 28-bit fields, g2..g9 26-bit fields. The setters only
 * write: SEL[17:16]<-0 (b9808a..b98a2c), SEL[3:0]<-1, OFST low and bit31 fields,
 * the wrapper-supplied FINV_1/ASYNC_1 fields, PERIOD low, WINDOW, HSMODE[5:0]/[21:16]<-0,
 * HSPERIOD, then PERIOD bit31 (b9bb36..b9c90a; g1 writes 0). Every read is an RMW
 * read or a discarded read-back; no value is compared, polled or used as ready/status.
 * g9 OFST (0xf5410164) is the first word of the already mapped DMYVBB0 SEL window. */
#define CP_HTP_MTG_GROUPS 10u
#define CP_HTP_MTG_GROUP_SEL_WINDOW_BASE (CP_HTP_WINDOW_BASE + 0xfb58u)
#define CP_HTP_MTG_GROUP_SEL_WINDOW_SIZE 0x4cu
#define CP_HTP_MTG_GROUP_PERIOD_WINDOW_BASE (CP_HTP_WINDOW_BASE + 0x10298u)
#define CP_HTP_MTG_GROUP_PERIOD_WINDOW_SIZE 0xa0u
#define CP_HTP_MTG_GROUP_SEL_MASK 0x0003000fu
#define CP_HTP_MTG_GROUP_HSMODE_MASK 0x003f003fu
#define CP_HTP_MTG_GROUP_OFST_ADDRESS(g) (0xf541011cu + 8u * (g))
#define CP_HTP_MTG_GROUP_PERIOD_ADDRESS(g) (0xf5410858u + 16u * (g))
/* Bits the group setters write into the shared FINV_1/ASYNC_1 words (g7 has no FINV_1 bit). */
/* The wrapper arguments prove that the g0..g9 FINV_1 fields are all zero on this path;
 * do not open those bits merely because write-zero is accepted. ASYNC_1 is nonzero only
 * for DMYCAMLV bit5, DMYCAM0 bit12 and DMYCAM1 bit13. */
#define CP_HTP_MTG_GROUP_FINV_1_BITS 0x00000000u
#define CP_HTP_MTG_GROUP_ASYNC_1_BITS 0x00003020u

/* r64 special groups (scu-ahead-r63 section 3, re-checked against the original
 * setters): MTG_LNZCV uses 22-bit OFST/PERIOD/WINDOW fields and no HSMODE pair;
 * ZPD uses 26-bit fields. ZPD OFST and HSPERIOD are delivered through the already
 * mapped REGLT1 SEL/PERIOD windows, just as DMYCAM1 OFST uses DMYVBB0's window. */
#define CP_HTP_MTG_SPECIAL_GROUPS 2u
#define CP_HTP_MTG_LNZCV_SEL_OFFSET 0xfc68u
#define CP_HTP_MTG_LNZCV_OFST_OFFSET 0xfc6cu
#define CP_HTP_MTG_LNZCV_PERIOD_OFFSET 0x10498u
#define CP_HTP_MTG_LNZCV_WINDOW_OFFSET 0x1049cu
#define CP_HTP_MTG_LNZCV_SEL_WINDOW_BASE (CP_HTP_WINDOW_BASE + CP_HTP_MTG_LNZCV_SEL_OFFSET)
#define CP_HTP_MTG_LNZCV_SEL_WINDOW_SIZE 0x8u
#define CP_HTP_MTG_LNZCV_PERIOD_WINDOW_BASE (CP_HTP_WINDOW_BASE + CP_HTP_MTG_LNZCV_PERIOD_OFFSET)
#define CP_HTP_MTG_LNZCV_PERIOD_WINDOW_SIZE 0x8u
#define CP_HTP_MTG_LNZCV_SEL_MASK 0x0003000fu
#define CP_HTP_MTG_LNZCV_OFST_MASK 0x803fffffu
#define CP_HTP_MTG_LNZCV_PERIOD_MASK 0x803fffffu
#define CP_HTP_MTG_LNZCV_WINDOW_MASK 0x003fffffu
#define CP_HTP_MTG_ZPD_SEL_OFFSET 0xfc88u
#define CP_HTP_MTG_ZPD_OFST_OFFSET 0xfc8cu
#define CP_HTP_MTG_ZPD_PERIOD_OFFSET 0x104c8u
#define CP_HTP_MTG_ZPD_WINDOW_OFFSET 0x104ccu
#define CP_HTP_MTG_ZPD_HSMODE_OFFSET 0x104d0u
#define CP_HTP_MTG_ZPD_HSPERIOD_OFFSET 0x104d4u
#define CP_HTP_MTG_ZPD_SEL_WINDOW_BASE (CP_HTP_WINDOW_BASE + CP_HTP_MTG_ZPD_SEL_OFFSET)
#define CP_HTP_MTG_ZPD_SEL_WINDOW_SIZE 0x4u
#define CP_HTP_MTG_ZPD_PERIOD_WINDOW_BASE (CP_HTP_WINDOW_BASE + CP_HTP_MTG_ZPD_PERIOD_OFFSET)
#define CP_HTP_MTG_ZPD_PERIOD_WINDOW_SIZE 0xcu
#define CP_HTP_MTG_ZPD_SEL_MASK 0x0003000fu
#define CP_HTP_MTG_ZPD_OFST_MASK 0x83ffffffu
#define CP_HTP_MTG_ZPD_PERIOD_MASK 0x83ffffffu
#define CP_HTP_MTG_ZPD_WINDOW_MASK 0x03ffffffu
#define CP_HTP_MTG_ZPD_HSMODE_MASK 0x003f003fu
#define CP_HTP_MTG_ZPD_HSPERIOD_MASK 0x03ffffffu

/* r65: the unnamed 0x5384a0 bit-table words. Only the bits used by the observed
 * init sequence are accepted; these are configuration RMW words, not ready/status. */
#define CP_HTP_BIT_TABLE_WINDOW_BASE (CP_HTP_WINDOW_BASE + 0x10268u)
#define CP_HTP_BIT_TABLE_WINDOW_SIZE 0x10u
#define CP_HTP_BIT_TABLE_828_OFFSET 0x10268u
#define CP_HTP_BIT_TABLE_82C_OFFSET 0x1026cu
#define CP_HTP_BIT_TABLE_830_OFFSET 0x10270u
#define CP_HTP_BIT_TABLE_834_OFFSET 0x10274u
#define CP_HTP_BIT_TABLE_828_MASK 0x000000ffu
#define CP_HTP_BIT_TABLE_82C_MASK 0x00000003u
#define CP_HTP_BIT_TABLE_830_MASK 0x0000001fu
#define CP_HTP_BIT_TABLE_834_MASK 0x00000001u

/* r67: VPH_PNL, DMYVBB1 and FCS. All are plain configuration words; no case-3
 * data or ready/status is synthesized. The offsets below are HTP core offsets.
 * r67b: values replay the fresh r67 pair (raw #610-681); OFST=(method_result+arg)*54
 * gives 0x3f48/0x3f48/0x5460 and the entry tables give PERIOD 0xdbf23, WINDOW 1,
 * DMYVBB1 HSMODE 3 and HSPERIOD 0x36fc8 (r67-groups-evidence-correction.md). */
#define CP_HTP_VPH_PNL_SEL_OFFSET 0xfbf8u
#define CP_HTP_VPH_PNL_OFST_OFFSET 0xfbfcu
#define CP_HTP_VPH_PNL_PERIOD_OFFSET 0x103e0u
#define CP_HTP_VPH_PNL_WINDOW_OFFSET 0x103e4u
#define CP_HTP_VPH_PNL_SEL_WINDOW_BASE (CP_HTP_WINDOW_BASE + CP_HTP_VPH_PNL_SEL_OFFSET)
/* r68: sizes 0x10/0x10/0x10/0x20 also cover the adjacent VPH_LINE (0x1c0/0x1c4,
 * 0x9a8/0x9ac) and DMYVBB2 (0x178/0x17c, 0x920..0x92c) words: QDEV_MAX_MMIO is 32, so the
 * HTP sysbus device cannot take a 33rd MMIO region and the four windows are extended. */
#define CP_HTP_VPH_PNL_SEL_WINDOW_SIZE 0x10u
#define CP_HTP_VPH_PNL_PERIOD_WINDOW_BASE (CP_HTP_WINDOW_BASE + CP_HTP_VPH_PNL_PERIOD_OFFSET)
#define CP_HTP_VPH_PNL_PERIOD_WINDOW_SIZE 0x10u
#define CP_HTP_VPH_PNL_SEL_MASK 0x0000000fu
#define CP_HTP_VPH_PNL_OFST_MASK 0x803fffffu
#define CP_HTP_VPH_PNL_PERIOD_MASK 0x83ffffffu
#define CP_HTP_VPH_PNL_WINDOW_MASK 0x03ffffffu
#define CP_HTP_DMYVBB1_SEL_OFFSET 0xfbb0u
#define CP_HTP_DMYVBB1_OFST_OFFSET 0xfbb4u
#define CP_HTP_DMYVBB1_PERIOD_OFFSET 0x10350u
#define CP_HTP_DMYVBB1_WINDOW_OFFSET 0x10354u
#define CP_HTP_DMYVBB1_HSMODE_OFFSET 0x10358u
#define CP_HTP_DMYVBB1_HSPERIOD_OFFSET 0x1035cu
#define CP_HTP_DMYVBB1_SEL_WINDOW_BASE (CP_HTP_WINDOW_BASE + CP_HTP_DMYVBB1_SEL_OFFSET)
#define CP_HTP_DMYVBB1_SEL_WINDOW_SIZE 0x10u
#define CP_HTP_DMYVBB1_PERIOD_WINDOW_BASE (CP_HTP_WINDOW_BASE + CP_HTP_DMYVBB1_PERIOD_OFFSET)
#define CP_HTP_DMYVBB1_PERIOD_WINDOW_SIZE 0x20u
#define CP_HTP_DMYVBB1_SEL_MASK 0x0000000fu
#define CP_HTP_DMYVBB1_OFST_MASK 0x83ffffffu
#define CP_HTP_DMYVBB1_PERIOD_MASK 0x83ffffffu
#define CP_HTP_DMYVBB1_WINDOW_MASK 0x03ffffffu
#define CP_HTP_DMYVBB1_HSMODE_MASK 0x003f003fu
#define CP_HTP_DMYVBB1_HSPERIOD_MASK 0x03ffffffu
#define CP_HTP_FCS_SEL_OFFSET 0xfc80u
#define CP_HTP_FCS_OFST_OFFSET 0xfc84u
#define CP_HTP_FCS_PERIOD_OFFSET 0x104c0u
#define CP_HTP_FCS_WINDOW_OFFSET 0x104c4u
#define CP_HTP_FCS_SEL_WINDOW_BASE (CP_HTP_WINDOW_BASE + CP_HTP_FCS_SEL_OFFSET)
#define CP_HTP_FCS_SEL_WINDOW_SIZE 0x8u
#define CP_HTP_FCS_PERIOD_WINDOW_BASE (CP_HTP_WINDOW_BASE + CP_HTP_FCS_PERIOD_OFFSET)
#define CP_HTP_FCS_PERIOD_WINDOW_SIZE 0x8u
#define CP_HTP_FCS_SEL_MASK 0x0000000fu
#define CP_HTP_FCS_OFST_MASK 0x83ffffffu
#define CP_HTP_FCS_PERIOD_MASK 0x83ffffffu
#define CP_HTP_FCS_WINDOW_MASK 0x03ffffffu
#define CP_HTP_FCS_5000_OFFSET 0x4a40u
#define CP_HTP_FCS_5000_WINDOW_BASE (CP_HTP_WINDOW_BASE + CP_HTP_FCS_5000_OFFSET)
#define CP_HTP_FCS_5000_WINDOW_SIZE 0x4u
#define CP_HTP_FCS_5000_MASK 0x00000003u
/* r68: VPH_LINE and DMYVBB2, closed from the original setters. VPH_LINE (b99762,
 * b9db68, b9db08): SEL[3:0], OFST[21:0]+bit31, 0x818 bit4, FINV_0 bit9, PERIOD[25:0],
 * ASYNC_0 bit9, WINDOW[25:0], then PERIOD bit31. DMYVBB2 (b98dc0, b9ce1a, b9cebe,
 * b9cdba): SEL[3:0], OFST[25:0]+bit31, FINV_1 bit22, PERIOD[25:0], ASYNC_1 bit22,
 * WINDOW[25:0], HSMODE[5:0]/[21:16], HSPERIOD[25:0], then PERIOD bit31.
 * The five shared bits (0x818.4, FINV_0.9, ASYNC_0.9, FINV_1.22, ASYNC_1.22) have zero
 * source words, so only zero writes occur and the existing narrow masks stay as they are. */
#define CP_HTP_VPH_LINE_SEL_OFFSET 0xfc00u
#define CP_HTP_VPH_LINE_OFST_OFFSET 0xfc04u
#define CP_HTP_VPH_LINE_PERIOD_OFFSET 0x103e8u
#define CP_HTP_VPH_LINE_WINDOW_OFFSET 0x103ecu
#define CP_HTP_VPH_LINE_SEL_MASK 0x0000000fu
#define CP_HTP_VPH_LINE_OFST_MASK 0x803fffffu
#define CP_HTP_VPH_LINE_PERIOD_MASK 0x83ffffffu
#define CP_HTP_VPH_LINE_WINDOW_MASK 0x03ffffffu
#define CP_HTP_DMYVBB2_SEL_OFFSET 0xfbb8u
#define CP_HTP_DMYVBB2_OFST_OFFSET 0xfbbcu
#define CP_HTP_DMYVBB2_PERIOD_OFFSET 0x10360u
#define CP_HTP_DMYVBB2_WINDOW_OFFSET 0x10364u
#define CP_HTP_DMYVBB2_HSMODE_OFFSET 0x10368u
#define CP_HTP_DMYVBB2_HSPERIOD_OFFSET 0x1036cu
#define CP_HTP_DMYVBB2_SEL_MASK 0x0000000fu
#define CP_HTP_DMYVBB2_OFST_MASK 0x83ffffffu
#define CP_HTP_DMYVBB2_PERIOD_MASK 0x83ffffffu
#define CP_HTP_DMYVBB2_WINDOW_MASK 0x03ffffffu
#define CP_HTP_DMYVBB2_HSMODE_MASK 0x003f003fu
#define CP_HTP_DMYVBB2_HSPERIOD_MASK 0x03ffffffu
/* r69: VFC words, reached through the companion sysbus device (a7c2-cp-htp-ext) because
 * the main HTP device already uses all QDEV_MAX_MMIO (32) regions. Closed from the
 * original code: ba0948/ba08c0/ba09fa RMW VFC_CONTROL ([10:8], bit0, [25:16]), ba0a3a
 * ORs VFC_EN with 0x001/0x200/0x080/0x004/0x008, ba0b1c stores 0x3ff to VFC_RESET.
 * Plain configuration storage; no ready/status. The physical reset value of VFC_EN is
 * unknown: this model resets it to 0 (physical_reset_known=false). */
#define CP_HTP_VFC_CONTROL_OFFSET 0x10e40u
#define CP_HTP_VFC_EN_OFFSET 0x10e44u
#define CP_HTP_VFC_RESET_OFFSET 0x10e48u
#define CP_HTP_VFC_WINDOW_BASE (CP_HTP_WINDOW_BASE + CP_HTP_VFC_CONTROL_OFFSET)
#define CP_HTP_VFC_WINDOW_SIZE 0xcu
#define CP_HTP_VFC_CONTROL_MASK 0x03ff0701u /* [25:16], [10:8], bit0 */
#define CP_HTP_VFC_EN_MASK 0x0000028du /* 0x001|0x200|0x080|0x004|0x008 */
#define CP_HTP_VFC_RESET_MASK 0x000003ffu
/* r79: two opaque 32-bit configuration words of the HTP selector-102 group, reached through the same
 * companion device as separate 4-byte windows: 0xf5400e10 (r78 dynamic stop: the accessor b71662 stored 1
 * there) and 0xf5400610 (the static base0 order is e10 -> 610, #662/#663). Their authoritative names, fields
 * and hardware effects are UNKNOWN: plain full-width storage words - no RMW/set_bit contract, no mask, no
 * fixed read-back, no synthesised status. The physical reset value is unknown: this model resets them to 0. */
#define CP_HTP_WORD_0610_OFFSET 0x50u
#define CP_HTP_WORD_0610_ADDRESS (CP_HTP_WINDOW_BASE + CP_HTP_WORD_0610_OFFSET) /* 0xf5400610 */
#define CP_HTP_WORD_0610_WINDOW_SIZE 0x4u
#define CP_HTP_WORD_0E10_OFFSET 0x850u
#define CP_HTP_WORD_0E10_ADDRESS (CP_HTP_WINDOW_BASE + CP_HTP_WORD_0E10_OFFSET) /* 0xf5400e10 */
#define CP_HTP_WORD_0E10_WINDOW_SIZE 0x4u
/* r80: selector-103/104 opaque words, likewise independent 4-byte windows of the companion device.
 * 0xf5400e20 is the r79g dynamic stop (selector 103 stored 1); 0xf5400620 follows in the base0 order.
 * 0xf5400e30/0xf5400630 are only selector-104 static candidates at build time (fresh_actual=false).
 * Names and hardware effects are UNKNOWN: full-width storage only, no RMW/set_bit, fixed read-back or ACK. */
#define CP_HTP_WORD_0620_OFFSET 0x60u
#define CP_HTP_WORD_0620_ADDRESS (CP_HTP_WINDOW_BASE + CP_HTP_WORD_0620_OFFSET) /* 0xf5400620 */
#define CP_HTP_WORD_0620_WINDOW_SIZE 0x4u
#define CP_HTP_WORD_0630_OFFSET 0x70u
#define CP_HTP_WORD_0630_ADDRESS (CP_HTP_WINDOW_BASE + CP_HTP_WORD_0630_OFFSET) /* 0xf5400630 */
#define CP_HTP_WORD_0630_WINDOW_SIZE 0x4u
#define CP_HTP_WORD_0E20_OFFSET 0x860u
#define CP_HTP_WORD_0E20_ADDRESS (CP_HTP_WINDOW_BASE + CP_HTP_WORD_0E20_OFFSET) /* 0xf5400e20 */
#define CP_HTP_WORD_0E20_WINDOW_SIZE 0x4u
#define CP_HTP_WORD_0E30_OFFSET 0x870u
#define CP_HTP_WORD_0E30_ADDRESS (CP_HTP_WINDOW_BASE + CP_HTP_WORD_0E30_OFFSET) /* 0xf5400e30 */
#define CP_HTP_WORD_0E30_WINDOW_SIZE 0x4u
/* r107: selector-1 opaque 32-bit words. 0xf5400e00 (HTP+e00, core offset 0x840) is the actual r106 stop
 * (b71668 str r1,[r0,r2] with r0=0xe00 and r1=1); 0xf5400600 (HTP+600, core offset 0x40) is its +0x800 pair.
 * They are independent exact 4-byte last-write windows, not an extension of any existing window.
 * Names, fields and effects are UNKNOWN: no mask, RMW/set_bit, fixed read-back, auto-clear, IRQ/ready/clock/reset
 * or DmmCfg side effect. 0x604/0xe04/0xdf0/0x5f0 are not mapped. Model reset 0 is not physical. */
#define CP_HTP_WORD_0600_OFFSET 0x40u
#define CP_HTP_WORD_0600_ADDRESS (CP_HTP_WINDOW_BASE + CP_HTP_WORD_0600_OFFSET) /* 0xf5400600 */
#define CP_HTP_WORD_0600_WINDOW_SIZE 0x4u
#define CP_HTP_WORD_0E00_OFFSET 0x840u
#define CP_HTP_WORD_0E00_ADDRESS (CP_HTP_WINDOW_BASE + CP_HTP_WORD_0E00_OFFSET) /* 0xf5400e00 */
#define CP_HTP_WORD_0E00_WINDOW_SIZE 0x4u
/* r104: selector-118 opaque 32-bit configuration words, likewise separate 4-byte windows of the companion device.
 * 0xf54004f4 (HTP+0x4f0 bank+4) is the r103b dynamic stop (b7164e str r1,[r0,r2], r0=0x4f0, r1=1); its +0x800
 * pair 0xf5400cf4 follows it in the static base+4 order (1, 4, 16 each). 0xf54004f4 lies 0xcc BELOW
 * CP_HTP_WINDOW_BASE: its unsigned core offset would underflow, so the core dispatches it by ABSOLUTE address and
 * no existing window is extended. 0xf5400cf8 is not mapped. Names, fields and hardware
 * effects are UNKNOWN: full-width storage only, no RMW/set_bit, fixed read-back, IRQ/ready/clock/reset side effect.
 * Model reset 0 is not the physical reset (physical_reset_known=false). */
#define CP_HTP_WORD_04F4_ADDRESS 0xf54004f4u
#define CP_HTP_WORD_04F4_WINDOW_SIZE 0x4u
#define CP_HTP_WORD_0CF4_OFFSET 0x734u
#define CP_HTP_WORD_0CF4_ADDRESS (CP_HTP_WINDOW_BASE + CP_HTP_WORD_0CF4_OFFSET) /* 0xf5400cf4 */
#define CP_HTP_WORD_0CF4_WINDOW_SIZE 0x4u

/* r108: selector 118, index 0 only. Both low words are below CP_HTP_WINDOW_BASE.
 * Independent full-word latches; reset zero is virtual, physical effects unknown. */
#define CP_HTP_WORD_04F8_ADDRESS 0xf54004f8u
#define CP_HTP_WORD_0CF0_OFFSET 0x730u
#define CP_HTP_WORD_0CF0_ADDRESS (CP_HTP_WINDOW_BASE + CP_HTP_WORD_0CF0_OFFSET)
#define CP_HTP_WORD_04F0_ADDRESS 0xf54004f0u
#define CP_HTP_WORD_04F8_WINDOW_SIZE 0x4u
#define CP_HTP_WORD_0CF0_WINDOW_SIZE 0x4u
#define CP_HTP_WORD_04F0_WINDOW_SIZE 0x4u

/* Enabled prefix after selector 118. Increase only for confirmed indices. */
#define CP_HTP_SELECTOR_COUNT 1u
_Static_assert(CP_HTP_SELECTOR_COUNT >= 1 && CP_HTP_SELECTOR_COUNT <= 4,
               "only selectors 119..122 have this layout");
#define CP_HTP_SELECTOR_LOW(i)  (CP_HTP_WORD_04F0_ADDRESS + 16u * (i))
#define CP_HTP_SELECTOR_HIGH(i) (CP_HTP_WORD_0CF0_OFFSET + 16u * (i))

#define CP_HTP_REG818_OFFSET 0x10258u
#define CP_HTP_REG818_MASK 0x00000001u /* VPH_PNL writes zero; VPH_LINE bit4 stays closed */

enum cp_htp_result {
    CP_HTP_OK = 0,
    CP_HTP_ERR_ACCESS = -1,
    CP_HTP_ERR_UNINITIALIZED = -2,
};

struct cp_htp {
    uint32_t reg5d4;
    bool reg5d4_initialized;
    uint32_t reg5e4;
    bool reg5e4_initialized;
    uint32_t regdd4;
    bool regdd4_initialized;
    uint32_t regdd0;
    bool regdd0_initialized;
    uint32_t reg5d0;
    bool reg5d0_initialized;
    uint32_t reg5e0;
    bool reg5e0_initialized;
    uint32_t reg8030;
    uint32_t reg8034;
    uint32_t frcrtg2;
    uint32_t mtg_sel;
    uint32_t mtg_sel_hd_period;
    bool mtg_sel_hd_period_initialized;
    uint32_t mtg_sel_24_period;
    bool mtg_sel_24_period_initialized;
    uint32_t mtg_ref_det;
    uint32_t mtg_ref_hd;
    bool mtg_ref_hd_initialized;
    uint32_t mtg_ref_24;
    bool mtg_ref_24_initialized;
    uint32_t mtg_cdc_recv_sel;
    uint32_t mtg_cdc_recv_ofst;
    uint32_t mtg_syn_recv_period;
    uint32_t mtg_syn_recv_window;
    uint32_t mtg_syn_recv_hsmode;
    uint32_t mtg_syn_recv_hsperiod;
    uint32_t mtg_syn_async_0;
    uint32_t mtg_cdc_abb_sel;
    uint32_t mtg_cdc_abb_ofst;
    uint32_t mtg_cdc_aud_sel;
    uint32_t mtg_cdc_aud_ofst;
    uint32_t mtg_syn_finv_0;
    uint32_t mtg_syn_aud_period;
    uint32_t mtg_syn_aud_window;
    uint32_t mtg_syn_aud_halfperiod;
    uint32_t mtg_cdc_dmyvbb3_sel;
    uint32_t mtg_cdc_dmyvbb3_ofst;
    uint32_t mtg_syn_dmyvbb3_period;
    uint32_t mtg_syn_dmyvbb3_window;
    uint32_t mtg_syn_dmyvbb3_hsmode;
    uint32_t mtg_syn_dmyvbb3_hsperiod;
    uint32_t mtg_syn_abb_period;
    uint32_t mtg_syn_abb_window;
    uint32_t mtg_syn_reglt1_period;
    uint32_t mtg_syn_reglt1_window;
    uint32_t mtg_cdc_dmyvbb0_sel;
    uint32_t mtg_cdc_dmyvbb0_ofst;
    uint32_t mtg_cdc_reglt1_sel;
    uint32_t mtg_cdc_reglt1_ofst;
    uint32_t mtg_syn_finv_1;
    uint32_t mtg_syn_async_1;
    uint32_t mtg_syn_async_2;
    uint32_t mtg_syn_dmyvbb0_period;
    uint32_t mtg_syn_dmyvbb0_window;
    uint32_t mtg_syn_dmyvbb0_hsmode;
    uint32_t mtg_syn_dmyvbb0_hsperiod;
    /* SEL, OFST, PERIOD, WINDOW, HSMODE, HSPERIOD per group; plain configuration storage. */
    uint32_t mtg_group[CP_HTP_MTG_GROUPS][6];
    /* [0] = MTG_LNZCV, [1] = ZPD; the same six word slots where present. */
    uint32_t mtg_special[CP_HTP_MTG_SPECIAL_GROUPS][6];
    uint32_t bit_table[4]; /* 0x828, 0x82c, 0x830, 0x834 */
    /* [0..15] = VPH_PNL(4), DMYVBB1(6), FCS(5 incl. 0x5000) and the zero-only 0x818 word.
     * [16..25] = r68 VPH_LINE(4) and DMYVBB2(6). */
    uint32_t r67[26];
    /* r69: VFC_CONTROL, VFC_EN, VFC_RESET; shared by the main and companion devices. */
    uint32_t vfc[3];
    uint32_t strobe0000; /* r69: 0xf5410000 bit0 strobe */
    /* r79: opaque full-width configuration words 0xf5400610 / 0xf5400e10 (names and effects UNKNOWN). */
    uint32_t word_0610;
    uint32_t word_0e10;
    /* r80: selector-103/104 opaque storage; no field or reset semantics are inferred. */
    uint32_t word_0620;
    uint32_t word_0630;
    uint32_t word_0e20;
    uint32_t word_0e30;
    /* r104: selector-118 opaque storage; 0xf54004f4 is dispatched by absolute address, 0xf5400cf4 by core offset. */
    uint32_t word_04f4;
    uint32_t word_0cf4;
    uint32_t word_04f8;
    uint32_t word_0cf0;
    uint32_t word_04f0;
    /* r107: selector-1 opaque storage at 0xf5400600/0xf5400e00; names and effects are UNKNOWN. */
    uint32_t word_0600;
    uint32_t word_0e00;
    uint32_t selector[CP_HTP_SELECTOR_COUNT][5]; /* L, L+4, L+8, H, H+4 */
};

/* Reset leaves all observed words uninitialized: their physical reset is unknown. */
int cp_htp_init(struct cp_htp *s);

/* Only observed 0xf54005d0/0xf54005d4/0xf54005e0/0xf54005e4 and
 * 0xf5400dd0/0xf5400dd4 are implemented. A full 32-bit write establishes
 * independent readback state; no ready, ACK, interrupt or other register is
 * synthesized. */
int cp_htp_read(const struct cp_htp *s, uint32_t offset, uint32_t *out);
int cp_htp_write(struct cp_htp *s, uint32_t offset, uint32_t value);

/* QEMU adapter: a7c2-cp-htp, exact observed windows. Only aligned 4-byte
 * transactions reach the core; all other words remain rejected. 0xf5408038,
 * MTG selection/reference/CDC words, 0xf5410a30..0xf5410a3c, 0xf5410804 bit28,
 * 0xf5410808..0xf5410814, 0xf5410a20/0xf5410a24/0xf5410a28 low 22 bits,
 * 0xf5410180/0xf5410184, 0xf5410930..0xf541093c,
 * 0xf5410900/0xf5410904/0xf5410908/0xf541090c,
 * 0xf5410168/0xf541016c, 0xf5410208/0xf541020c, 0xf5410250/0xf5410254,
 * 0xf5410a98/0xf5410a9c, the ten MTG groups at 0xf5410118..0xf5410164 and
 * 0xf5410858..0xf54108f4, and the group bits of 0xf5410808/0xf5410810 are
 * configuration words, not ready/status constants. */
#endif
