/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Minimal observed HTP write/read service; all other hardware is unknown. */
#include "htp.h"

#include <stddef.h>
#include <string.h>

int cp_htp_init(struct cp_htp *s)
{
    if (s == NULL) {
        return CP_HTP_ERR_ACCESS;
    }
    memset(s, 0, sizeof(*s));
    return CP_HTP_OK;
}

/* Map an offset onto one word (0 SEL, 1 OFST, 2 PERIOD, 3 WINDOW, 4 HSMODE, 5 HSPERIOD)
 * of MTG group *group, or return false outside the two group windows. g9 OFST
 * (0xf5410164) is delivered through the DMYVBB0 SEL window but is the last SEL-pair word. */
static bool cp_htp_mtg_group_lookup(uint32_t offset, unsigned *group, unsigned *word)
{
    uint32_t sel = offset - (CP_HTP_MTG_GROUP_SEL_WINDOW_BASE - CP_HTP_WINDOW_BASE);
    uint32_t period = offset - (CP_HTP_MTG_GROUP_PERIOD_WINDOW_BASE - CP_HTP_WINDOW_BASE);

    if (sel < 8u * CP_HTP_MTG_GROUPS && (sel & 3u) == 0u) {
        *group = sel / 8u;
        *word = (sel & 4u) ? 1u : 0u;
        return true;
    }
    if (period < 16u * CP_HTP_MTG_GROUPS && (period & 3u) == 0u) {
        *group = period / 16u;
        *word = 2u + (period % 16u) / 4u;
        return true;
    }
    return false;
}

static uint32_t cp_htp_mtg_group_mask(unsigned group, unsigned word)
{
    static const uint32_t wide[6] = {0x0003000fu, 0x8fffffffu, 0x8fffffffu,
                                     0x0fffffffu, 0x003f003fu, 0x0fffffffu};
    static const uint32_t narrow[6] = {0x0003000fu, 0x83ffffffu, 0x83ffffffu,
                                       0x03ffffffu, 0x003f003fu, 0x03ffffffu};

    return group < 2u ? wide[word] : narrow[word];
}

static bool cp_htp_bit_table_lookup(uint32_t offset, unsigned *index, uint32_t *mask)
{
    static const uint32_t offsets[4] = {
        CP_HTP_BIT_TABLE_828_OFFSET, CP_HTP_BIT_TABLE_82C_OFFSET,
        CP_HTP_BIT_TABLE_830_OFFSET, CP_HTP_BIT_TABLE_834_OFFSET,
    };
    static const uint32_t masks[4] = {
        CP_HTP_BIT_TABLE_828_MASK, CP_HTP_BIT_TABLE_82C_MASK,
        CP_HTP_BIT_TABLE_830_MASK, CP_HTP_BIT_TABLE_834_MASK,
    };

    for (unsigned i = 0; i < 4u; i++) {
        if (offset == offsets[i]) {
            *index = i;
            *mask = masks[i];
            return true;
        }
    }
    return false;
}

static bool cp_htp_vfc_lookup(uint32_t offset, unsigned *index, uint32_t *mask)
{
    switch (offset) {
    case CP_HTP_VFC_CONTROL_OFFSET: *index = 0u; *mask = CP_HTP_VFC_CONTROL_MASK; return true;
    case CP_HTP_VFC_EN_OFFSET: *index = 1u; *mask = CP_HTP_VFC_EN_MASK; return true;
    case CP_HTP_VFC_RESET_OFFSET: *index = 2u; *mask = CP_HTP_VFC_RESET_MASK; return true;
    default: return false;
    }
}

