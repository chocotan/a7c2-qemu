/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Observed HTP words plus bounded FRC RTG2 and MTG configuration words. */
#include "qemu/osdep.h"
#include "qemu/module.h"
#include "hw/core/sysbus.h"
#include "hw/core/qdev-properties.h"
#include "qapi/error.h"
#include "migration/vmstate.h"
#include "htp.h"

#define TYPE_CP_HTP "a7c2-cp-htp"
/* r69: exact transaction total of the htp qtest (1724 + 51 from the r69 block: VFC and
 * strobe candidate replay 32, generic field RMW 6, rejected writes 10, final reads 3).
 * r128 adds 42 aligned transactions for the five JPEG_IEC_MTG syncsel words and
 * 0x830 bits 24..28. The runner derives the delta and proves cp_htp_lines ==
 * followed == this cap. */
/* r134/r135: exact replay of every remaining TBH word's static write sequence plus isolation (6)
 * and final readback (3). r135 uses the tail-jump-corrected v2 table: replay 1284, total 1293. */
#define CP_HTP_R134_QTEST_LINES 1293u
/* r136: replay of the second TBH table's BFI target region (70 words; initial read plus four
 * write/read values each = 630) plus isolation (6) and final readback (3). */
#define CP_HTP_R136_QTEST_LINES 639u
/* r138: four words x (initial read + four write/read pairs) = 36, plus isolation 6 and final 3. */
#define CP_HTP_R138_QTEST_LINES 45u
/* r142: the same four-word access family at 0xf3511000, also 36 replay + 6 isolation + 3 final lines. */
#define CP_HTP_R142_QTEST_LINES 45u
/* r144: the same four-word access family at 0xf3c11000, also 36 replay + 6 isolation + 3 final lines. */
#define CP_HTP_R144_QTEST_LINES 45u
/* r145: the same four-word access family at 0xf3822000, also 36 replay + 6 isolation + 3 final lines. */
#define CP_HTP_R145_QTEST_LINES 45u
/* r149: the same four-word access family at 0xf3922000, also 36 replay + 6 isolation + 3 final lines. */
#define CP_HTP_R149_QTEST_LINES 45u
/* r151: the same four-word access family at 0xf3c22000, also 36 replay + 6 isolation + 3 final lines. */
#define CP_HTP_R151_QTEST_LINES 45u
/* r152: the same four-word access family at 0xf3832000, also 36 replay + 6 isolation + 3 final lines. */
#define CP_HTP_R152_QTEST_LINES 45u
/* r154: the same four-word access family at 0xf3932000, also 36 replay + 6 isolation + 3 final lines. */
#define CP_HTP_R154_QTEST_LINES 45u
/* r156: the same four-word access family at 0xf3c32000, also 36 replay + 6 isolation + 3 final lines. */
#define CP_HTP_R156_QTEST_LINES 45u
/* r157: the same three packed-LSB word family at 0xf5408040, also 27 replay + 6 isolation + 3 final lines. */
#define CP_HTP_R157_QTEST_LINES 36u
/* r161: two Thumb RMW words at 0xf3480000/0010, also 18 replay + 4 isolation + 2 final lines. */
#define CP_HTP_R161_QTEST_LINES 24u
/* r163: two Thumb configuration words at 0xf3480038/0070, also 18 replay + 4 isolation + 2 final lines. */
#define CP_HTP_R163_QTEST_LINES 24u
/* r164: two Thumb configuration words at 0xf3481004/1060, also 18 replay + 4 isolation + 2 final lines. */
#define CP_HTP_R164_QTEST_LINES 24u
/* r165: 0xf3481040 RMW and 0xf3481044 static-read word, 18 replay + 4 isolation + 2 final lines. */
#define CP_HTP_R165_QTEST_LINES 24u
/* r168: direct 0xf3481054 and static 0xf3481050 stores, 18 replay + 4 isolation + 2 final lines. */
#define CP_HTP_R168_QTEST_LINES 24u
/* r166: one 0xf3481048 BFI/RMW word, 9 replay + 2 isolation + 1 final lines. */
#define CP_HTP_R166_QTEST_LINES 12u
/* r169: one 0xf348103c BIC/RMW word, 9 replay + 2 isolation + 1 final lines. */
#define CP_HTP_R169_QTEST_LINES 12u
/* r170: one 0xf3481038 BIC/RMW word, 9 replay + 2 isolation + 1 final lines. */
#define CP_HTP_R170_QTEST_LINES 12u
/* r171: one 0xf348108c ORR/RMW word, 9 replay + 2 isolation + 1 final lines. */
#define CP_HTP_R171_QTEST_LINES 12u
/* r160: the same four-word descriptor family at 0xf3582000, also 36 replay + 6 isolation + 3 final lines. */
#define CP_HTP_R160_QTEST_LINES 45u
/* r158: the same four-word descriptor family at 0xf3580000, also 36 replay + 6 isolation + 3 final lines. */
#define CP_HTP_R158_QTEST_LINES 45u
#define CP_HTP_LOG_CAP (1970u + 42u + 33u + 37u + 37u + 37u + CP_HTP_R134_QTEST_LINES + CP_HTP_R136_QTEST_LINES + CP_HTP_R138_QTEST_LINES + CP_HTP_R142_QTEST_LINES + CP_HTP_R144_QTEST_LINES + CP_HTP_R145_QTEST_LINES + CP_HTP_R149_QTEST_LINES + CP_HTP_R151_QTEST_LINES + CP_HTP_R152_QTEST_LINES + CP_HTP_R154_QTEST_LINES + CP_HTP_R156_QTEST_LINES + CP_HTP_R157_QTEST_LINES + CP_HTP_R158_QTEST_LINES + CP_HTP_R160_QTEST_LINES + CP_HTP_R161_QTEST_LINES + CP_HTP_R163_QTEST_LINES + CP_HTP_R164_QTEST_LINES + CP_HTP_R165_QTEST_LINES + CP_HTP_R166_QTEST_LINES + CP_HTP_R168_QTEST_LINES + CP_HTP_R169_QTEST_LINES + CP_HTP_R170_QTEST_LINES + CP_HTP_R171_QTEST_LINES + 2u + 46u * CP_HTP_SELECTOR_COUNT + 11u) /* 5+26+5+2*5 per row, 2*5 old, r130 33, r131 37, r132 37, r133 37, r134/r135 1293, r136 639 + 1 r128 lower-neighbour read */
OBJECT_DECLARE_SIMPLE_TYPE(CpHtpState, CP_HTP)
struct CpHtpState {
    SysBusDevice parent_obj;
    MemoryRegion regs;
    MemoryRegion regs_dd4;
    MemoryRegion regs_8038;
    MemoryRegion regs_mtg_sel;
    MemoryRegion regs_mtg_ref_det;
    MemoryRegion regs_mtg_cdc_recv_sel;
    MemoryRegion regs_mtg_syn_recv_period;
    MemoryRegion regs_mtg_syn_async_0;
    MemoryRegion regs_mtg_cdc_abb_sel;
    MemoryRegion regs_mtg_syn_abb_period;
    MemoryRegion regs_mtg_cdc_dmyvbb0_sel;
    MemoryRegion regs_mtg_cdc_reglt1_sel;
    MemoryRegion regs_mtg_syn_reglt1_period;
    MemoryRegion regs_mtg_syn_dmyvbb0_period;
    MemoryRegion regs_mtg_syn_finv_0;
    MemoryRegion regs_mtg_syn_aud_window;
    MemoryRegion regs_mtg_cdc_dmyvbb3_sel;
    MemoryRegion regs_mtg_syn_dmyvbb3_period;
    MemoryRegion regs_mtg_group_sel;
    MemoryRegion regs_mtg_group_period;
    MemoryRegion regs_mtg_lnzcv_sel;
    MemoryRegion regs_mtg_lnzcv_period;
    MemoryRegion regs_mtg_zpd_sel;
    MemoryRegion regs_mtg_zpd_period;
    MemoryRegion regs_bit_table;
    MemoryRegion regs_vph_pnl_sel;
    MemoryRegion regs_vph_pnl_period;
    MemoryRegion regs_dmyvbb1_sel;
    MemoryRegion regs_dmyvbb1_period;
    MemoryRegion regs_fcs_sel;
    MemoryRegion regs_fcs_period;
    MemoryRegion regs_fcs_5000;
    struct cp_htp state;
    unsigned logged;
};

static void observe(CpHtpState *s, const char *op, hwaddr offset,
                    uint64_t value, int result)
{
    if (s->logged++ < CP_HTP_LOG_CAP) {
        fprintf(stderr, "CP_HTP profile=virtual-cp-htp-observed-plus-frcrtg2-v1"
                " op=%s offset=0x%" HWADDR_PRIx " value=0x%" PRIx64
                " result=%d initialized5d0=%d initialized5d4=%d initialized5e0=%d initialized5e4=%d"
                " initializeddd4=%d initializeddd0=%d reg8030=0x%" PRIx32
                " reg8034=0x%" PRIx32 " reg8038=0x%" PRIx32
                " mtg_sel=0x%" PRIx32 " initializedmtghd=%d"
                " mtg_sel_hd_period=0x%" PRIx32 " initializedmtg24=%d"
                " mtg_sel_24_period=0x%" PRIx32 " mtg_ref_det=0x%" PRIx32
                " initializedrefhd=%d mtg_ref_hd=0x%" PRIx32
                " initializedref24=%d mtg_ref_24=0x%" PRIx32
                " mtg_cdc_recv_sel=0x%" PRIx32 " mtg_cdc_recv_ofst=0x%" PRIx32
                " mtg_syn_recv_period=0x%" PRIx32 " mtg_syn_recv_window=0x%" PRIx32
                " mtg_syn_recv_hsmode=0x%" PRIx32 " mtg_syn_recv_hsperiod=0x%" PRIx32
                " mtg_syn_async_0=0x%" PRIx32 " mtg_cdc_abb_sel=0x%" PRIx32
                " mtg_cdc_abb_ofst=0x%" PRIx32 " mtg_cdc_aud_sel=0x%" PRIx32
                " mtg_cdc_aud_ofst=0x%" PRIx32 " mtg_syn_abb_period=0x%" PRIx32
                " mtg_syn_finv_0=0x%" PRIx32 " mtg_syn_aud_period=0x%" PRIx32
                " mtg_syn_aud_window=0x%" PRIx32 " mtg_syn_aud_halfperiod=0x%" PRIx32
                " mtg_cdc_dmyvbb3_sel=0x%" PRIx32 " mtg_cdc_dmyvbb3_ofst=0x%" PRIx32
                " mtg_syn_dmyvbb3_period=0x%" PRIx32 " mtg_syn_dmyvbb3_window=0x%" PRIx32
                " mtg_syn_dmyvbb3_hsmode=0x%" PRIx32 " mtg_syn_dmyvbb3_hsperiod=0x%" PRIx32
                " mtg_syn_abb_window=0x%" PRIx32 " mtg_cdc_dmyvbb0_sel=0x%" PRIx32
                " mtg_cdc_dmyvbb0_ofst=0x%" PRIx32
                " mtg_cdc_reglt1_sel=0x%" PRIx32
                " mtg_cdc_reglt1_ofst=0x%" PRIx32
                " mtg_syn_reglt1_period=0x%" PRIx32
                " mtg_syn_reglt1_window=0x%" PRIx32
                " mtg_syn_finv_1=0x%" PRIx32 " mtg_syn_async_1=0x%" PRIx32
                " mtg_syn_async_2=0x%" PRIx32
                " mtg_syn_dmyvbb0_period=0x%" PRIx32
                " mtg_syn_dmyvbb0_window=0x%" PRIx32
                " mtg_syn_dmyvbb0_hsmode=0x%" PRIx32
                " mtg_syn_dmyvbb0_hsperiod=0x%" PRIx32
                " physical_compatible=0"
                " reset_value_known=0 ready_or_ack=0 irq_generated=0\n",
                op, offset, value, result, s->state.reg5d0_initialized,
                s->state.reg5d4_initialized, s->state.reg5e0_initialized,
                s->state.reg5e4_initialized, s->state.regdd4_initialized,
                s->state.regdd0_initialized, s->state.reg8030, s->state.reg8034,
                s->state.frcrtg2, s->state.mtg_sel,
                s->state.mtg_sel_hd_period_initialized,
                s->state.mtg_sel_hd_period,
                s->state.mtg_sel_24_period_initialized,
                s->state.mtg_sel_24_period, s->state.mtg_ref_det,
                s->state.mtg_ref_hd_initialized, s->state.mtg_ref_hd,
                s->state.mtg_ref_24_initialized, s->state.mtg_ref_24,
                s->state.mtg_cdc_recv_sel, s->state.mtg_cdc_recv_ofst,
                s->state.mtg_syn_recv_period, s->state.mtg_syn_recv_window,
                s->state.mtg_syn_recv_hsmode, s->state.mtg_syn_recv_hsperiod,
                s->state.mtg_syn_async_0, s->state.mtg_cdc_abb_sel,
                s->state.mtg_cdc_abb_ofst, s->state.mtg_cdc_aud_sel,
                s->state.mtg_cdc_aud_ofst, s->state.mtg_syn_abb_period,
                s->state.mtg_syn_finv_0, s->state.mtg_syn_aud_period,
                s->state.mtg_syn_aud_window, s->state.mtg_syn_aud_halfperiod,
                s->state.mtg_cdc_dmyvbb3_sel, s->state.mtg_cdc_dmyvbb3_ofst,
                s->state.mtg_syn_dmyvbb3_period, s->state.mtg_syn_dmyvbb3_window,
                s->state.mtg_syn_dmyvbb3_hsmode, s->state.mtg_syn_dmyvbb3_hsperiod,
                s->state.mtg_syn_abb_window, s->state.mtg_cdc_dmyvbb0_sel,
                s->state.mtg_cdc_dmyvbb0_ofst, s->state.mtg_cdc_reglt1_sel,
                s->state.mtg_cdc_reglt1_ofst, s->state.mtg_syn_reglt1_period,
                s->state.mtg_syn_reglt1_window,
                s->state.mtg_syn_finv_1, s->state.mtg_syn_async_1,
                s->state.mtg_syn_async_2, s->state.mtg_syn_dmyvbb0_period,
                s->state.mtg_syn_dmyvbb0_window, s->state.mtg_syn_dmyvbb0_hsmode,
                s->state.mtg_syn_dmyvbb0_hsperiod);
    }
}

