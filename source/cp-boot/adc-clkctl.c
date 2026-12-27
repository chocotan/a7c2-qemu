/* SPDX-License-Identifier: GPL-2.0-or-later */
/* ADC bank0 CLKCTL configuration words: eight opaque 16-bit latches, no clock/conversion/ready semantics. */
#include "adc-clkctl.h"

#include <stddef.h>
#include <string.h>

int adc_clkctl_init(struct adc_clkctl *s)
{
    if (s == NULL) {
        return ADC_CLKCTL_ERR_ACCESS;
    }
    memset(s, 0, sizeof(*s));
    return ADC_CLKCTL_OK;
}

int adc_clkctl_read_word(const struct adc_clkctl *s, unsigned word, uint32_t offset, uint16_t *out)
{
    if (s == NULL || out == NULL || offset != 0 || word >= ADC_CLKCTL_WORD_COUNT) {
        return ADC_CLKCTL_ERR_ACCESS;
    }
    *out = s->value[word];
    return ADC_CLKCTL_OK;
}

int adc_clkctl_write_word(struct adc_clkctl *s, unsigned word, uint32_t offset, uint16_t value)
{
    if (s == NULL || offset != 0 || word >= ADC_CLKCTL_WORD_COUNT) {
        return ADC_CLKCTL_ERR_ACCESS;
    }
    s->value[word] = value;
    return ADC_CLKCTL_OK;
}

static int host_rmw(struct adc_clkctl *s, unsigned word, uint16_t mask, uint16_t low)
{
    uint16_t old = 0;
    int rc;

    if (s == NULL) {
        return ADC_CLKCTL_ERR_ACCESS;
    }
    rc = adc_clkctl_read_word(s, word, 0, &old);
    if (rc != ADC_CLKCTL_OK) {
        return rc;
    }
    return adc_clkctl_write_word(s, word, 0, (uint16_t)((old & (uint16_t)~mask) | (low & mask)));
}

int adc_clkctl_host_rmw_08_low2(struct adc_clkctl *s, uint16_t low2)
{
    return host_rmw(s, ADC_CLKCTL_WORD_08, 0x0003u, low2);
}

int adc_clkctl_host_or_04_bit0(struct adc_clkctl *s, uint16_t bit0)
{
    return host_rmw(s, ADC_CLKCTL_WORD_04, 0x0001u, bit0 ? 1u : 0u);
}

int adc_clkctl_host_rmw_50_low3(struct adc_clkctl *s, uint16_t low3)
{
    return host_rmw(s, ADC_CLKCTL_WORD_50, ADC_CLKCTL_LOW3B_MASK, low3);
}

int adc_clkctl_host_or_bit4(struct adc_clkctl *s, uint16_t bit4)
{
    /* The CP ORs bit 4 (old | 0x10); the model is plain 16-bit storage, never a status producer. */
    return host_rmw(s, ADC_CLKCTL_WORD_0C, ADC_CLKCTL_BIT4_MASK, bit4 ? ADC_CLKCTL_BIT4_MASK : 0);
}

int adc_clkctl_host_rmw_low1(struct adc_clkctl *s, uint16_t low1)
{
    return host_rmw(s, ADC_CLKCTL_WORD_44, ADC_CLKCTL_LOW1_MASK, low1);
}

int adc_clkctl_host_rmw_low3(struct adc_clkctl *s, uint16_t low3)
{
    return host_rmw(s, ADC_CLKCTL_WORD_48, ADC_CLKCTL_LOW3_MASK, low3);
}

int adc_clkctl_host_rmw_low4(struct adc_clkctl *s, uint16_t low4)
{
    return host_rmw(s, ADC_CLKCTL_WORD_4C, ADC_CLKCTL_LOW4_MASK, low4);
}