static bool cp_htp_r67_lookup(uint32_t offset, unsigned *index, uint32_t *mask)
{
    static const uint32_t masks[26] = {
        CP_HTP_VPH_PNL_SEL_MASK, CP_HTP_VPH_PNL_OFST_MASK,
        CP_HTP_VPH_PNL_PERIOD_MASK, CP_HTP_VPH_PNL_WINDOW_MASK,
        CP_HTP_DMYVBB1_SEL_MASK, CP_HTP_DMYVBB1_OFST_MASK,
        CP_HTP_DMYVBB1_PERIOD_MASK, CP_HTP_DMYVBB1_WINDOW_MASK,
        CP_HTP_DMYVBB1_HSMODE_MASK, CP_HTP_DMYVBB1_HSPERIOD_MASK,
        CP_HTP_FCS_SEL_MASK, CP_HTP_FCS_OFST_MASK,
        CP_HTP_FCS_PERIOD_MASK, CP_HTP_FCS_WINDOW_MASK,
        CP_HTP_FCS_5000_MASK, CP_HTP_REG818_MASK,
        CP_HTP_VPH_LINE_SEL_MASK, CP_HTP_VPH_LINE_OFST_MASK,
        CP_HTP_VPH_LINE_PERIOD_MASK, CP_HTP_VPH_LINE_WINDOW_MASK,
        CP_HTP_DMYVBB2_SEL_MASK, CP_HTP_DMYVBB2_OFST_MASK,
        CP_HTP_DMYVBB2_PERIOD_MASK, CP_HTP_DMYVBB2_WINDOW_MASK,
        CP_HTP_DMYVBB2_HSMODE_MASK, CP_HTP_DMYVBB2_HSPERIOD_MASK,
    };
    unsigned i;

    switch (offset) {
    case CP_HTP_VPH_PNL_SEL_OFFSET: i = 0u; break;
    case CP_HTP_VPH_PNL_OFST_OFFSET: i = 1u; break;
    case CP_HTP_VPH_PNL_PERIOD_OFFSET: i = 2u; break;
    case CP_HTP_VPH_PNL_WINDOW_OFFSET: i = 3u; break;
    case CP_HTP_DMYVBB1_SEL_OFFSET: i = 4u; break;
    case CP_HTP_DMYVBB1_OFST_OFFSET: i = 5u; break;
    case CP_HTP_DMYVBB1_PERIOD_OFFSET: i = 6u; break;
    case CP_HTP_DMYVBB1_WINDOW_OFFSET: i = 7u; break;
    case CP_HTP_DMYVBB1_HSMODE_OFFSET: i = 8u; break;
    case CP_HTP_DMYVBB1_HSPERIOD_OFFSET: i = 9u; break;
    case CP_HTP_FCS_SEL_OFFSET: i = 10u; break;
    case CP_HTP_FCS_OFST_OFFSET: i = 11u; break;
    case CP_HTP_FCS_PERIOD_OFFSET: i = 12u; break;
    case CP_HTP_FCS_WINDOW_OFFSET: i = 13u; break;
    case CP_HTP_FCS_5000_OFFSET: i = 14u; break;
    case CP_HTP_REG818_OFFSET: i = 15u; break;
    case CP_HTP_VPH_LINE_SEL_OFFSET: i = 16u; break;
    case CP_HTP_VPH_LINE_OFST_OFFSET: i = 17u; break;
    case CP_HTP_VPH_LINE_PERIOD_OFFSET: i = 18u; break;
    case CP_HTP_VPH_LINE_WINDOW_OFFSET: i = 19u; break;
    case CP_HTP_DMYVBB2_SEL_OFFSET: i = 20u; break;
    case CP_HTP_DMYVBB2_OFST_OFFSET: i = 21u; break;
    case CP_HTP_DMYVBB2_PERIOD_OFFSET: i = 22u; break;
    case CP_HTP_DMYVBB2_WINDOW_OFFSET: i = 23u; break;
    case CP_HTP_DMYVBB2_HSMODE_OFFSET: i = 24u; break;
    case CP_HTP_DMYVBB2_HSPERIOD_OFFSET: i = 25u; break;
    default: return false;
    }
    *index = i;
    *mask = masks[i];
    return true;
}