static bool htp_accepts(void *opaque, hwaddr offset, unsigned size,
                        bool is_write, MemTxAttrs attrs)
{
    (void)opaque;
    (void)is_write;
    (void)attrs;
    return size == 4 && !(offset & 3u);
}

static MemTxResult htp_mmio_read(void *opaque, hwaddr offset, uint64_t *value,
                                 unsigned size, MemTxAttrs attrs)
{
    CpHtpState *s = opaque;
    uint32_t data = 0;
    int rc = CP_HTP_ERR_ACCESS;

    if (htp_accepts(opaque, offset, size, false, attrs)) {
        rc = cp_htp_read(&s->state, offset, &data);
    }
    observe(s, "read", offset, data, rc);
    if (rc != CP_HTP_OK) {
        return MEMTX_ERROR;
    }
    *value = data;
    return MEMTX_OK;
}

static MemTxResult htp_mmio_write(void *opaque, hwaddr offset, uint64_t value,
                                  unsigned size, MemTxAttrs attrs)
{
    CpHtpState *s = opaque;
    int rc = CP_HTP_ERR_ACCESS;

    if (htp_accepts(opaque, offset, size, true, attrs)) {
        rc = cp_htp_write(&s->state, offset, value);
    }
    observe(s, "write", offset, value, rc);
    return rc == CP_HTP_OK ? MEMTX_OK : MEMTX_ERROR;
}

/* The second region starts 0x800 bytes after the first region's base. */
static MemTxResult htp_dd4_mmio_read(void *opaque, hwaddr offset, uint64_t *value,
                                     unsigned size, MemTxAttrs attrs)
{
    return htp_mmio_read(opaque, offset + CP_HTP_REGDD0_OFFSET - 0x10u,
                         value, size, attrs);
}

static MemTxResult htp_dd4_mmio_write(void *opaque, hwaddr offset, uint64_t value,
                                      unsigned size, MemTxAttrs attrs)
{
    return htp_mmio_write(opaque, offset + CP_HTP_REGDD0_OFFSET - 0x10u,
                          value, size, attrs);
}

/* The third region starts 0x7a70 bytes after the first region's base. */
static MemTxResult htp_8038_mmio_read(void *opaque, hwaddr offset, uint64_t *value,
                                      unsigned size, MemTxAttrs attrs)
{
    return htp_mmio_read(opaque, offset + CP_HTP_REG8038_OFFSET - 8u,
                         value, size, attrs);
}

static MemTxResult htp_8038_mmio_write(void *opaque, hwaddr offset, uint64_t value,
                                       unsigned size, MemTxAttrs attrs)
{
    return htp_mmio_write(opaque, offset + CP_HTP_REG8038_OFFSET - 8u,
                          value, size, attrs);
}

/* The MTG_SEL/HD/24_PERIOD region starts 0x10a30 bytes after the first base. */
static MemTxResult htp_mtg_sel_mmio_read(void *opaque, hwaddr offset, uint64_t *value,
                                         unsigned size, MemTxAttrs attrs)
{
    return htp_mmio_read(opaque, offset + CP_HTP_MTG_SEL_OFFSET - 0x10u,
                         value, size, attrs);
}

static MemTxResult htp_mtg_sel_mmio_write(void *opaque, hwaddr offset, uint64_t value,
                                          unsigned size, MemTxAttrs attrs)
{
    return htp_mmio_write(opaque, offset + CP_HTP_MTG_SEL_OFFSET - 0x10u,
                          value, size, attrs);
}

/* The MTG_REF_DET/HD/24 region starts 0xfa40 bytes after the first base. */
static MemTxResult htp_mtg_ref_det_mmio_read(void *opaque, hwaddr offset,
                                             uint64_t *value, unsigned size,
                                             MemTxAttrs attrs)
{
    return htp_mmio_read(opaque, offset + CP_HTP_MTG_REF_DET_OFFSET - 4u,
                         value, size, attrs);
}

static MemTxResult htp_mtg_ref_det_mmio_write(void *opaque, hwaddr offset,
                                              uint64_t value, unsigned size,
                                              MemTxAttrs attrs)
{
    return htp_mmio_write(opaque, offset + CP_HTP_MTG_REF_DET_OFFSET - 4u,
                          value, size, attrs);
}

/* The MTG_CDC_RECV_SEL/OFST region starts 0xfc4c bytes after the first base. */
static MemTxResult htp_mtg_cdc_recv_sel_mmio_read(void *opaque, hwaddr offset,
                                                  uint64_t *value, unsigned size,
                                                  MemTxAttrs attrs)
{
    return htp_mmio_read(opaque, offset + CP_HTP_MTG_CDC_RECV_SEL_OFFSET - 4u,
                         value, size, attrs);
}

static MemTxResult htp_mtg_cdc_recv_sel_mmio_write(void *opaque, hwaddr offset,
                                                   uint64_t value, unsigned size,
                                                   MemTxAttrs attrs)
{
    return htp_mmio_write(opaque, offset + CP_HTP_MTG_CDC_RECV_SEL_OFFSET - 4u,
                          value, size, attrs);
}

/* The MTG_SYN_RECV_PERIOD/WINDOW/HSMODE/HSPERIOD region starts 0x1046c bytes after the first base. */
static MemTxResult htp_mtg_syn_recv_period_mmio_read(void *opaque, hwaddr offset,
                                                     uint64_t *value, unsigned size,
                                                     MemTxAttrs attrs)
{
    return htp_mmio_read(opaque, offset + CP_HTP_MTG_SYN_RECV_PERIOD_OFFSET - 4u,
                         value, size, attrs);
}

static MemTxResult htp_mtg_syn_recv_period_mmio_write(void *opaque, hwaddr offset,
                                                      uint64_t value, unsigned size,
                                                      MemTxAttrs attrs)
{
    return htp_mmio_write(opaque, offset + CP_HTP_MTG_SYN_RECV_PERIOD_OFFSET - 4u,
                          value, size, attrs);
}

/* The MTG_SYN_FINV_1/ASYNC_0/ASYNC_1 region starts 0x10248 bytes after the first base. */
static MemTxResult htp_mtg_syn_async_0_mmio_read(void *opaque, hwaddr offset,
                                                 uint64_t *value, unsigned size,
                                                 MemTxAttrs attrs)
{
    return htp_mmio_read(opaque, offset + CP_HTP_MTG_SYN_ASYNC_0_OFFSET - 4u,
                         value, size, attrs);
}

static MemTxResult htp_mtg_syn_async_0_mmio_write(void *opaque, hwaddr offset,
                                                  uint64_t value, unsigned size,
                                                  MemTxAttrs attrs)
{
    return htp_mmio_write(opaque, offset + CP_HTP_MTG_SYN_ASYNC_0_OFFSET - 4u,
                          value, size, attrs);
}

/* The MTG_CDC_ABB_SEL/OFST region starts 0xfc3c bytes after the first base. */
static MemTxResult htp_mtg_cdc_abb_sel_mmio_read(void *opaque, hwaddr offset,
                                                 uint64_t *value, unsigned size,
                                                 MemTxAttrs attrs)
{
    return htp_mmio_read(opaque, offset + CP_HTP_MTG_CDC_ABB_SEL_OFFSET - 4u,
                         value, size, attrs);
}

static MemTxResult htp_mtg_cdc_abb_sel_mmio_write(void *opaque, hwaddr offset,
                                                  uint64_t value, unsigned size,
                                                  MemTxAttrs attrs)
{
    return htp_mmio_write(opaque, offset + CP_HTP_MTG_CDC_ABB_SEL_OFFSET - 4u,
                          value, size, attrs);
}

/* The MTG_SYN_ABB_PERIOD/WINDOW region starts 0x10454 bytes after the first base. */
static MemTxResult htp_mtg_syn_abb_period_mmio_read(void *opaque, hwaddr offset,
                                                    uint64_t *value, unsigned size,
                                                    MemTxAttrs attrs)
{
    return htp_mmio_read(opaque, offset + CP_HTP_MTG_SYN_ABB_PERIOD_OFFSET - 4u,
                         value, size, attrs);
}

static MemTxResult htp_mtg_syn_abb_period_mmio_write(void *opaque, hwaddr offset,
                                                     uint64_t value, unsigned size,
                                                     MemTxAttrs attrs)
{
    return htp_mmio_write(opaque, offset + CP_HTP_MTG_SYN_ABB_PERIOD_OFFSET - 4u,
                          value, size, attrs);
}

/* The MTG_CDC_DMYVBB0_SEL/OFST region starts 0xfba4 bytes after the first base. */
static MemTxResult htp_mtg_cdc_dmyvbb0_sel_mmio_read(void *opaque, hwaddr offset,
                                                     uint64_t *value, unsigned size,
                                                     MemTxAttrs attrs)
{
    return htp_mmio_read(opaque, offset + CP_HTP_MTG_CDC_DMYVBB0_SEL_OFFSET - 4u,
                         value, size, attrs);
}

static MemTxResult htp_mtg_cdc_dmyvbb0_sel_mmio_write(void *opaque, hwaddr offset,
                                                      uint64_t value, unsigned size,
                                                      MemTxAttrs attrs)
{
    return htp_mmio_write(opaque, offset + CP_HTP_MTG_CDC_DMYVBB0_SEL_OFFSET - 4u,
                          value, size, attrs);
}

/* The MTG_CDC_REGLT1_SEL/OFST region starts 0xfc8c bytes after the first base. */
static MemTxResult htp_mtg_cdc_reglt1_sel_mmio_read(void *opaque, hwaddr offset,
                                                    uint64_t *value, unsigned size,
                                                    MemTxAttrs attrs)
{
    return htp_mmio_read(opaque, offset + CP_HTP_MTG_CDC_REGLT1_SEL_OFFSET - 4u,
                         value, size, attrs);
}

static MemTxResult htp_mtg_cdc_reglt1_sel_mmio_write(void *opaque, hwaddr offset,
                                                     uint64_t value, unsigned size,
                                                     MemTxAttrs attrs)
{
    return htp_mmio_write(opaque, offset + CP_HTP_MTG_CDC_REGLT1_SEL_OFFSET - 4u,
                          value, size, attrs);
}

/* The MTG_SYN_REGLT1_PERIOD region starts 0x104d4 bytes after the first base. */
static MemTxResult htp_mtg_syn_reglt1_period_mmio_read(void *opaque, hwaddr offset,
                                                       uint64_t *value, unsigned size,
                                                       MemTxAttrs attrs)
{
    return htp_mmio_read(opaque, offset + CP_HTP_MTG_SYN_REGLT1_PERIOD_OFFSET - 4u,
                         value, size, attrs);
}

