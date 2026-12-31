/* SPDX-License-Identifier: GPL-2.0-or-later */
/* One opaque F493 configuration word; no hardware semantics are inferred. */
#include "f493.h"

#include <stddef.h>
#include <string.h>

int f493_config_init(struct f493_config *s)
{
    if (s == NULL) {
        return F493_CONFIG_ERR_ACCESS;
    }
    memset(s, 0, sizeof(*s));
    return F493_CONFIG_OK;
}

int f493_config_read_word(const struct f493_config *s, unsigned word, uint32_t offset, uint32_t *out)
{
    if (s == NULL || out == NULL || offset != 0 || word >= F493_CONFIG_WORD_COUNT) {
        return F493_CONFIG_ERR_ACCESS;
    }
    switch (word) {
    case F493_CONFIG_WORD_E4:
        *out = s->e4_last_write;
        break;
    case F493_CONFIG_WORD_E8:
        *out = s->e8_last_write;
        break;
    case F493_CONFIG_WORD_EC:
        *out = s->ec_last_write;
        break;
    case F493_CONFIG_WORD_BANK0_100:
        *out = s->bank0_100_last_write;
        break;
    case F493_CONFIG_WORD_BANK0_F8:
        *out = s->bank0_f8_last_write;
        break;
    case F493_CONFIG_WORD_BANK1_100:
        *out = s->bank1_100_last_write;
        break;
    case F493_CONFIG_WORD_BANK1_F8:
        *out = s->bank1_f8_last_write;
        break;
    case F493_CONFIG_WORD_BANK2_100:
        *out = s->bank2_100_last_write;
        break;
    case F493_CONFIG_WORD_BANK2_F8:
        *out = s->bank2_f8_last_write;
        break;
    case F493_CONFIG_WORD_BCH7_HIGH:
        *out = s->bch7_high_last_write;
        break;
    case F493_CONFIG_WORD_BCH7_LOW:
        *out = s->bch7_low_last_write;
        break;
    default:
        return F493_CONFIG_ERR_ACCESS;
    }
    return F493_CONFIG_OK;
}

int f493_config_write_word(struct f493_config *s, unsigned word, uint32_t offset, uint32_t value)
{
    if (s == NULL || offset != 0 || word >= F493_CONFIG_WORD_COUNT) {
        return F493_CONFIG_ERR_ACCESS;
    }
    switch (word) {
    case F493_CONFIG_WORD_E4:
        s->e4_last_write = value;
        break;
    case F493_CONFIG_WORD_E8:
        s->e8_last_write = value;
        break;
    case F493_CONFIG_WORD_EC:
        s->ec_last_write = value;
        break;
    case F493_CONFIG_WORD_BANK0_100:
        s->bank0_100_last_write = value;
        break;
    case F493_CONFIG_WORD_BANK0_F8:
        s->bank0_f8_last_write = value;
        break;
    case F493_CONFIG_WORD_BANK1_100:
        s->bank1_100_last_write = value;
        break;
    case F493_CONFIG_WORD_BANK1_F8:
        s->bank1_f8_last_write = value;
        break;
    case F493_CONFIG_WORD_BANK2_100:
        s->bank2_100_last_write = value;
        break;
    case F493_CONFIG_WORD_BANK2_F8:
        s->bank2_f8_last_write = value;
        break;
    case F493_CONFIG_WORD_BCH7_HIGH:
        s->bch7_high_last_write = value;
        break;
    case F493_CONFIG_WORD_BCH7_LOW:
        s->bch7_low_last_write = value;
        break;
    case F493_CONFIG_WORD_BANK2_A3_SELECT:
        s->bank2_a3_select = value;
        break;
    case F493_CONFIG_WORD_BANK2_INPUT20_CONFIG:
        s->bank2_input20_config = value;
        break;
    case F493_CONFIG_WORD_BANK0_A3_SELECT:
        s->bank0_a3_select = value;
        break;
    case F493_CONFIG_WORD_BANK0_INPUT21_CONFIG:
        s->bank0_input21_config = value;
        break;
    case F493_CONFIG_WORD_BANK1_058:
        s->bank1_058 = value;
        break;
    case F493_CONFIG_WORD_BANK1_0D8:
        s->bank1_0d8 = value;
        break;
    case F493_CONFIG_WORD_BANK0_054:
        s->bank0_054 = value;
        break;
    default:
        return F493_CONFIG_ERR_ACCESS;
    }
    return F493_CONFIG_OK;
}

int f493_config_read(const struct f493_config *s, uint32_t offset, uint32_t *out)
{
    return f493_config_read_word(s, F493_CONFIG_WORD_EC, offset, out);
}

int f493_config_write(struct f493_config *s, uint32_t offset, uint32_t value)
{
    return f493_config_write_word(s, F493_CONFIG_WORD_EC, offset, value);
}