/* MTG_LNZCV and ZPD do not share the regular groups' address stride. */
static bool cp_htp_mtg_special_lookup(uint32_t offset, unsigned *group, unsigned *word)
{
    switch (offset) {
    case CP_HTP_MTG_LNZCV_SEL_OFFSET: *group = 0u; *word = 0u; return true;
    case CP_HTP_MTG_LNZCV_OFST_OFFSET: *group = 0u; *word = 1u; return true;
    case CP_HTP_MTG_LNZCV_PERIOD_OFFSET: *group = 0u; *word = 2u; return true;
    case CP_HTP_MTG_LNZCV_WINDOW_OFFSET: *group = 0u; *word = 3u; return true;
    case CP_HTP_MTG_ZPD_SEL_OFFSET: *group = 1u; *word = 0u; return true;
    case CP_HTP_MTG_ZPD_OFST_OFFSET: *group = 1u; *word = 1u; return true;
    case CP_HTP_MTG_ZPD_PERIOD_OFFSET: *group = 1u; *word = 2u; return true;
    case CP_HTP_MTG_ZPD_WINDOW_OFFSET: *group = 1u; *word = 3u; return true;
    case CP_HTP_MTG_ZPD_HSMODE_OFFSET: *group = 1u; *word = 4u; return true;
    case CP_HTP_MTG_ZPD_HSPERIOD_OFFSET: *group = 1u; *word = 5u; return true;
    default: return false;
    }
}

static uint32_t cp_htp_mtg_special_mask(unsigned group, unsigned word)
{
    static const uint32_t masks[CP_HTP_MTG_SPECIAL_GROUPS][6] = {
        {CP_HTP_MTG_LNZCV_SEL_MASK, CP_HTP_MTG_LNZCV_OFST_MASK,
         CP_HTP_MTG_LNZCV_PERIOD_MASK, CP_HTP_MTG_LNZCV_WINDOW_MASK, 0u, 0u},
        {CP_HTP_MTG_ZPD_SEL_MASK, CP_HTP_MTG_ZPD_OFST_MASK,
         CP_HTP_MTG_ZPD_PERIOD_MASK, CP_HTP_MTG_ZPD_WINDOW_MASK,
         CP_HTP_MTG_ZPD_HSMODE_MASK, CP_HTP_MTG_ZPD_HSPERIOD_MASK},
    };

    return masks[group][word];
}

static bool cp_htp_selector_lookup(uint32_t key, unsigned *row, unsigned *column)
{
    if (key & 3u) {
        return false;
    }
    for (unsigned i = 1; i <= CP_HTP_SELECTOR_COUNT; i++) {
        uint32_t lo = CP_HTP_SELECTOR_LOW(i);  /* absolute */
        uint32_t hi = CP_HTP_SELECTOR_HIGH(i); /* core offset */

        if (key >= lo && key < lo + 12u) {
            *column = (key - lo) / 4u;
        } else if (key >= hi && key < hi + 8u) {
            *column = 3u + (key - hi) / 4u;
        } else {
            continue;
        }
        *row = i - 1u;
        return true;
    }
    return false;
}