static MemTxResult htp_mtg_syn_reglt1_period_mmio_write(void *opaque, hwaddr offset,
                                                        uint64_t value, unsigned size,
                                                        MemTxAttrs attrs)
{
    return htp_mmio_write(opaque, offset + CP_HTP_MTG_SYN_REGLT1_PERIOD_OFFSET - 4u,
                          value, size, attrs);
}

/* MTG_REG_SYN_FINV_0 is the single word directly below the index7 window. */
static MemTxResult htp_mtg_syn_finv_0_mmio_read(void *opaque, hwaddr offset,
                                               uint64_t *value, unsigned size,
                                               MemTxAttrs attrs)
{
    return htp_mmio_read(opaque, offset + CP_HTP_MTG_SYN_FINV_0_OFFSET,
                         value, size, attrs);
}

static MemTxResult htp_mtg_syn_finv_0_mmio_write(void *opaque, hwaddr offset,
                                                  uint64_t value, unsigned size,
                                                  MemTxAttrs attrs)
{
    return htp_mmio_write(opaque, offset + CP_HTP_MTG_SYN_FINV_0_OFFSET,
                          value, size, attrs);
}

/* The MTG_SYN_AUD_WINDOW/HALFPERIOD region starts 0x10464 bytes after the first base. */
static MemTxResult htp_mtg_syn_aud_window_mmio_read(void *opaque, hwaddr offset,
                                                    uint64_t *value, unsigned size,
                                                    MemTxAttrs attrs)
{
    return htp_mmio_read(opaque, offset + CP_HTP_MTG_SYN_AUD_WINDOW_OFFSET,
                         value, size, attrs);
}

static MemTxResult htp_mtg_syn_aud_window_mmio_write(void *opaque, hwaddr offset,
                                                     uint64_t value, unsigned size,
                                                     MemTxAttrs attrs)
{
    return htp_mmio_write(opaque, offset + CP_HTP_MTG_SYN_AUD_WINDOW_OFFSET,
                          value, size, attrs);
}

/* The MTG_CDC_DMYVBB3_SEL/OFST region is the 8 bytes at 0xf5410180. */
static MemTxResult htp_mtg_cdc_dmyvbb3_sel_mmio_read(void *opaque, hwaddr offset,
                                                     uint64_t *value, unsigned size,
                                                     MemTxAttrs attrs)
{
    return htp_mmio_read(opaque, offset + CP_HTP_MTG_CDC_DMYVBB3_SEL_OFFSET,
                         value, size, attrs);
}

static MemTxResult htp_mtg_cdc_dmyvbb3_sel_mmio_write(void *opaque, hwaddr offset,
                                                      uint64_t value, unsigned size,
                                                      MemTxAttrs attrs)
{
    return htp_mmio_write(opaque, offset + CP_HTP_MTG_CDC_DMYVBB3_SEL_OFFSET,
                          value, size, attrs);
}

/* The MTG_SYN_DMYVBB3_PERIOD/WINDOW/HSMODE/HSPERIOD region is the 16 bytes at 0xf5410930. */
static MemTxResult htp_mtg_syn_dmyvbb3_period_mmio_read(void *opaque, hwaddr offset,
                                                        uint64_t *value, unsigned size,
                                                        MemTxAttrs attrs)
{
    return htp_mmio_read(opaque, offset + CP_HTP_MTG_SYN_DMYVBB3_PERIOD_OFFSET,
                         value, size, attrs);
}

static MemTxResult htp_mtg_syn_dmyvbb3_period_mmio_write(void *opaque, hwaddr offset,
                                                         uint64_t value, unsigned size,
                                                         MemTxAttrs attrs)
{
    return htp_mmio_write(opaque, offset + CP_HTP_MTG_SYN_DMYVBB3_PERIOD_OFFSET,
                          value, size, attrs);
}

/* The MTG group SEL/OFST window is the 76 bytes at 0xf5410118 (g0..g9 SEL, g0..g8 OFST);
 * g9 OFST 0xf5410164 arrives through the DMYVBB0 SEL window that already covers it. */
static MemTxResult htp_mtg_group_sel_mmio_read(void *opaque, hwaddr offset,
                                               uint64_t *value, unsigned size,
                                               MemTxAttrs attrs)
{
    return htp_mmio_read(opaque, offset + (CP_HTP_MTG_GROUP_SEL_WINDOW_BASE - CP_HTP_WINDOW_BASE),
                         value, size, attrs);
}

static MemTxResult htp_mtg_group_sel_mmio_write(void *opaque, hwaddr offset,
                                                uint64_t value, unsigned size,
                                                MemTxAttrs attrs)
{
    return htp_mmio_write(opaque, offset + (CP_HTP_MTG_GROUP_SEL_WINDOW_BASE - CP_HTP_WINDOW_BASE),
                          value, size, attrs);
}

/* The MTG group PERIOD/WINDOW/HSMODE/HSPERIOD window is the 160 bytes at 0xf5410858. */
static MemTxResult htp_mtg_group_period_mmio_read(void *opaque, hwaddr offset,
                                                  uint64_t *value, unsigned size,
                                                  MemTxAttrs attrs)
{
    return htp_mmio_read(opaque, offset + (CP_HTP_MTG_GROUP_PERIOD_WINDOW_BASE - CP_HTP_WINDOW_BASE),
                         value, size, attrs);
}

static MemTxResult htp_mtg_group_period_mmio_write(void *opaque, hwaddr offset,
                                                   uint64_t value, unsigned size,
                                                   MemTxAttrs attrs)
{
    return htp_mmio_write(opaque, offset + (CP_HTP_MTG_GROUP_PERIOD_WINDOW_BASE - CP_HTP_WINDOW_BASE),
                          value, size, attrs);
}

/* The unnamed 0x5384a0 bit-table words, 16 bytes at 0xf5410828. */
static MemTxResult htp_bit_table_mmio_read(void *opaque, hwaddr offset,
                                           uint64_t *value, unsigned size,
                                           MemTxAttrs attrs)
{
    return htp_mmio_read(opaque, offset + CP_HTP_BIT_TABLE_828_OFFSET,
                         value, size, attrs);
}

static MemTxResult htp_bit_table_mmio_write(void *opaque, hwaddr offset,
                                            uint64_t value, unsigned size,
                                            MemTxAttrs attrs)
{
    return htp_mmio_write(opaque, offset + CP_HTP_BIT_TABLE_828_OFFSET,
                          value, size, attrs);
}

/* VPH_PNL SEL/OFST, 8 bytes at 0xf54101b8. */
static MemTxResult htp_vph_pnl_sel_mmio_read(void *opaque, hwaddr offset,
                                             uint64_t *value, unsigned size,
                                             MemTxAttrs attrs)
{
    return htp_mmio_read(opaque, offset + CP_HTP_VPH_PNL_SEL_OFFSET,
                         value, size, attrs);
}
static MemTxResult htp_vph_pnl_sel_mmio_write(void *opaque, hwaddr offset,
                                              uint64_t value, unsigned size,
                                              MemTxAttrs attrs)
{
    return htp_mmio_write(opaque, offset + CP_HTP_VPH_PNL_SEL_OFFSET,
                          value, size, attrs);
}

/* VPH_PNL PERIOD/WINDOW, 8 bytes at 0xf54109a0. */
static MemTxResult htp_vph_pnl_period_mmio_read(void *opaque, hwaddr offset,
                                                uint64_t *value, unsigned size,
                                                MemTxAttrs attrs)
{
    return htp_mmio_read(opaque, offset + CP_HTP_VPH_PNL_PERIOD_OFFSET,
                         value, size, attrs);
}
static MemTxResult htp_vph_pnl_period_mmio_write(void *opaque, hwaddr offset,
                                                 uint64_t value, unsigned size,
                                                 MemTxAttrs attrs)
{
    return htp_mmio_write(opaque, offset + CP_HTP_VPH_PNL_PERIOD_OFFSET,
                          value, size, attrs);
}

/* DMYVBB1 SEL/OFST, 8 bytes at 0xf5410170. */
static MemTxResult htp_dmyvbb1_sel_mmio_read(void *opaque, hwaddr offset,
                                             uint64_t *value, unsigned size,
                                             MemTxAttrs attrs)
{
    return htp_mmio_read(opaque, offset + CP_HTP_DMYVBB1_SEL_OFFSET,
                         value, size, attrs);
}
static MemTxResult htp_dmyvbb1_sel_mmio_write(void *opaque, hwaddr offset,
                                              uint64_t value, unsigned size,
                                              MemTxAttrs attrs)
{
    return htp_mmio_write(opaque, offset + CP_HTP_DMYVBB1_SEL_OFFSET,
                          value, size, attrs);
}

/* DMYVBB1 PERIOD/WINDOW/HSMODE/HSPERIOD, 16 bytes at 0xf5410910. */
static MemTxResult htp_dmyvbb1_period_mmio_read(void *opaque, hwaddr offset,
                                                uint64_t *value, unsigned size,
                                                MemTxAttrs attrs)
{
    return htp_mmio_read(opaque, offset + CP_HTP_DMYVBB1_PERIOD_OFFSET,
                         value, size, attrs);
}
static MemTxResult htp_dmyvbb1_period_mmio_write(void *opaque, hwaddr offset,
                                                 uint64_t value, unsigned size,
                                                 MemTxAttrs attrs)
{
    return htp_mmio_write(opaque, offset + CP_HTP_DMYVBB1_PERIOD_OFFSET,
                          value, size, attrs);
}

/* FCS SEL/OFST, 8 bytes at 0xf5410240. */
static MemTxResult htp_fcs_sel_mmio_read(void *opaque, hwaddr offset,
                                         uint64_t *value, unsigned size,
                                         MemTxAttrs attrs)
{
    return htp_mmio_read(opaque, offset + CP_HTP_FCS_SEL_OFFSET,
                         value, size, attrs);
}
static MemTxResult htp_fcs_sel_mmio_write(void *opaque, hwaddr offset,
                                          uint64_t value, unsigned size,
                                          MemTxAttrs attrs)
{
    return htp_mmio_write(opaque, offset + CP_HTP_FCS_SEL_OFFSET,
                          value, size, attrs);
}

/* FCS PERIOD/WINDOW, 8 bytes at 0xf5410a80. */
static MemTxResult htp_fcs_period_mmio_read(void *opaque, hwaddr offset,
                                            uint64_t *value, unsigned size,
                                            MemTxAttrs attrs)
{
    return htp_mmio_read(opaque, offset + CP_HTP_FCS_PERIOD_OFFSET,
                         value, size, attrs);
}
static MemTxResult htp_fcs_period_mmio_write(void *opaque, hwaddr offset,
                                             uint64_t value, unsigned size,
                                             MemTxAttrs attrs)
{
    return htp_mmio_write(opaque, offset + CP_HTP_FCS_PERIOD_OFFSET,
                          value, size, attrs);
}

/* FCS 0xf5405000, a plain 32-bit store/read word. */
static MemTxResult htp_fcs_5000_mmio_read(void *opaque, hwaddr offset,
                                          uint64_t *value, unsigned size,
                                          MemTxAttrs attrs)
{
    return htp_mmio_read(opaque, offset + CP_HTP_FCS_5000_OFFSET,
                         value, size, attrs);
}
static MemTxResult htp_fcs_5000_mmio_write(void *opaque, hwaddr offset,
                                           uint64_t value, unsigned size,
                                           MemTxAttrs attrs)
{
    return htp_mmio_write(opaque, offset + CP_HTP_FCS_5000_OFFSET,
                          value, size, attrs);
}

/* MTG_LNZCV SEL/OFST, 8 bytes at 0xf5410228. */
static MemTxResult htp_mtg_lnzcv_sel_mmio_read(void *opaque, hwaddr offset,
                                               uint64_t *value, unsigned size,
                                               MemTxAttrs attrs)
{
    return htp_mmio_read(opaque, offset + CP_HTP_MTG_LNZCV_SEL_OFFSET,
                         value, size, attrs);
}

static MemTxResult htp_mtg_lnzcv_sel_mmio_write(void *opaque, hwaddr offset,
                                                uint64_t value, unsigned size,
                                                MemTxAttrs attrs)
{
    return htp_mmio_write(opaque, offset + CP_HTP_MTG_LNZCV_SEL_OFFSET,
                          value, size, attrs);
}

/* MTG_LNZCV PERIOD/WINDOW, 8 bytes at 0xf5410a58. */
static MemTxResult htp_mtg_lnzcv_period_mmio_read(void *opaque, hwaddr offset,
                                                  uint64_t *value, unsigned size,
                                                  MemTxAttrs attrs)
{
    return htp_mmio_read(opaque, offset + CP_HTP_MTG_LNZCV_PERIOD_OFFSET,
                         value, size, attrs);
}

