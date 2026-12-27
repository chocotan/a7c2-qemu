/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef A7C2_CP_ADC_CLKCTL_H
#define A7C2_CP_ADC_CLKCTL_H

#include <stdint.h>

#define ADC_CLKCTL_ADDRESS_00 0xf1040000u
#define ADC_CLKCTL_ADDRESS_04 0xf1040004u
#define ADC_CLKCTL_ADDRESS_08 0xf1040008u
#define ADC_CLKCTL_ADDRESS_0C 0xf104000cu
#define ADC_CLKCTL_ADDRESS_50 0xf1040050u
#define ADC_CLKCTL_ADDRESS_44 0xf1040044u
#define ADC_CLKCTL_ADDRESS_48 0xf1040048u
#define ADC_CLKCTL_ADDRESS_4C 0xf104004cu
#define ADC_CLKCTL_PAGE_BASE 0xf1040000u
#define ADC_CLKCTL_PAGE_OFFSET_00 (ADC_CLKCTL_ADDRESS_00 - ADC_CLKCTL_PAGE_BASE)
#define ADC_CLKCTL_PAGE_OFFSET_04 (ADC_CLKCTL_ADDRESS_04 - ADC_CLKCTL_PAGE_BASE)
#define ADC_CLKCTL_PAGE_OFFSET_08 (ADC_CLKCTL_ADDRESS_08 - ADC_CLKCTL_PAGE_BASE)
#define ADC_CLKCTL_PAGE_OFFSET_0C (ADC_CLKCTL_ADDRESS_0C - ADC_CLKCTL_PAGE_BASE)
#define ADC_CLKCTL_PAGE_OFFSET_50 (ADC_CLKCTL_ADDRESS_50 - ADC_CLKCTL_PAGE_BASE)
#define ADC_CLKCTL_PAGE_OFFSET_44 (ADC_CLKCTL_ADDRESS_44 - ADC_CLKCTL_PAGE_BASE)
#define ADC_CLKCTL_PAGE_OFFSET_48 (ADC_CLKCTL_ADDRESS_48 - ADC_CLKCTL_PAGE_BASE)
#define ADC_CLKCTL_PAGE_OFFSET_4C (ADC_CLKCTL_ADDRESS_4C - ADC_CLKCTL_PAGE_BASE)
#define ADC_CLKCTL_WINDOW_SIZE 0x2u
#define ADC_CLKCTL_WORD_COUNT 8u
#define ADC_CLKCTL_LOG_CAP 640u

#define ADC_CLKCTL_LOW3B_MASK 0x0007u
#define ADC_CLKCTL_LOW1_MASK 0x0001u
#define ADC_CLKCTL_BIT4_MASK 0x0010u
#define ADC_CLKCTL_LOW3_MASK 0x0007u
#define ADC_CLKCTL_LOW4_MASK 0x000fu

enum adc_clkctl_word {
    ADC_CLKCTL_WORD_00 = 5,
    ADC_CLKCTL_WORD_04 = 6,
    ADC_CLKCTL_WORD_08 = 7,
    ADC_CLKCTL_WORD_0C = 0,
    ADC_CLKCTL_WORD_50 = 4,
    ADC_CLKCTL_WORD_44 = 1,
    ADC_CLKCTL_WORD_48 = 2,
    ADC_CLKCTL_WORD_4C = 3,
};

enum adc_clkctl_result {
    ADC_CLKCTL_OK = 0,
    ADC_CLKCTL_ERR_ACCESS = -1,
};

struct adc_clkctl {
    /* Eight independent opaque 16-bit configuration/control latches. Model reset 0 is not a physical reset value. */
    uint16_t value[ADC_CLKCTL_WORD_COUNT];
};

int adc_clkctl_init(struct adc_clkctl *s);
/* Only offset zero of each exact halfword is accepted by the core. */
int adc_clkctl_read_word(const struct adc_clkctl *s, unsigned word, uint32_t offset, uint16_t *out);
int adc_clkctl_write_word(struct adc_clkctl *s, unsigned word, uint32_t offset, uint16_t value);
/* Host-only RMW helpers mirroring the CP's low-1-bit, low-3-bit, low-4-bit, OR-bit4, 0x50 low-3-bit, 0x00 full-16 control, 0x08 low-2-bit and 0x04 OR-bit0 sequences. */
int adc_clkctl_host_rmw_08_low2(struct adc_clkctl *s, uint16_t low2);
int adc_clkctl_host_or_04_bit0(struct adc_clkctl *s, uint16_t bit0);
int adc_clkctl_host_rmw_50_low3(struct adc_clkctl *s, uint16_t low3);
int adc_clkctl_host_or_bit4(struct adc_clkctl *s, uint16_t bit4);
int adc_clkctl_host_rmw_low1(struct adc_clkctl *s, uint16_t low1);
int adc_clkctl_host_rmw_low3(struct adc_clkctl *s, uint16_t low3);
int adc_clkctl_host_rmw_low4(struct adc_clkctl *s, uint16_t low4);

#endif