int cp_htp_read(const struct cp_htp *s, uint32_t offset, uint32_t *out)
{
    unsigned row, column;

    if (s == NULL || out == NULL) {
        return CP_HTP_ERR_ACCESS;
    }
    if (cp_htp_selector_lookup(offset, &row, &column)) {
        *out = s->selector[row][column];
        return CP_HTP_OK;
    }
    /* r104: selector-118 opaque words. 0xf54004f4 lies below CP_HTP_WINDOW_BASE and is dispatched by its
     * absolute address, before every window-relative lookup (an unsigned core offset would underflow). */
    if (offset == CP_HTP_WORD_04F4_ADDRESS) {
        *out = s->word_04f4;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_WORD_0CF4_OFFSET) {
        *out = s->word_0cf4;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_WORD_04F8_ADDRESS) {
        *out = s->word_04f8;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_WORD_0CF0_OFFSET) {
        *out = s->word_0cf0;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_WORD_04F0_ADDRESS) {
        *out = s->word_04f0;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_REG5D0_OFFSET) {
        if (!s->reg5d0_initialized) {
            return CP_HTP_ERR_UNINITIALIZED;
        }
        *out = s->reg5d0;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_REG5D4_OFFSET) {
        if (!s->reg5d4_initialized) {
            return CP_HTP_ERR_UNINITIALIZED;
        }
        *out = s->reg5d4;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_REG5E0_OFFSET) {
        if (!s->reg5e0_initialized) {
            return CP_HTP_ERR_UNINITIALIZED;
        }
        *out = s->reg5e0;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_REG5E4_OFFSET) {
        if (!s->reg5e4_initialized) {
            return CP_HTP_ERR_UNINITIALIZED;
        }
        *out = s->reg5e4;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_REGDD4_OFFSET) {
        if (!s->regdd4_initialized) {
            return CP_HTP_ERR_UNINITIALIZED;
        }
        *out = s->regdd4;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_REGDD0_OFFSET) {
        if (!s->regdd0_initialized) {
            return CP_HTP_ERR_UNINITIALIZED;
        }
        *out = s->regdd0;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_REG8030_OFFSET) {
        *out = s->reg8030;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_REG8034_OFFSET) {
        *out = s->reg8034;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_REG8038_OFFSET) {
        *out = s->frcrtg2;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SEL_OFFSET) {
        *out = s->mtg_sel;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SEL_HD_PERIOD_OFFSET) {
        if (!s->mtg_sel_hd_period_initialized) {
            return CP_HTP_ERR_UNINITIALIZED;
        }
        *out = s->mtg_sel_hd_period;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SEL_24_PERIOD_OFFSET) {
        if (!s->mtg_sel_24_period_initialized) {
            return CP_HTP_ERR_UNINITIALIZED;
        }
        *out = s->mtg_sel_24_period;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_REF_DET_OFFSET) {
        *out = s->mtg_ref_det;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_REF_HD_OFFSET) {
        if (!s->mtg_ref_hd_initialized) {
            return CP_HTP_ERR_UNINITIALIZED;
        }
        *out = s->mtg_ref_hd;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_REF_24_OFFSET) {
        if (!s->mtg_ref_24_initialized) {
            return CP_HTP_ERR_UNINITIALIZED;
        }
        *out = s->mtg_ref_24;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_CDC_RECV_SEL_OFFSET) {
        *out = s->mtg_cdc_recv_sel;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_CDC_RECV_OFST_OFFSET) {
        *out = s->mtg_cdc_recv_ofst;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_RECV_PERIOD_OFFSET) {
        *out = s->mtg_syn_recv_period;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_RECV_WINDOW_OFFSET) {
        *out = s->mtg_syn_recv_window;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_RECV_HSMODE_OFFSET) {
        *out = s->mtg_syn_recv_hsmode;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_RECV_HSPERIOD_OFFSET) {
        *out = s->mtg_syn_recv_hsperiod;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_CDC_ABB_SEL_OFFSET) {
        *out = s->mtg_cdc_abb_sel;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_CDC_ABB_OFST_OFFSET) {
        *out = s->mtg_cdc_abb_ofst;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_CDC_AUD_SEL_OFFSET) {
        *out = s->mtg_cdc_aud_sel;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_CDC_AUD_OFST_OFFSET) {
        *out = s->mtg_cdc_aud_ofst;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_FINV_0_OFFSET) {
        *out = s->mtg_syn_finv_0;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_AUD_PERIOD_OFFSET) {
        *out = s->mtg_syn_aud_period;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_AUD_WINDOW_OFFSET) {
        *out = s->mtg_syn_aud_window;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_AUD_HALFPERIOD_OFFSET) {
        *out = s->mtg_syn_aud_halfperiod;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_CDC_DMYVBB3_SEL_OFFSET) {
        *out = s->mtg_cdc_dmyvbb3_sel;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_CDC_DMYVBB3_OFST_OFFSET) {
        *out = s->mtg_cdc_dmyvbb3_ofst;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_DMYVBB3_PERIOD_OFFSET) {
        *out = s->mtg_syn_dmyvbb3_period;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_DMYVBB3_WINDOW_OFFSET) {
        *out = s->mtg_syn_dmyvbb3_window;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_DMYVBB3_HSMODE_OFFSET) {
        *out = s->mtg_syn_dmyvbb3_hsmode;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_DMYVBB3_HSPERIOD_OFFSET) {
        *out = s->mtg_syn_dmyvbb3_hsperiod;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_ABB_PERIOD_OFFSET) {
        *out = s->mtg_syn_abb_period;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_ABB_WINDOW_OFFSET) {
        *out = s->mtg_syn_abb_window;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_REGLT1_PERIOD_OFFSET) {
        *out = s->mtg_syn_reglt1_period;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_REGLT1_WINDOW_OFFSET) {
        *out = s->mtg_syn_reglt1_window;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_CDC_DMYVBB0_SEL_OFFSET) {
        *out = s->mtg_cdc_dmyvbb0_sel;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_CDC_DMYVBB0_OFST_OFFSET) {
        *out = s->mtg_cdc_dmyvbb0_ofst;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_CDC_REGLT1_SEL_OFFSET) {
        *out = s->mtg_cdc_reglt1_sel;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_CDC_REGLT1_OFST_OFFSET) {
        *out = s->mtg_cdc_reglt1_ofst;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_FINV_1_OFFSET) {
        *out = s->mtg_syn_finv_1;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_ASYNC_0_OFFSET) {
        *out = s->mtg_syn_async_0;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_ASYNC_1_OFFSET) {
        *out = s->mtg_syn_async_1;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_ASYNC_2_OFFSET) {
        *out = s->mtg_syn_async_2;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_DMYVBB0_PERIOD_OFFSET) {
        *out = s->mtg_syn_dmyvbb0_period;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_DMYVBB0_WINDOW_OFFSET) {
        *out = s->mtg_syn_dmyvbb0_window;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_DMYVBB0_HSMODE_OFFSET) {
        *out = s->mtg_syn_dmyvbb0_hsmode;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_DMYVBB0_HSPERIOD_OFFSET) {
        *out = s->mtg_syn_dmyvbb0_hsperiod;
        return CP_HTP_OK;
    }
    unsigned group, word;
    if (cp_htp_mtg_group_lookup(offset, &group, &word)) {
        *out = s->mtg_group[group][word];
        return CP_HTP_OK;
    }
    if (cp_htp_mtg_special_lookup(offset, &group, &word)) {
        *out = s->mtg_special[group][word];
        return CP_HTP_OK;
    }
    unsigned index;
    uint32_t mask;
    if (cp_htp_bit_table_lookup(offset, &index, &mask)) {
        (void)mask;
        *out = s->bit_table[index];
        return CP_HTP_OK;
    }
    if (cp_htp_r67_lookup(offset, &index, &mask)) {
        (void)mask;
        *out = s->r67[index];
        return CP_HTP_OK;
    }
    if (cp_htp_vfc_lookup(offset, &index, &mask)) {
        (void)mask;
        *out = s->vfc[index];
        return CP_HTP_OK;
    }
    /* r79: opaque full-width selector-102 words; the stored value is returned as is. */
    if (offset == CP_HTP_WORD_0610_OFFSET) {
        *out = s->word_0610;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_WORD_0E10_OFFSET) {
        *out = s->word_0e10;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_WORD_0620_OFFSET) {
        *out = s->word_0620;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_WORD_0630_OFFSET) {
        *out = s->word_0630;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_WORD_0E20_OFFSET) {
        *out = s->word_0e20;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_WORD_0E30_OFFSET) {
        *out = s->word_0e30;
        return CP_HTP_OK;
    }
    /* r107: selector-1 opaque full-width storage at 0xf5400e00/0xf5400600. */
    if (offset == CP_HTP_WORD_0E00_OFFSET) {
        *out = s->word_0e00;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_WORD_0600_OFFSET) {
        *out = s->word_0600;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_STROBE0000_OFFSET) {
        *out = s->strobe0000;
        return CP_HTP_OK;
    }
    return CP_HTP_ERR_ACCESS;
}