static MemTxResult htp_mtg_lnzcv_period_mmio_write(void *opaque, hwaddr offset,
                                                   uint64_t value, unsigned size,
                                                   MemTxAttrs attrs)
{
    return htp_mmio_write(opaque, offset + CP_HTP_MTG_LNZCV_PERIOD_OFFSET,
                          value, size, attrs);
}

/* ZPD SEL only; OFST 0xf541024c is the existing REGLT1 SEL window's first word. */
static MemTxResult htp_mtg_zpd_sel_mmio_read(void *opaque, hwaddr offset,
                                             uint64_t *value, unsigned size,
                                             MemTxAttrs attrs)
{
    return htp_mmio_read(opaque, offset + CP_HTP_MTG_ZPD_SEL_OFFSET,
                         value, size, attrs);
}

static MemTxResult htp_mtg_zpd_sel_mmio_write(void *opaque, hwaddr offset,
                                              uint64_t value, unsigned size,
                                              MemTxAttrs attrs)
{
    return htp_mmio_write(opaque, offset + CP_HTP_MTG_ZPD_SEL_OFFSET,
                          value, size, attrs);
}

/* ZPD PERIOD/WINDOW/HSMODE, 12 bytes at 0xf5410a88; HSPERIOD 0xf5410a94
 * is the existing REGLT1 PERIOD window's first word. */
static MemTxResult htp_mtg_zpd_period_mmio_read(void *opaque, hwaddr offset,
                                                uint64_t *value, unsigned size,
                                                MemTxAttrs attrs)
{
    return htp_mmio_read(opaque, offset + CP_HTP_MTG_ZPD_PERIOD_OFFSET,
                         value, size, attrs);
}

static MemTxResult htp_mtg_zpd_period_mmio_write(void *opaque, hwaddr offset,
                                                 uint64_t value, unsigned size,
                                                 MemTxAttrs attrs)
{
    return htp_mmio_write(opaque, offset + CP_HTP_MTG_ZPD_PERIOD_OFFSET,
                          value, size, attrs);
}

/* The shared MTG_SYN_DMYVBB0_PERIOD/WINDOW/HSMODE/HSPERIOD region starts 0x1033c bytes after the first base. */
static MemTxResult htp_mtg_syn_dmyvbb0_period_mmio_read(void *opaque, hwaddr offset,
                                                        uint64_t *value, unsigned size,
                                                        MemTxAttrs attrs)
{
    return htp_mmio_read(opaque, offset + CP_HTP_MTG_SYN_DMYVBB0_PERIOD_OFFSET - 4u,
                         value, size, attrs);
}

static MemTxResult htp_mtg_syn_dmyvbb0_period_mmio_write(void *opaque, hwaddr offset,
                                                         uint64_t value, unsigned size,
                                                         MemTxAttrs attrs)
{
    return htp_mmio_write(opaque, offset + CP_HTP_MTG_SYN_DMYVBB0_PERIOD_OFFSET - 4u,
                          value, size, attrs);
}

static const MemoryRegionOps htp_ops = {
    .read_with_attrs = htp_mmio_read,
    .write_with_attrs = htp_mmio_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = {
        .min_access_size = 4, .max_access_size = 4, .unaligned = false,
        .accepts = htp_accepts,
    },
    .impl = { .min_access_size = 4, .max_access_size = 4, .unaligned = false },
};

static const MemoryRegionOps htp_dd4_ops = {
    .read_with_attrs = htp_dd4_mmio_read,
    .write_with_attrs = htp_dd4_mmio_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = {
        .min_access_size = 4, .max_access_size = 4, .unaligned = false,
        .accepts = htp_accepts,
    },
    .impl = { .min_access_size = 4, .max_access_size = 4, .unaligned = false },
};

static const MemoryRegionOps htp_8038_ops = {
    .read_with_attrs = htp_8038_mmio_read,
    .write_with_attrs = htp_8038_mmio_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = {
        .min_access_size = 4, .max_access_size = 4, .unaligned = false,
        .accepts = htp_accepts,
    },
    .impl = { .min_access_size = 4, .max_access_size = 4, .unaligned = false },
};

static const MemoryRegionOps htp_mtg_sel_ops = {
    .read_with_attrs = htp_mtg_sel_mmio_read,
    .write_with_attrs = htp_mtg_sel_mmio_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = {
        .min_access_size = 4, .max_access_size = 4, .unaligned = false,
        .accepts = htp_accepts,
    },
    .impl = { .min_access_size = 4, .max_access_size = 4, .unaligned = false },
};

static const MemoryRegionOps htp_mtg_ref_det_ops = {
    .read_with_attrs = htp_mtg_ref_det_mmio_read,
    .write_with_attrs = htp_mtg_ref_det_mmio_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = {
        .min_access_size = 4, .max_access_size = 4, .unaligned = false,
        .accepts = htp_accepts,
    },
    .impl = { .min_access_size = 4, .max_access_size = 4, .unaligned = false },
};

static const MemoryRegionOps htp_mtg_cdc_recv_sel_ops = {
    .read_with_attrs = htp_mtg_cdc_recv_sel_mmio_read,
    .write_with_attrs = htp_mtg_cdc_recv_sel_mmio_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = {
        .min_access_size = 4, .max_access_size = 4, .unaligned = false,
        .accepts = htp_accepts,
    },
    .impl = { .min_access_size = 4, .max_access_size = 4, .unaligned = false },
};

static const MemoryRegionOps htp_mtg_syn_recv_period_ops = {
    .read_with_attrs = htp_mtg_syn_recv_period_mmio_read,
    .write_with_attrs = htp_mtg_syn_recv_period_mmio_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = {
        .min_access_size = 4, .max_access_size = 4, .unaligned = false,
        .accepts = htp_accepts,
    },
    .impl = { .min_access_size = 4, .max_access_size = 4, .unaligned = false },
};

static const MemoryRegionOps htp_mtg_syn_async_0_ops = {
    .read_with_attrs = htp_mtg_syn_async_0_mmio_read,
    .write_with_attrs = htp_mtg_syn_async_0_mmio_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = {
        .min_access_size = 4, .max_access_size = 4, .unaligned = false,
        .accepts = htp_accepts,
    },
    .impl = { .min_access_size = 4, .max_access_size = 4, .unaligned = false },
};

static const MemoryRegionOps htp_mtg_cdc_abb_sel_ops = {
    .read_with_attrs = htp_mtg_cdc_abb_sel_mmio_read,
    .write_with_attrs = htp_mtg_cdc_abb_sel_mmio_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = {
        .min_access_size = 4, .max_access_size = 4, .unaligned = false,
        .accepts = htp_accepts,
    },
    .impl = { .min_access_size = 4, .max_access_size = 4, .unaligned = false },
};

static const MemoryRegionOps htp_mtg_syn_abb_period_ops = {
    .read_with_attrs = htp_mtg_syn_abb_period_mmio_read,
    .write_with_attrs = htp_mtg_syn_abb_period_mmio_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = {
        .min_access_size = 4, .max_access_size = 4, .unaligned = false,
        .accepts = htp_accepts,
    },
    .impl = { .min_access_size = 4, .max_access_size = 4, .unaligned = false },
};

static const MemoryRegionOps htp_mtg_cdc_dmyvbb0_sel_ops = {
    .read_with_attrs = htp_mtg_cdc_dmyvbb0_sel_mmio_read,
    .write_with_attrs = htp_mtg_cdc_dmyvbb0_sel_mmio_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = {
        .min_access_size = 4, .max_access_size = 4, .unaligned = false,
        .accepts = htp_accepts,
    },
    .impl = { .min_access_size = 4, .max_access_size = 4, .unaligned = false },
};

static const MemoryRegionOps htp_mtg_cdc_reglt1_sel_ops = {
    .read_with_attrs = htp_mtg_cdc_reglt1_sel_mmio_read,
    .write_with_attrs = htp_mtg_cdc_reglt1_sel_mmio_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = {
        .min_access_size = 4, .max_access_size = 4, .unaligned = false,
        .accepts = htp_accepts,
    },
    .impl = { .min_access_size = 4, .max_access_size = 4, .unaligned = false },
};

static const MemoryRegionOps htp_mtg_syn_reglt1_period_ops = {
    .read_with_attrs = htp_mtg_syn_reglt1_period_mmio_read,
    .write_with_attrs = htp_mtg_syn_reglt1_period_mmio_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = {
        .min_access_size = 4, .max_access_size = 4, .unaligned = false,
        .accepts = htp_accepts,
    },
    .impl = { .min_access_size = 4, .max_access_size = 4, .unaligned = false },
};

static const MemoryRegionOps htp_mtg_syn_dmyvbb0_period_ops = {
    .read_with_attrs = htp_mtg_syn_dmyvbb0_period_mmio_read,
    .write_with_attrs = htp_mtg_syn_dmyvbb0_period_mmio_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = {
        .min_access_size = 4, .max_access_size = 4, .unaligned = false,
        .accepts = htp_accepts,
    },
    .impl = { .min_access_size = 4, .max_access_size = 4, .unaligned = false },
};

static const MemoryRegionOps htp_mtg_syn_finv_0_ops = {
    .read_with_attrs = htp_mtg_syn_finv_0_mmio_read,
    .write_with_attrs = htp_mtg_syn_finv_0_mmio_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = {
        .min_access_size = 4, .max_access_size = 4, .unaligned = false,
        .accepts = htp_accepts,
    },
    .impl = { .min_access_size = 4, .max_access_size = 4, .unaligned = false },
};

static const MemoryRegionOps htp_mtg_syn_aud_window_ops = {
    .read_with_attrs = htp_mtg_syn_aud_window_mmio_read,
    .write_with_attrs = htp_mtg_syn_aud_window_mmio_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = {
        .min_access_size = 4, .max_access_size = 4, .unaligned = false,
        .accepts = htp_accepts,
    },
    .impl = { .min_access_size = 4, .max_access_size = 4, .unaligned = false },
};

static const MemoryRegionOps htp_mtg_cdc_dmyvbb3_sel_ops = {
    .read_with_attrs = htp_mtg_cdc_dmyvbb3_sel_mmio_read,
    .write_with_attrs = htp_mtg_cdc_dmyvbb3_sel_mmio_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = {
        .min_access_size = 4, .max_access_size = 4, .unaligned = false,
        .accepts = htp_accepts,
    },
    .impl = { .min_access_size = 4, .max_access_size = 4, .unaligned = false },
};

static const MemoryRegionOps htp_mtg_syn_dmyvbb3_period_ops = {
    .read_with_attrs = htp_mtg_syn_dmyvbb3_period_mmio_read,
    .write_with_attrs = htp_mtg_syn_dmyvbb3_period_mmio_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = {
        .min_access_size = 4, .max_access_size = 4, .unaligned = false,
        .accepts = htp_accepts,
    },
    .impl = { .min_access_size = 4, .max_access_size = 4, .unaligned = false },
};

static const MemoryRegionOps htp_mtg_group_sel_ops = {
    .read_with_attrs = htp_mtg_group_sel_mmio_read,
    .write_with_attrs = htp_mtg_group_sel_mmio_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = {
        .min_access_size = 4, .max_access_size = 4, .unaligned = false,
        .accepts = htp_accepts,
    },
    .impl = { .min_access_size = 4, .max_access_size = 4, .unaligned = false },
};

static const MemoryRegionOps htp_mtg_group_period_ops = {
    .read_with_attrs = htp_mtg_group_period_mmio_read,
    .write_with_attrs = htp_mtg_group_period_mmio_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = {
        .min_access_size = 4, .max_access_size = 4, .unaligned = false,
        .accepts = htp_accepts,
    },
    .impl = { .min_access_size = 4, .max_access_size = 4, .unaligned = false },
};

static const MemoryRegionOps htp_mtg_lnzcv_sel_ops = {
    .read_with_attrs = htp_mtg_lnzcv_sel_mmio_read,
    .write_with_attrs = htp_mtg_lnzcv_sel_mmio_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = {
        .min_access_size = 4, .max_access_size = 4, .unaligned = false,
        .accepts = htp_accepts,
    },
    .impl = { .min_access_size = 4, .max_access_size = 4, .unaligned = false },
};

static const MemoryRegionOps htp_mtg_lnzcv_period_ops = {
    .read_with_attrs = htp_mtg_lnzcv_period_mmio_read,
    .write_with_attrs = htp_mtg_lnzcv_period_mmio_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = {
        .min_access_size = 4, .max_access_size = 4, .unaligned = false,
        .accepts = htp_accepts,
    },
    .impl = { .min_access_size = 4, .max_access_size = 4, .unaligned = false },
};