int cp_htp_write(struct cp_htp *s, uint32_t offset, uint32_t value)
{
    unsigned row, column;

    if (s == NULL) {
        return CP_HTP_ERR_ACCESS;
    }
    if (cp_htp_selector_lookup(offset, &row, &column)) {
        s->selector[row][column] = value;
        return CP_HTP_OK;
    }
    /* r104: opaque full-width storage; 0xf54004f4 by absolute address, 0xf5400cf4 by core offset. */
    if (offset == CP_HTP_WORD_04F4_ADDRESS) {
        s->word_04f4 = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_WORD_0CF4_OFFSET) {
        s->word_0cf4 = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_WORD_04F8_ADDRESS) {
        s->word_04f8 = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_WORD_0CF0_OFFSET) {
        s->word_0cf0 = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_WORD_04F0_ADDRESS) {
        s->word_04f0 = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_REG5D0_OFFSET) {
        s->reg5d0 = value;
        s->reg5d0_initialized = true;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_REG5D4_OFFSET) {
        s->reg5d4 = value;
        s->reg5d4_initialized = true;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_REG5E0_OFFSET) {
        s->reg5e0 = value;
        s->reg5e0_initialized = true;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_REG5E4_OFFSET) {
        s->reg5e4 = value;
        s->reg5e4_initialized = true;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_REGDD4_OFFSET) {
        s->regdd4 = value;
        s->regdd4_initialized = true;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_REGDD0_OFFSET) {
        s->regdd0 = value;
        s->regdd0_initialized = true;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_REG8030_OFFSET) {
        if (value & ~CP_HTP_REG8030_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->reg8030 = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_REG8034_OFFSET) {
        if (value & ~CP_HTP_REG8034_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->reg8034 = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_REG8038_OFFSET) {
        if (value & ~CP_HTP_FRCRTG2_SEL_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->frcrtg2 = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SEL_OFFSET) {
        if (value & ~CP_HTP_MTG_SEL_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_sel = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SEL_HD_PERIOD_OFFSET) {
        s->mtg_sel_hd_period = value;
        s->mtg_sel_hd_period_initialized = true;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SEL_24_PERIOD_OFFSET) {
        s->mtg_sel_24_period = value;
        s->mtg_sel_24_period_initialized = true;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_REF_DET_OFFSET) {
        if (value & ~CP_HTP_MTG_REF_DET_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_ref_det = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_REF_HD_OFFSET) {
        s->mtg_ref_hd = value;
        s->mtg_ref_hd_initialized = true;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_REF_24_OFFSET) {
        s->mtg_ref_24 = value;
        s->mtg_ref_24_initialized = true;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_CDC_RECV_SEL_OFFSET) {
        if (value & ~CP_HTP_MTG_CDC_RECV_SEL_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_cdc_recv_sel = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_CDC_RECV_OFST_OFFSET) {
        if (value & ~CP_HTP_MTG_CDC_RECV_OFST_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_cdc_recv_ofst = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_RECV_PERIOD_OFFSET) {
        if (value & ~CP_HTP_MTG_SYN_RECV_PERIOD_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_syn_recv_period = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_RECV_WINDOW_OFFSET) {
        if (value & ~CP_HTP_MTG_SYN_RECV_WINDOW_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_syn_recv_window = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_RECV_HSMODE_OFFSET) {
        if (value & ~CP_HTP_MTG_SYN_RECV_HSMODE_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_syn_recv_hsmode = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_RECV_HSPERIOD_OFFSET) {
        if (value & ~CP_HTP_MTG_SYN_RECV_HSPERIOD_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_syn_recv_hsperiod = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_CDC_ABB_SEL_OFFSET) {
        if (value & ~CP_HTP_MTG_CDC_ABB_SEL_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_cdc_abb_sel = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_CDC_ABB_OFST_OFFSET) {
        if (value & ~CP_HTP_MTG_CDC_ABB_OFST_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_cdc_abb_ofst = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_CDC_AUD_SEL_OFFSET) {
        if (value & ~CP_HTP_MTG_CDC_AUD_SEL_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_cdc_aud_sel = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_CDC_AUD_OFST_OFFSET) {
        if (value & ~CP_HTP_MTG_CDC_AUD_OFST_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_cdc_aud_ofst = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_FINV_0_OFFSET) {
        if (value & ~CP_HTP_MTG_SYN_FINV_0_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_syn_finv_0 = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_AUD_PERIOD_OFFSET) {
        if (value & ~CP_HTP_MTG_SYN_AUD_PERIOD_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_syn_aud_period = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_AUD_WINDOW_OFFSET) {
        if (value & ~CP_HTP_MTG_SYN_AUD_WINDOW_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_syn_aud_window = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_AUD_HALFPERIOD_OFFSET) {
        if (value & ~CP_HTP_MTG_SYN_AUD_HALFPERIOD_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_syn_aud_halfperiod = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_CDC_DMYVBB3_SEL_OFFSET) {
        if (value & ~CP_HTP_MTG_CDC_DMYVBB3_SEL_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_cdc_dmyvbb3_sel = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_CDC_DMYVBB3_OFST_OFFSET) {
        if (value & ~CP_HTP_MTG_CDC_DMYVBB3_OFST_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_cdc_dmyvbb3_ofst = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_DMYVBB3_PERIOD_OFFSET) {
        if (value & ~CP_HTP_MTG_SYN_DMYVBB3_PERIOD_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_syn_dmyvbb3_period = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_DMYVBB3_WINDOW_OFFSET) {
        if (value & ~CP_HTP_MTG_SYN_DMYVBB3_WINDOW_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_syn_dmyvbb3_window = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_DMYVBB3_HSMODE_OFFSET) {
        if (value & ~CP_HTP_MTG_SYN_DMYVBB3_HSMODE_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_syn_dmyvbb3_hsmode = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_DMYVBB3_HSPERIOD_OFFSET) {
        if (value & ~CP_HTP_MTG_SYN_DMYVBB3_HSPERIOD_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_syn_dmyvbb3_hsperiod = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_ABB_PERIOD_OFFSET) {
        if (value & ~CP_HTP_MTG_SYN_ABB_PERIOD_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_syn_abb_period = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_ABB_WINDOW_OFFSET) {
        if (value & ~CP_HTP_MTG_SYN_ABB_WINDOW_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_syn_abb_window = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_REGLT1_PERIOD_OFFSET) {
        if (value & ~CP_HTP_MTG_SYN_REGLT1_PERIOD_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_syn_reglt1_period = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_REGLT1_WINDOW_OFFSET) {
        if (value & ~CP_HTP_MTG_SYN_REGLT1_WINDOW_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_syn_reglt1_window = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_CDC_DMYVBB0_SEL_OFFSET) {
        if (value & ~CP_HTP_MTG_CDC_DMYVBB0_SEL_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_cdc_dmyvbb0_sel = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_CDC_DMYVBB0_OFST_OFFSET) {
        if (value & ~CP_HTP_MTG_CDC_DMYVBB0_OFST_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_cdc_dmyvbb0_ofst = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_CDC_REGLT1_SEL_OFFSET) {
        if (value & ~CP_HTP_MTG_CDC_REGLT1_SEL_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_cdc_reglt1_sel = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_CDC_REGLT1_OFST_OFFSET) {
        if (value & ~CP_HTP_MTG_CDC_REGLT1_OFST_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_cdc_reglt1_ofst = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_FINV_1_OFFSET) {
        if (value & ~CP_HTP_MTG_SYN_FINV_1_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_syn_finv_1 = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_ASYNC_0_OFFSET) {
        if (value & ~CP_HTP_MTG_SYN_ASYNC_0_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_syn_async_0 = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_ASYNC_1_OFFSET) {
        if (value & ~CP_HTP_MTG_SYN_ASYNC_1_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_syn_async_1 = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_ASYNC_2_OFFSET) {
        if (value & ~CP_HTP_MTG_SYN_ASYNC_2_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_syn_async_2 = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_DMYVBB0_PERIOD_OFFSET) {
        if (value & ~CP_HTP_MTG_SYN_DMYVBB0_PERIOD_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_syn_dmyvbb0_period = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_DMYVBB0_WINDOW_OFFSET) {
        if (value & ~CP_HTP_MTG_SYN_DMYVBB0_WINDOW_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_syn_dmyvbb0_window = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_DMYVBB0_HSMODE_OFFSET) {
        if (value & ~CP_HTP_MTG_SYN_DMYVBB0_HSMODE_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_syn_dmyvbb0_hsmode = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_DMYVBB0_HSPERIOD_OFFSET) {
        if (value & ~CP_HTP_MTG_SYN_DMYVBB0_HSPERIOD_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_syn_dmyvbb0_hsperiod = value;
        return CP_HTP_OK;
    }
    unsigned group, word;
    if (cp_htp_mtg_group_lookup(offset, &group, &word)) {
        if (value & ~cp_htp_mtg_group_mask(group, word)) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_group[group][word] = value;
        return CP_HTP_OK;
    }
    if (cp_htp_mtg_special_lookup(offset, &group, &word)) {
        if (value & ~cp_htp_mtg_special_mask(group, word)) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_special[group][word] = value;
        return CP_HTP_OK;
    }
    unsigned index;
    uint32_t mask;
    if (cp_htp_bit_table_lookup(offset, &index, &mask)) {
        if (value & ~mask) {
            return CP_HTP_ERR_ACCESS;
        }
        s->bit_table[index] = value;
        return CP_HTP_OK;
    }
    if (cp_htp_r67_lookup(offset, &index, &mask)) {
        if (value & ~mask) {
            return CP_HTP_ERR_ACCESS;
        }
        /* Only the literal 3 store is proven for FCS's opaque 0x5000 word. */
        if (index == 14u && value != 3u) {
            return CP_HTP_ERR_ACCESS;
        }
        s->r67[index] = value;
        return CP_HTP_OK;
    }
    if (cp_htp_vfc_lookup(offset, &index, &mask)) {
        if (value & ~mask) {
            return CP_HTP_ERR_ACCESS;
        }
        s->vfc[index] = value;
        return CP_HTP_OK;
    }
    /* r79: opaque storage; the value is neither masked nor interpreted (#662/#663). */
    if (offset == CP_HTP_WORD_0610_OFFSET) {
        s->word_0610 = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_WORD_0E10_OFFSET) {
        s->word_0e10 = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_WORD_0620_OFFSET) {
        s->word_0620 = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_WORD_0630_OFFSET) {
        s->word_0630 = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_WORD_0E20_OFFSET) {
        s->word_0e20 = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_WORD_0E30_OFFSET) {
        s->word_0e30 = value;
        return CP_HTP_OK;
    }
    /* r107: selector-1 opaque full-width storage at 0xf5400e00/0xf5400600. */
    if (offset == CP_HTP_WORD_0E00_OFFSET) {
        s->word_0e00 = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_WORD_0600_OFFSET) {
        s->word_0600 = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_STROBE0000_OFFSET) {
        if (value & ~CP_HTP_STROBE0000_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->strobe0000 = value;
        return CP_HTP_OK;
    }
    return CP_HTP_ERR_ACCESS;
}