static const MemoryRegionOps htp_mtg_zpd_sel_ops = {
    .read_with_attrs = htp_mtg_zpd_sel_mmio_read,
    .write_with_attrs = htp_mtg_zpd_sel_mmio_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = {
        .min_access_size = 4, .max_access_size = 4, .unaligned = false,
        .accepts = htp_accepts,
    },
    .impl = { .min_access_size = 4, .max_access_size = 4, .unaligned = false },
};

static const MemoryRegionOps htp_mtg_zpd_period_ops = {
    .read_with_attrs = htp_mtg_zpd_period_mmio_read,
    .write_with_attrs = htp_mtg_zpd_period_mmio_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = {
        .min_access_size = 4, .max_access_size = 4, .unaligned = false,
        .accepts = htp_accepts,
    },
    .impl = { .min_access_size = 4, .max_access_size = 4, .unaligned = false },
};

static const MemoryRegionOps htp_bit_table_ops = {
    .read_with_attrs = htp_bit_table_mmio_read,
    .write_with_attrs = htp_bit_table_mmio_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = {
        .min_access_size = 4, .max_access_size = 4, .unaligned = false,
        .accepts = htp_accepts,
    },
    .impl = { .min_access_size = 4, .max_access_size = 4, .unaligned = false },
};

static const MemoryRegionOps htp_vph_pnl_sel_ops = {
    .read_with_attrs = htp_vph_pnl_sel_mmio_read,
    .write_with_attrs = htp_vph_pnl_sel_mmio_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = { .min_access_size = 4, .max_access_size = 4, .unaligned = false, .accepts = htp_accepts },
    .impl = { .min_access_size = 4, .max_access_size = 4, .unaligned = false },
};
static const MemoryRegionOps htp_vph_pnl_period_ops = {
    .read_with_attrs = htp_vph_pnl_period_mmio_read,
    .write_with_attrs = htp_vph_pnl_period_mmio_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = { .min_access_size = 4, .max_access_size = 4, .unaligned = false, .accepts = htp_accepts },
    .impl = { .min_access_size = 4, .max_access_size = 4, .unaligned = false },
};
static const MemoryRegionOps htp_dmyvbb1_sel_ops = {
    .read_with_attrs = htp_dmyvbb1_sel_mmio_read,
    .write_with_attrs = htp_dmyvbb1_sel_mmio_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = { .min_access_size = 4, .max_access_size = 4, .unaligned = false, .accepts = htp_accepts },
    .impl = { .min_access_size = 4, .max_access_size = 4, .unaligned = false },
};
static const MemoryRegionOps htp_dmyvbb1_period_ops = {
    .read_with_attrs = htp_dmyvbb1_period_mmio_read,
    .write_with_attrs = htp_dmyvbb1_period_mmio_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = { .min_access_size = 4, .max_access_size = 4, .unaligned = false, .accepts = htp_accepts },
    .impl = { .min_access_size = 4, .max_access_size = 4, .unaligned = false },
};
static const MemoryRegionOps htp_fcs_sel_ops = {
    .read_with_attrs = htp_fcs_sel_mmio_read,
    .write_with_attrs = htp_fcs_sel_mmio_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = { .min_access_size = 4, .max_access_size = 4, .unaligned = false, .accepts = htp_accepts },
    .impl = { .min_access_size = 4, .max_access_size = 4, .unaligned = false },
};
static const MemoryRegionOps htp_fcs_period_ops = {
    .read_with_attrs = htp_fcs_period_mmio_read,
    .write_with_attrs = htp_fcs_period_mmio_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = { .min_access_size = 4, .max_access_size = 4, .unaligned = false, .accepts = htp_accepts },
    .impl = { .min_access_size = 4, .max_access_size = 4, .unaligned = false },
};
static const MemoryRegionOps htp_fcs_5000_ops = {
    .read_with_attrs = htp_fcs_5000_mmio_read,
    .write_with_attrs = htp_fcs_5000_mmio_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = { .min_access_size = 4, .max_access_size = 4, .unaligned = false, .accepts = htp_accepts },
    .impl = { .min_access_size = 4, .max_access_size = 4, .unaligned = false },
};
static void htp_device_reset(DeviceState *dev)
{
    CpHtpState *s = CP_HTP(dev);

    (void)cp_htp_init(&s->state);
    s->logged = 0;
}

static void htp_realize(DeviceState *dev, Error **errp)
{
    CpHtpState *s = CP_HTP(dev);

    (void)errp;
    htp_device_reset(dev);
    memory_region_init_io(&s->regs, OBJECT(dev), &htp_ops, s,
                          TYPE_CP_HTP, CP_HTP_WINDOW_SIZE);
    sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs);
    memory_region_init_io(&s->regs_dd4, OBJECT(dev), &htp_dd4_ops, s,
                          TYPE_CP_HTP "-dd4", CP_HTP_DD4_WINDOW_SIZE);
    sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs_dd4);
    memory_region_init_io(&s->regs_8038, OBJECT(dev), &htp_8038_ops, s,
                          TYPE_CP_HTP "-frcrtg2", CP_HTP_8038_WINDOW_SIZE);
    sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs_8038);
    memory_region_init_io(&s->regs_mtg_sel, OBJECT(dev), &htp_mtg_sel_ops, s,
                          TYPE_CP_HTP "-mtg-sel", CP_HTP_MTG_SEL_WINDOW_SIZE);
    sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs_mtg_sel);
    memory_region_init_io(&s->regs_mtg_ref_det, OBJECT(dev), &htp_mtg_ref_det_ops, s,
                          TYPE_CP_HTP "-mtg-ref-det", CP_HTP_MTG_REF_DET_WINDOW_SIZE);
    sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs_mtg_ref_det);
    memory_region_init_io(&s->regs_mtg_cdc_recv_sel, OBJECT(dev),
                          &htp_mtg_cdc_recv_sel_ops, s,
                          TYPE_CP_HTP "-mtg-cdc-recv-sel",
                          CP_HTP_MTG_CDC_RECV_SEL_WINDOW_SIZE);
    sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs_mtg_cdc_recv_sel);
    memory_region_init_io(&s->regs_mtg_syn_recv_period, OBJECT(dev),
                          &htp_mtg_syn_recv_period_ops, s,
                          TYPE_CP_HTP "-mtg-syn-recv-period",
                          CP_HTP_MTG_SYN_RECV_PERIOD_WINDOW_SIZE);
    sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs_mtg_syn_recv_period);
    memory_region_init_io(&s->regs_mtg_syn_async_0, OBJECT(dev),
                          &htp_mtg_syn_async_0_ops, s,
                          TYPE_CP_HTP "-mtg-syn-async-0",
                          CP_HTP_MTG_SYN_ASYNC_0_WINDOW_SIZE);
    sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs_mtg_syn_async_0);
    memory_region_init_io(&s->regs_mtg_cdc_abb_sel, OBJECT(dev),
                          &htp_mtg_cdc_abb_sel_ops, s,
                          TYPE_CP_HTP "-mtg-cdc-abb-sel",
                          CP_HTP_MTG_CDC_ABB_SEL_WINDOW_SIZE);
    sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs_mtg_cdc_abb_sel);
    memory_region_init_io(&s->regs_mtg_syn_abb_period, OBJECT(dev),
                          &htp_mtg_syn_abb_period_ops, s,
                          TYPE_CP_HTP "-mtg-syn-abb-period",
                          CP_HTP_MTG_SYN_ABB_PERIOD_WINDOW_SIZE);
    sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs_mtg_syn_abb_period);
    memory_region_init_io(&s->regs_mtg_cdc_dmyvbb0_sel, OBJECT(dev),
                          &htp_mtg_cdc_dmyvbb0_sel_ops, s,
                          TYPE_CP_HTP "-mtg-cdc-dmyvbb0-sel",
                          CP_HTP_MTG_CDC_DMYVBB0_SEL_WINDOW_SIZE);
    sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs_mtg_cdc_dmyvbb0_sel);
    memory_region_init_io(&s->regs_mtg_syn_dmyvbb0_period, OBJECT(dev),
                          &htp_mtg_syn_dmyvbb0_period_ops, s,
                          TYPE_CP_HTP "-mtg-syn-dmyvbb0-period",
                          CP_HTP_MTG_SYN_DMYVBB0_PERIOD_WINDOW_SIZE);
    sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs_mtg_syn_dmyvbb0_period);
    memory_region_init_io(&s->regs_mtg_cdc_reglt1_sel, OBJECT(dev),
                          &htp_mtg_cdc_reglt1_sel_ops, s,
                          TYPE_CP_HTP "-mtg-cdc-reglt1-sel",
                          CP_HTP_MTG_CDC_REGLT1_SEL_WINDOW_SIZE);
    sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs_mtg_cdc_reglt1_sel);
    /* Append index13; all earlier HTP MMIO indices retain their meanings. */
    memory_region_init_io(&s->regs_mtg_syn_reglt1_period, OBJECT(dev),
                          &htp_mtg_syn_reglt1_period_ops, s,
                          TYPE_CP_HTP "-mtg-syn-reglt1-period",
                          CP_HTP_MTG_SYN_REGLT1_PERIOD_WINDOW_SIZE);
    sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs_mtg_syn_reglt1_period);
    /* Append index14/index15; all earlier HTP MMIO indices retain their meanings. */
    memory_region_init_io(&s->regs_mtg_syn_finv_0, OBJECT(dev),
                          &htp_mtg_syn_finv_0_ops, s,
                          TYPE_CP_HTP "-mtg-syn-finv-0",
                          CP_HTP_MTG_SYN_FINV_0_WINDOW_SIZE);
    sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs_mtg_syn_finv_0);
    memory_region_init_io(&s->regs_mtg_syn_aud_window, OBJECT(dev),
                          &htp_mtg_syn_aud_window_ops, s,
                          TYPE_CP_HTP "-mtg-syn-aud-window",
                          CP_HTP_MTG_SYN_AUD_WINDOW_WINDOW_SIZE);
    sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs_mtg_syn_aud_window);
    /* Append index16/index17; all earlier HTP MMIO indices retain their meanings. */
    memory_region_init_io(&s->regs_mtg_cdc_dmyvbb3_sel, OBJECT(dev),
                          &htp_mtg_cdc_dmyvbb3_sel_ops, s,
                          TYPE_CP_HTP "-mtg-cdc-dmyvbb3-sel",
                          CP_HTP_MTG_CDC_DMYVBB3_SEL_WINDOW_SIZE);
    sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs_mtg_cdc_dmyvbb3_sel);
    memory_region_init_io(&s->regs_mtg_syn_dmyvbb3_period, OBJECT(dev),
                          &htp_mtg_syn_dmyvbb3_period_ops, s,
                          TYPE_CP_HTP "-mtg-syn-dmyvbb3-period",
                          CP_HTP_MTG_SYN_DMYVBB3_PERIOD_WINDOW_SIZE);
    sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs_mtg_syn_dmyvbb3_period);
    /* Append index18/index19; all earlier HTP MMIO indices retain their meanings. */
    memory_region_init_io(&s->regs_mtg_group_sel, OBJECT(dev),
                          &htp_mtg_group_sel_ops, s,
                          TYPE_CP_HTP "-mtg-group-sel",
                          CP_HTP_MTG_GROUP_SEL_WINDOW_SIZE);
    sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs_mtg_group_sel);
    memory_region_init_io(&s->regs_mtg_group_period, OBJECT(dev),
                          &htp_mtg_group_period_ops, s,
                          TYPE_CP_HTP "-mtg-group-period",
                          CP_HTP_MTG_GROUP_PERIOD_WINDOW_SIZE);
    sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs_mtg_group_period);
    /* Append index20..index23; all earlier HTP MMIO indices retain their meanings. */
    memory_region_init_io(&s->regs_mtg_lnzcv_sel, OBJECT(dev),
                          &htp_mtg_lnzcv_sel_ops, s,
                          TYPE_CP_HTP "-mtg-lnzcv-sel",
                          CP_HTP_MTG_LNZCV_SEL_WINDOW_SIZE);
    sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs_mtg_lnzcv_sel);
    memory_region_init_io(&s->regs_mtg_zpd_sel, OBJECT(dev),
                          &htp_mtg_zpd_sel_ops, s,
                          TYPE_CP_HTP "-mtg-zpd-sel",
                          CP_HTP_MTG_ZPD_SEL_WINDOW_SIZE);
    sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs_mtg_zpd_sel);
    memory_region_init_io(&s->regs_mtg_lnzcv_period, OBJECT(dev),
                          &htp_mtg_lnzcv_period_ops, s,
                          TYPE_CP_HTP "-mtg-lnzcv-period",
                          CP_HTP_MTG_LNZCV_PERIOD_WINDOW_SIZE);
    sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs_mtg_lnzcv_period);
    memory_region_init_io(&s->regs_mtg_zpd_period, OBJECT(dev),
                          &htp_mtg_zpd_period_ops, s,
                          TYPE_CP_HTP "-mtg-zpd-period",
                          CP_HTP_MTG_ZPD_PERIOD_WINDOW_SIZE);
    sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs_mtg_zpd_period);
    /* Append index24; all earlier HTP MMIO indices retain their meanings. */
    memory_region_init_io(&s->regs_bit_table, OBJECT(dev),
                          &htp_bit_table_ops, s,
                          TYPE_CP_HTP "-bit-table",
                          CP_HTP_BIT_TABLE_WINDOW_SIZE);
    sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs_bit_table);
    /* Append index25..index31; all earlier HTP MMIO indices retain their meanings. */
    memory_region_init_io(&s->regs_vph_pnl_sel, OBJECT(dev),
                          &htp_vph_pnl_sel_ops, s,
                          TYPE_CP_HTP "-vph-pnl-sel",
                          CP_HTP_VPH_PNL_SEL_WINDOW_SIZE);
    sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs_vph_pnl_sel);
    memory_region_init_io(&s->regs_vph_pnl_period, OBJECT(dev),
                          &htp_vph_pnl_period_ops, s,
                          TYPE_CP_HTP "-vph-pnl-period",
                          CP_HTP_VPH_PNL_PERIOD_WINDOW_SIZE);
    sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs_vph_pnl_period);
    memory_region_init_io(&s->regs_dmyvbb1_sel, OBJECT(dev),
                          &htp_dmyvbb1_sel_ops, s,
                          TYPE_CP_HTP "-dmyvbb1-sel",
                          CP_HTP_DMYVBB1_SEL_WINDOW_SIZE);
    sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs_dmyvbb1_sel);
    memory_region_init_io(&s->regs_dmyvbb1_period, OBJECT(dev),
                          &htp_dmyvbb1_period_ops, s,
                          TYPE_CP_HTP "-dmyvbb1-period",
                          CP_HTP_DMYVBB1_PERIOD_WINDOW_SIZE);
    sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs_dmyvbb1_period);
    memory_region_init_io(&s->regs_fcs_sel, OBJECT(dev),
                          &htp_fcs_sel_ops, s,
                          TYPE_CP_HTP "-fcs-sel",
                          CP_HTP_FCS_SEL_WINDOW_SIZE);
    sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs_fcs_sel);
    memory_region_init_io(&s->regs_fcs_period, OBJECT(dev),
                          &htp_fcs_period_ops, s,
                          TYPE_CP_HTP "-fcs-period",
                          CP_HTP_FCS_PERIOD_WINDOW_SIZE);
    sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs_fcs_period);
    memory_region_init_io(&s->regs_fcs_5000, OBJECT(dev),
                          &htp_fcs_5000_ops, s,
                          TYPE_CP_HTP "-fcs-5000",
                          CP_HTP_FCS_5000_WINDOW_SIZE);
    sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs_fcs_5000);
}

/* r69: companion sysbus device for HTP words that are not adjacent to any of the 32
 * windows of the main device (QDEV_MAX_MMIO is 32). It owns no register state and no
 * log: every access is forwarded to the main device's core dispatch, so the shared
 * register state and the CP_HTP log counter exist exactly once. */
#define TYPE_CP_HTP_EXT "a7c2-cp-htp-ext"
#define CP_HTP_EXT_LEGACY 14u
#define CP_HTP_EXT_SLOTS (CP_HTP_EXT_LEGACY + 4u * CP_HTP_SELECTOR_COUNT + 1u)
_Static_assert(CP_HTP_EXT_SLOTS <= QDEV_MAX_MMIO, "HTP companion MMIO limit");
OBJECT_DECLARE_SIMPLE_TYPE(CpHtpExtState, CP_HTP_EXT)
struct CpHtpExtSlot {
    CpHtpExtState *ext;
    /* Core offset relative to CP_HTP_WINDOW_BASE, or the absolute address of a word below that base (r104). */
    hwaddr dispatch;
};
struct CpHtpExtState {
    SysBusDevice parent_obj;
    CpHtpState *htp;
    struct CpHtpExtSlot slot[CP_HTP_EXT_SLOTS];
    MemoryRegion regs[CP_HTP_EXT_SLOTS];
    bool r130_words;
    bool r131_words;
    bool r132_words;
    bool r133_words;
    int32_t r134_bank; /* -1: none; 0..CP_HTP_R134_BANK_COUNT-1: one bank of the TBH word table */
    int32_t r136_bank; /* -1: none; 0..CP_HTP_R136_BANK_COUNT-1: one bank of the BFI target region */
    int32_t r138_bank; /* -1: none; 0: four first-base descriptor helper words */
    int32_t r142_bank; /* -1: none; 0: four first-base descriptor helper words */
    int32_t r144_bank; /* -1: none; 0: four first-base descriptor helper words */
    int32_t r145_bank; /* -1: none; 0: four first-base descriptor helper words */
    int32_t r149_bank; /* -1: none; 0: four first-base descriptor helper words */
    int32_t r151_bank; /* -1: none; 0: four first-base descriptor helper words */
    int32_t r152_bank; /* -1: none; 0: four first-base descriptor helper words */
    int32_t r154_bank; /* -1: none; 0: four first-base descriptor helper words */
    int32_t r156_bank; /* -1: none; 0: four first-base descriptor helper words */
    int32_t r160_bank; /* -1: none; 0: four first-base descriptor helper words */
    int32_t r158_bank; /* -1: none; 0: four first-base descriptor helper words */
    int32_t r157_bank; /* -1: none; 0: three packed-LSB words */
    int32_t r161_bank; /* -1: none; 0: two Thumb RMW words */
    int32_t r163_bank; /* -1: none; 0: two Thumb configuration words */
    int32_t r164_bank; /* -1: none; 0: two Thumb configuration words */
    int32_t r165_bank; /* -1: none; 0: two Thumb RMW/read words */
    int32_t r168_bank; /* -1: none; 0: two Thumb store words */
    int32_t r166_bank; /* -1: none; 0: single Thumb BFI RMW word */
    int32_t r169_bank; /* -1: none; 0: single Thumb BIC RMW word */
    int32_t r170_bank; /* -1: none; 0: single Thumb BIC RMW word */
    int32_t r171_bank; /* -1: none; 0: single Thumb ORR RMW word */
};
struct CpHtpExtWindow {
    hwaddr dispatch;
    hwaddr size;
};
static const struct CpHtpExtWindow htp_ext_windows[] = {
    { CP_HTP_VFC_CONTROL_OFFSET, CP_HTP_VFC_WINDOW_SIZE },
    /* r79: opaque selector-102 words (#662/#663), one 4-byte window each; the main device keeps its 32 regions. */
    { CP_HTP_WORD_0610_OFFSET, CP_HTP_WORD_0610_WINDOW_SIZE },
    { CP_HTP_WORD_0E10_OFFSET, CP_HTP_WORD_0E10_WINDOW_SIZE },
    /* r80: selector-103/104 words; each is a separate 4-byte window, never a range extension. */
    { CP_HTP_WORD_0620_OFFSET, CP_HTP_WORD_0620_WINDOW_SIZE },
    { CP_HTP_WORD_0630_OFFSET, CP_HTP_WORD_0630_WINDOW_SIZE },
    { CP_HTP_WORD_0E20_OFFSET, CP_HTP_WORD_0E20_WINDOW_SIZE },
    { CP_HTP_WORD_0E30_OFFSET, CP_HTP_WORD_0E30_WINDOW_SIZE },
    /* r104: selector-118 opaque words. 0xf54004f4 is 0xcc below CP_HTP_WINDOW_BASE, so its slot dispatches the
     * absolute address itself: no unsigned core offset is computed and no window is extended. */
    { CP_HTP_WORD_04F4_ADDRESS, CP_HTP_WORD_04F4_WINDOW_SIZE },
    { CP_HTP_WORD_0CF4_OFFSET, CP_HTP_WORD_0CF4_WINDOW_SIZE },
    /* r107: selector-1 opaque words at 0xf5400e00 and 0xf5400600; positive core offsets, no absolute-address special case. */
    { CP_HTP_WORD_0E00_OFFSET, CP_HTP_WORD_0E00_WINDOW_SIZE },
    { CP_HTP_WORD_0600_OFFSET, CP_HTP_WORD_0600_WINDOW_SIZE },
    { CP_HTP_WORD_04F8_ADDRESS, CP_HTP_WORD_04F8_WINDOW_SIZE },
    { CP_HTP_WORD_0CF0_OFFSET, CP_HTP_WORD_0CF0_WINDOW_SIZE },
    { CP_HTP_WORD_04F0_ADDRESS, CP_HTP_WORD_04F0_WINDOW_SIZE },
    /* Zero dispatch denotes a reject-only prefix, never a backing word. */
#define SELECTOR(i) { CP_HTP_SELECTOR_LOW(i), 12 }, { CP_HTP_SELECTOR_HIGH(i), 8 }, \
                    { 0, 4 }, { 0, 7 }
    SELECTOR(1), SELECTOR(2), SELECTOR(3), SELECTOR(4),
#undef SELECTOR
    /* r128: five contiguous JPEG_IEC_MTG syncsel words at 0xf5410bc0..0xf5410bd0. */
    { CP_HTP_MTG_JPEG_IEC_SYNCSEL_OFFSET, CP_HTP_MTG_JPEG_IEC_SYNCSEL_WINDOW_SIZE },
};
_Static_assert(ARRAY_SIZE(htp_ext_windows) == CP_HTP_EXT_LEGACY + 4u * 4u + 1u,
               "unexpected HTP companion table layout");
/* r130: selector-19 opaque words on a second a7c2-cp-htp-ext instance; the first
 * companion instance already uses 31 of QDEV_MAX_MMIO=32 slots. */
static const struct CpHtpExtWindow htp_ext_r130_windows[] = {
    { CP_HTP_WORD_08D0_OFFSET, CP_HTP_WORD_08D0_WINDOW_SIZE },
    { CP_HTP_WORD_00D0_ADDRESS, CP_HTP_WORD_00D0_WINDOW_SIZE },
};
_Static_assert(ARRAY_SIZE(htp_ext_r130_windows) <= CP_HTP_EXT_SLOTS,
               "HTP r130 companion window count exceeds the region array");
/* r131: selector-93 opaque words on a third a7c2-cp-htp-ext instance; the r130
 * companion keeps its two validated words unchanged. */
static const struct CpHtpExtWindow htp_ext_r131_windows[] = {
    { CP_HTP_WORD_0810_OFFSET, CP_HTP_WORD_0810_WINDOW_SIZE },
    { CP_HTP_WORD_0010_ADDRESS, CP_HTP_WORD_0010_WINDOW_SIZE },
};
_Static_assert(ARRAY_SIZE(htp_ext_r131_windows) <= CP_HTP_EXT_SLOTS,
               "HTP r131 companion window count exceeds the region array");
/* r132: selector-21 opaque words on a fourth a7c2-cp-htp-ext instance; the
 * earlier companions keep their validated two words unchanged. */
static const struct CpHtpExtWindow htp_ext_r132_windows[] = {
    { CP_HTP_WORD_0840_OFFSET, CP_HTP_WORD_0840_WINDOW_SIZE },
    { CP_HTP_WORD_0040_ADDRESS, CP_HTP_WORD_0040_WINDOW_SIZE },
};
_Static_assert(ARRAY_SIZE(htp_ext_r132_windows) <= CP_HTP_EXT_SLOTS,
               "HTP r132 companion window count exceeds the region array");
/* r133: selector-22 opaque words on a fifth a7c2-cp-htp-ext instance; the
 * earlier companions keep their validated two words unchanged. */
static const struct CpHtpExtWindow htp_ext_r133_windows[] = {
    { CP_HTP_WORD_0850_OFFSET, CP_HTP_WORD_0850_WINDOW_SIZE },
    { CP_HTP_WORD_0050_ADDRESS, CP_HTP_WORD_0050_WINDOW_SIZE },
};
_Static_assert(ARRAY_SIZE(htp_ext_r133_windows) <= CP_HTP_EXT_SLOTS,
               "HTP r133 companion window count exceeds the region array");
static MemTxResult htp_ext_mmio_read(void *opaque, hwaddr offset, uint64_t *value,
                                     unsigned size, MemTxAttrs attrs)
{
    struct CpHtpExtSlot *slot = opaque;
    return htp_mmio_read(slot->ext->htp, offset + slot->dispatch, value, size, attrs);
}
static MemTxResult htp_ext_mmio_write(void *opaque, hwaddr offset, uint64_t value,
                                      unsigned size, MemTxAttrs attrs)
{
    struct CpHtpExtSlot *slot = opaque;
    return htp_mmio_write(slot->ext->htp, offset + slot->dispatch, value, size, attrs);
}
static const MemoryRegionOps htp_ext_ops = {
    .read_with_attrs = htp_ext_mmio_read,
    .write_with_attrs = htp_ext_mmio_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = { .min_access_size = 4, .max_access_size = 4, .unaligned = false, .accepts = htp_accepts },
    .impl = { .min_access_size = 4, .max_access_size = 4, .unaligned = false },
};
/* Keep intact requests up to 8 bytes unsplit until htp_accepts checks aligned W32/R32. */
static const MemoryRegionOps htp_selector_ops = {
    .read_with_attrs = htp_ext_mmio_read,
    .write_with_attrs = htp_ext_mmio_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = { .min_access_size = 4, .max_access_size = 8, .unaligned = true, .accepts = htp_accepts },
    .impl = { .min_access_size = 4, .max_access_size = 4, .unaligned = true },
};

static bool htp_prefix_reject(void *opaque, hwaddr off, unsigned size,
                              bool write, MemTxAttrs attrs)
{
    return false;
}

static const MemoryRegionOps htp_prefix_ops = {
    .endianness = DEVICE_NATIVE_ENDIAN,
    .valid = { .max_access_size = 8, .unaligned = true, .accepts = htp_prefix_reject },
    .impl = { .max_access_size = 8, .unaligned = true },
};

static void htp_ext_instance_init(Object *obj)
{
    CpHtpExtState *s = CP_HTP_EXT(obj);
    /* explicit link to the main device: shared state is referenced, never copied */
    object_property_add_link(obj, "htp", TYPE_CP_HTP, (Object **)&s->htp,
                           object_property_allow_set_link, 0);
}
static void htp_ext_realize(DeviceState *dev, Error **errp)
{
    CpHtpExtState *s = CP_HTP_EXT(dev);
    const struct CpHtpExtWindow *table;
    unsigned count;
    unsigned i;
    if (s->htp == NULL) {
        error_setg(errp, "%s requires the htp link", TYPE_CP_HTP_EXT);
        return;
    }
    {
        unsigned modes = (s->r130_words ? 1u : 0u) + (s->r131_words ? 1u : 0u) +
                         (s->r132_words ? 1u : 0u) + (s->r133_words ? 1u : 0u) +
                         (s->r134_bank >= 0 ? 1u : 0u) + (s->r136_bank >= 0 ? 1u : 0u) +
                         (s->r138_bank >= 0 ? 1u : 0u) + (s->r142_bank >= 0 ? 1u : 0u) + (s->r144_bank >= 0 ? 1u : 0u) + (s->r145_bank >= 0 ? 1u : 0u) + (s->r149_bank >= 0 ? 1u : 0u) + (s->r151_bank >= 0 ? 1u : 0u) + (s->r152_bank >= 0 ? 1u : 0u) + (s->r154_bank >= 0 ? 1u : 0u) + (s->r156_bank >= 0 ? 1u : 0u) + (s->r157_bank >= 0 ? 1u : 0u) + (s->r158_bank >= 0 ? 1u : 0u) + (s->r160_bank >= 0 ? 1u : 0u) + (s->r161_bank >= 0 ? 1u : 0u) + (s->r163_bank >= 0 ? 1u : 0u) + (s->r164_bank >= 0 ? 1u : 0u) + (s->r165_bank >= 0 ? 1u : 0u) + (s->r166_bank >= 0 ? 1u : 0u) + (s->r168_bank >= 0 ? 1u : 0u) + (s->r169_bank >= 0 ? 1u : 0u) + (s->r170_bank >= 0 ? 1u : 0u) + (s->r171_bank >= 0 ? 1u : 0u);
        if (modes > 1u) {
            error_setg(errp, "%s: r130-words, r131-words, r132-words, r133-words, r134-bank, r136-bank, r138-bank, r142-bank, r144-bank, r145-bank, r149-bank, r151-bank, r152-bank, r154-bank, r156-bank, r157-bank, r158-bank, r160-bank, r161-bank, r163-bank, r164-bank, r165-bank, r166-bank, r168-bank, r169-bank, r170-bank and r171-bank are mutually exclusive",
                       TYPE_CP_HTP_EXT);
            return;
        }
    }
    if (s->r138_bank >= 0) {
        if (s->r138_bank != 0) {
            error_setg(errp, "%s: r138-bank %d out of range", TYPE_CP_HTP_EXT, s->r138_bank);
            return;
        }
        for (i = 0; i < CP_HTP_R138_WORD_COUNT; i++) {
            s->slot[i].ext = s;
            s->slot[i].dispatch = cp_htp_r138_words[i].key;
            memory_region_init_io(&s->regs[i], OBJECT(s), &htp_ext_ops, &s->slot[i],
                                  TYPE_CP_HTP_EXT, 4);
            sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs[i]);
        }
        return;
    }
    if (s->r142_bank >= 0) {
        if (s->r142_bank != 0) {
            error_setg(errp, "%s: r142-bank %d out of range", TYPE_CP_HTP_EXT, s->r142_bank);
            return;
        }
        for (i = 0; i < CP_HTP_R142_WORD_COUNT; i++) {
            s->slot[i].ext = s;
            s->slot[i].dispatch = cp_htp_r142_words[i].key;
            memory_region_init_io(&s->regs[i], OBJECT(s), &htp_ext_ops, &s->slot[i],
                                  TYPE_CP_HTP_EXT, 4);
            sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs[i]);
        }
        return;
    }
    if (s->r144_bank >= 0) {
        if (s->r144_bank != 0) {
            error_setg(errp, "%s: r144-bank %d out of range", TYPE_CP_HTP_EXT, s->r144_bank);
            return;
        }
        for (i = 0; i < CP_HTP_R144_WORD_COUNT; i++) {
            s->slot[i].ext = s;
            s->slot[i].dispatch = cp_htp_r144_words[i].key;
            memory_region_init_io(&s->regs[i], OBJECT(s), &htp_ext_ops, &s->slot[i],
                                  TYPE_CP_HTP_EXT, 4);
            sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs[i]);
        }
        return;
    }
    if (s->r145_bank >= 0) {
        if (s->r145_bank != 0) {
            error_setg(errp, "%s: r145-bank %d out of range", TYPE_CP_HTP_EXT, s->r145_bank);
            return;
        }
        for (i = 0; i < CP_HTP_R145_WORD_COUNT; i++) {
            s->slot[i].ext = s;
            s->slot[i].dispatch = cp_htp_r145_words[i].key;
            memory_region_init_io(&s->regs[i], OBJECT(s), &htp_ext_ops, &s->slot[i],
                                  TYPE_CP_HTP_EXT, 4);
            sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs[i]);
        }
        return;
    }
    if (s->r149_bank >= 0) {
        if (s->r149_bank != 0) {
            error_setg(errp, "%s: r149-bank %d out of range", TYPE_CP_HTP_EXT, s->r149_bank);
            return;
        }
        for (i = 0; i < CP_HTP_R149_WORD_COUNT; i++) {
            s->slot[i].ext = s;
            s->slot[i].dispatch = cp_htp_r149_words[i].key;
            memory_region_init_io(&s->regs[i], OBJECT(s), &htp_ext_ops, &s->slot[i],
                                  TYPE_CP_HTP_EXT, 4);
            sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs[i]);
        }
        return;
    }
    if (s->r151_bank >= 0) {
        if (s->r151_bank != 0) {
            error_setg(errp, "%s: r151-bank %d out of range", TYPE_CP_HTP_EXT, s->r151_bank);
            return;
        }
        for (i = 0; i < CP_HTP_R151_WORD_COUNT; i++) {
            s->slot[i].ext = s;
            s->slot[i].dispatch = cp_htp_r151_words[i].key;
            memory_region_init_io(&s->regs[i], OBJECT(s), &htp_ext_ops, &s->slot[i],
                                  TYPE_CP_HTP_EXT, 4);
            sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs[i]);
        }
        return;
    }
    if (s->r152_bank >= 0) {
        if (s->r152_bank != 0) {
            error_setg(errp, "%s: r152-bank %d out of range", TYPE_CP_HTP_EXT, s->r152_bank);
            return;
        }
        for (i = 0; i < CP_HTP_R152_WORD_COUNT; i++) {
            s->slot[i].ext = s;
            s->slot[i].dispatch = cp_htp_r152_words[i].key;
            memory_region_init_io(&s->regs[i], OBJECT(s), &htp_ext_ops, &s->slot[i],
                                  TYPE_CP_HTP_EXT, 4);
            sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs[i]);
        }
        return;
    }
    if (s->r154_bank >= 0) {
        if (s->r154_bank != 0) {
            error_setg(errp, "%s: r154-bank %d out of range", TYPE_CP_HTP_EXT, s->r154_bank);
            return;
        }
        for (i = 0; i < CP_HTP_R154_WORD_COUNT; i++) {
            s->slot[i].ext = s;
            s->slot[i].dispatch = cp_htp_r154_words[i].key;
            memory_region_init_io(&s->regs[i], OBJECT(s), &htp_ext_ops, &s->slot[i],
                                  TYPE_CP_HTP_EXT, 4);
            sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs[i]);
        }
        return;
    }
    if (s->r156_bank >= 0) {
        if (s->r156_bank != 0) {
            error_setg(errp, "%s: r156-bank %d out of range", TYPE_CP_HTP_EXT, s->r156_bank);
            return;
        }
        for (i = 0; i < CP_HTP_R156_WORD_COUNT; i++) {
            s->slot[i].ext = s;
            s->slot[i].dispatch = cp_htp_r156_words[i].key;
            memory_region_init_io(&s->regs[i], OBJECT(s), &htp_ext_ops, &s->slot[i],
                                  TYPE_CP_HTP_EXT, 4);
            sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs[i]);
        }
        return;
    }
    if (s->r160_bank >= 0) {
        if (s->r160_bank != 0) {
            error_setg(errp, "%s: r160-bank %d out of range", TYPE_CP_HTP_EXT, s->r160_bank);
            return;
        }
        for (i = 0; i < CP_HTP_R160_WORD_COUNT; i++) {
            s->slot[i].ext = s;
            s->slot[i].dispatch = cp_htp_r160_words[i].key;
            memory_region_init_io(&s->regs[i], OBJECT(s), &htp_ext_ops, &s->slot[i],
                                  TYPE_CP_HTP_EXT, 4);
            sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs[i]);
        }
        return;
    }
    if (s->r158_bank >= 0) {
        if (s->r158_bank != 0) {
            error_setg(errp, "%s: r158-bank %d out of range", TYPE_CP_HTP_EXT, s->r158_bank);
            return;
        }
        for (i = 0; i < CP_HTP_R158_WORD_COUNT; i++) {
            s->slot[i].ext = s;
            s->slot[i].dispatch = cp_htp_r158_words[i].key;
            memory_region_init_io(&s->regs[i], OBJECT(s), &htp_ext_ops, &s->slot[i],
                                  TYPE_CP_HTP_EXT, 4);
            sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs[i]);
        }
        return;
    }
    if (s->r157_bank >= 0) {
        if (s->r157_bank != 0) {
            error_setg(errp, "%s: r157-bank %d out of range", TYPE_CP_HTP_EXT, s->r157_bank);
            return;
        }
        for (i = 0; i < CP_HTP_R157_WORD_COUNT; i++) {
            s->slot[i].ext = s;
            s->slot[i].dispatch = cp_htp_r157_words[i].key;
            memory_region_init_io(&s->regs[i], OBJECT(s), &htp_ext_ops, &s->slot[i],
                                  TYPE_CP_HTP_EXT, 4);
            sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs[i]);
        }
        return;
    }
    if (s->r161_bank >= 0) {
        if (s->r161_bank != 0) {
            error_setg(errp, "%s: r161-bank %d out of range", TYPE_CP_HTP_EXT, s->r161_bank);
            return;
        }
        for (i = 0; i < CP_HTP_R161_WORD_COUNT; i++) {
            s->slot[i].ext = s;
            s->slot[i].dispatch = cp_htp_r161_words[i].key;
            memory_region_init_io(&s->regs[i], OBJECT(s), &htp_ext_ops, &s->slot[i],
                                  TYPE_CP_HTP_EXT, 4);
            sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs[i]);
        }
        return;
    }
    if (s->r163_bank >= 0) {
        if (s->r163_bank != 0) {
            error_setg(errp, "%s: r163-bank %d out of range", TYPE_CP_HTP_EXT, s->r163_bank);
            return;
        }
        for (i = 0; i < CP_HTP_R163_WORD_COUNT; i++) {
            s->slot[i].ext = s;
            s->slot[i].dispatch = cp_htp_r163_words[i].key;
            memory_region_init_io(&s->regs[i], OBJECT(s), &htp_ext_ops, &s->slot[i],
                                  TYPE_CP_HTP_EXT, 4);
            sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs[i]);
        }
        return;
    }
    if (s->r164_bank >= 0) {
        if (s->r164_bank != 0) {
            error_setg(errp, "%s: r164-bank %d out of range", TYPE_CP_HTP_EXT, s->r164_bank);
            return;
        }
        for (i = 0; i < CP_HTP_R164_WORD_COUNT; i++) {
            s->slot[i].ext = s;
            s->slot[i].dispatch = cp_htp_r164_words[i].key;
            memory_region_init_io(&s->regs[i], OBJECT(s), &htp_ext_ops, &s->slot[i],
                                  TYPE_CP_HTP_EXT, 4);
            sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs[i]);
        }
        return;
    }
    if (s->r165_bank >= 0) {
        if (s->r165_bank != 0) {
            error_setg(errp, "%s: r165-bank %d out of range", TYPE_CP_HTP_EXT, s->r165_bank);
            return;
        }
        for (i = 0; i < CP_HTP_R165_WORD_COUNT; i++) {
            s->slot[i].ext = s;
            s->slot[i].dispatch = cp_htp_r165_words[i].key;
            memory_region_init_io(&s->regs[i], OBJECT(s), &htp_ext_ops, &s->slot[i],
                                  TYPE_CP_HTP_EXT, 4);
            sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs[i]);
        }
        return;
    }
    if (s->r168_bank >= 0) {
        if (s->r168_bank != 0) {
            error_setg(errp, "%s: r168-bank %d out of range", TYPE_CP_HTP_EXT, s->r168_bank);
            return;
        }
        for (i = 0; i < CP_HTP_R168_WORD_COUNT; i++) {
            s->slot[i].ext = s;
            s->slot[i].dispatch = cp_htp_r168_words[i].key;
            memory_region_init_io(&s->regs[i], OBJECT(s), &htp_ext_ops, &s->slot[i],
                                  TYPE_CP_HTP_EXT, 4);
            sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs[i]);
        }
        return;
    }
    if (s->r166_bank >= 0) {
        if (s->r166_bank != 0) {
            error_setg(errp, "%s: r166-bank %d out of range", TYPE_CP_HTP_EXT, s->r166_bank);
            return;
        }
        for (i = 0; i < CP_HTP_R166_WORD_COUNT; i++) {
            s->slot[i].ext = s;
            s->slot[i].dispatch = cp_htp_r166_words[i].key;
            memory_region_init_io(&s->regs[i], OBJECT(s), &htp_ext_ops, &s->slot[i],
                                  TYPE_CP_HTP_EXT, 4);
            sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs[i]);
        }
        return;
    }
    if (s->r169_bank >= 0) {
        if (s->r169_bank != 0) {
            error_setg(errp, "%s: r169-bank %d out of range", TYPE_CP_HTP_EXT, s->r169_bank);
            return;
        }
        for (i = 0; i < CP_HTP_R169_WORD_COUNT; i++) {
            s->slot[i].ext = s;
            s->slot[i].dispatch = cp_htp_r169_words[i].key;
            memory_region_init_io(&s->regs[i], OBJECT(s), &htp_ext_ops, &s->slot[i],
                                  TYPE_CP_HTP_EXT, 4);
            sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs[i]);
        }
        return;
    }
    if (s->r170_bank >= 0) {
        if (s->r170_bank != 0) {
            error_setg(errp, "%s: r170-bank %d out of range", TYPE_CP_HTP_EXT, s->r170_bank);
            return;
        }
        for (i = 0; i < CP_HTP_R170_WORD_COUNT; i++) {
            s->slot[i].ext = s;
            s->slot[i].dispatch = cp_htp_r170_words[i].key;
            memory_region_init_io(&s->regs[i], OBJECT(s), &htp_ext_ops, &s->slot[i],
                                  TYPE_CP_HTP_EXT, 4);
            sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs[i]);
        }
        return;
    }
    if (s->r171_bank >= 0) {
        if (s->r171_bank != 0) {
            error_setg(errp, "%s: r171-bank %d out of range", TYPE_CP_HTP_EXT, s->r171_bank);
            return;
        }
        for (i = 0; i < CP_HTP_R171_WORD_COUNT; i++) {
            s->slot[i].ext = s;
            s->slot[i].dispatch = cp_htp_r171_words[i].key;
            memory_region_init_io(&s->regs[i], OBJECT(s), &htp_ext_ops, &s->slot[i],
                                  TYPE_CP_HTP_EXT, 4);
            sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs[i]);
        }
        return;
    }
    if (s->r136_bank >= 0) {
        unsigned base;
        if ((unsigned)s->r136_bank >= CP_HTP_R136_BANK_COUNT) {
            error_setg(errp, "%s: r136-bank %d out of range", TYPE_CP_HTP_EXT, s->r136_bank);
            return;
        }
        base = CP_HTP_R136_BANK_SLOTS * (unsigned)s->r136_bank;
        count = CP_HTP_R136_BANK_SLOTS;
        if (base + count > CP_HTP_R136_WORD_COUNT) {
            count = CP_HTP_R136_WORD_COUNT - base;
        }
        for (i = 0; i < count; i++) {
            s->slot[i].ext = s;
            s->slot[i].dispatch = cp_htp_r136_words[base + i].key;
            memory_region_init_io(&s->regs[i], OBJECT(s), &htp_ext_ops, &s->slot[i],
                                  TYPE_CP_HTP_EXT, 4);
            sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs[i]);
        }
        return;
    }
    if (s->r134_bank >= 0) {
        unsigned base;
        if ((unsigned)s->r134_bank >= CP_HTP_R134_BANK_COUNT) {
            error_setg(errp, "%s: r134-bank %d out of range", TYPE_CP_HTP_EXT, s->r134_bank);
            return;
        }
        base = CP_HTP_R134_BANK_SLOTS * (unsigned)s->r134_bank;
        count = CP_HTP_R134_BANK_SLOTS;
        if (base + count > CP_HTP_R134_WINDOW_COUNT) {
            count = CP_HTP_R134_WINDOW_COUNT - base;
        }
        for (i = 0; i < count; i++) {
            s->slot[i].ext = s;
            s->slot[i].dispatch = cp_htp_r134_words[cp_htp_r134_windowed[base + i]].key;
            memory_region_init_io(&s->regs[i], OBJECT(s), &htp_ext_ops, &s->slot[i],
                                  TYPE_CP_HTP_EXT, 4);
            sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs[i]);
        }
        return;
    }
    if (s->r133_words) {
        table = htp_ext_r133_windows;
        count = ARRAY_SIZE(htp_ext_r133_windows);
    } else if (s->r132_words) {
        table = htp_ext_r132_windows;
        count = ARRAY_SIZE(htp_ext_r132_windows);
    } else if (s->r131_words) {
        table = htp_ext_r131_windows;
        count = ARRAY_SIZE(htp_ext_r131_windows);
    } else if (s->r130_words) {
        table = htp_ext_r130_windows;
        count = ARRAY_SIZE(htp_ext_r130_windows);
    } else {
        table = htp_ext_windows;
        count = CP_HTP_EXT_SLOTS;
    }
    for (i = 0; i < count; i++) {
        const MemoryRegionOps *ops = &htp_ext_ops;

        if (!s->r130_words && !s->r131_words && !s->r132_words && !s->r133_words && i >= CP_HTP_EXT_LEGACY) {
            ops = table[i].dispatch ? &htp_selector_ops : &htp_prefix_ops;
        }
        s->slot[i].ext = s;
        s->slot[i].dispatch = table[i].dispatch;
        memory_region_init_io(&s->regs[i], OBJECT(s), ops, &s->slot[i],
                              TYPE_CP_HTP_EXT, table[i].size);
        sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs[i]);
    }
}
static const Property htp_ext_properties[] = {
    DEFINE_PROP_BOOL("r130-words", CpHtpExtState, r130_words, false),
    DEFINE_PROP_BOOL("r131-words", CpHtpExtState, r131_words, false),
    DEFINE_PROP_BOOL("r132-words", CpHtpExtState, r132_words, false),
    DEFINE_PROP_BOOL("r133-words", CpHtpExtState, r133_words, false),
    DEFINE_PROP_INT32("r134-bank", CpHtpExtState, r134_bank, -1),
    DEFINE_PROP_INT32("r136-bank", CpHtpExtState, r136_bank, -1),
    DEFINE_PROP_INT32("r138-bank", CpHtpExtState, r138_bank, -1),
    DEFINE_PROP_INT32("r142-bank", CpHtpExtState, r142_bank, -1),
    DEFINE_PROP_INT32("r144-bank", CpHtpExtState, r144_bank, -1),
    DEFINE_PROP_INT32("r145-bank", CpHtpExtState, r145_bank, -1),
    DEFINE_PROP_INT32("r149-bank", CpHtpExtState, r149_bank, -1),
    DEFINE_PROP_INT32("r151-bank", CpHtpExtState, r151_bank, -1),
    DEFINE_PROP_INT32("r152-bank", CpHtpExtState, r152_bank, -1),
    DEFINE_PROP_INT32("r154-bank", CpHtpExtState, r154_bank, -1),
    DEFINE_PROP_INT32("r156-bank", CpHtpExtState, r156_bank, -1),
    DEFINE_PROP_INT32("r160-bank", CpHtpExtState, r160_bank, -1),
    DEFINE_PROP_INT32("r158-bank", CpHtpExtState, r158_bank, -1),
    DEFINE_PROP_INT32("r157-bank", CpHtpExtState, r157_bank, -1),
    DEFINE_PROP_INT32("r161-bank", CpHtpExtState, r161_bank, -1),
    DEFINE_PROP_INT32("r163-bank", CpHtpExtState, r163_bank, -1),
    DEFINE_PROP_INT32("r164-bank", CpHtpExtState, r164_bank, -1),
    DEFINE_PROP_INT32("r165-bank", CpHtpExtState, r165_bank, -1),
    DEFINE_PROP_INT32("r168-bank", CpHtpExtState, r168_bank, -1),
    DEFINE_PROP_INT32("r166-bank", CpHtpExtState, r166_bank, -1),
    DEFINE_PROP_INT32("r169-bank", CpHtpExtState, r169_bank, -1),
    DEFINE_PROP_INT32("r170-bank", CpHtpExtState, r170_bank, -1),
    DEFINE_PROP_INT32("r171-bank", CpHtpExtState, r171_bank, -1),
};
static void htp_ext_class_init(ObjectClass *klass, const void *data)
{
    DeviceClass *dc = DEVICE_CLASS(klass);
    dc->realize = htp_ext_realize;
    device_class_set_props(dc, htp_ext_properties);
    dc->desc = "Companion windows for non-adjacent CP HTP words (state lives in a7c2-cp-htp)";
}
static const TypeInfo htp_ext_type = {
    .name = TYPE_CP_HTP_EXT,
    .parent = TYPE_SYS_BUS_DEVICE,
    .instance_size = sizeof(CpHtpExtState),
    .instance_init = htp_ext_instance_init,
    .class_init = htp_ext_class_init,
};

static const VMStateDescription htp_vmstate = {
    .name = TYPE_CP_HTP,
    .unmigratable = true,
};

static void htp_class_init(ObjectClass *klass, const void *data)
{
    DeviceClass *dc = DEVICE_CLASS(klass);

    (void)data;
    dc->realize = htp_realize;
    dc->vmsd = &htp_vmstate;
    device_class_set_legacy_reset(dc, htp_device_reset);
    dc->desc = "Observed CP HTP words and bounded configuration registers";
}

/* shortcut: migration is undefined; implement it before restoring RAM snapshots. */
static const TypeInfo htp_type = {
    .name = TYPE_CP_HTP,
    .parent = TYPE_SYS_BUS_DEVICE,
    .instance_size = sizeof(CpHtpState),
    .class_init = htp_class_init,
};

static void htp_register_types(void)
{
    type_register_static(&htp_type);
    type_register_static(&htp_ext_type);
}
type_init(htp_register_types)
