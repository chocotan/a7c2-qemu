/* Host-only core selftest: independent full-16 storage and low-1/low-3/low-4 RMW and OR-bit4, no ADC behaviour claims. */
#include "adc-clkctl.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    struct adc_clkctl s;
    uint16_t out = 0xfeed;

    assert(adc_clkctl_init(&s) == ADC_CLKCTL_OK);
    assert(adc_clkctl_read_word(&s, ADC_CLKCTL_WORD_48, 0, &out) == ADC_CLKCTL_OK && out == 0);
    assert(adc_clkctl_read_word(&s, ADC_CLKCTL_WORD_4C, 0, &out) == ADC_CLKCTL_OK && out == 0);
    assert(adc_clkctl_read_word(&s, ADC_CLKCTL_WORD_44, 0, &out) == ADC_CLKCTL_OK && out == 0);
    assert(adc_clkctl_read_word(&s, ADC_CLKCTL_WORD_0C, 0, &out) == ADC_CLKCTL_OK && out == 0);
    assert(adc_clkctl_read_word(&s, ADC_CLKCTL_WORD_48, 2, &out) == ADC_CLKCTL_ERR_ACCESS);
    assert(adc_clkctl_write_word(&s, ADC_CLKCTL_WORD_44, 2, 1) == ADC_CLKCTL_ERR_ACCESS);
    assert(adc_clkctl_read_word(&s, ADC_CLKCTL_WORD_COUNT, 0, &out) == ADC_CLKCTL_ERR_ACCESS);
    assert(adc_clkctl_write_word(NULL, ADC_CLKCTL_WORD_48, 0, 1) == ADC_CLKCTL_ERR_ACCESS);

    assert(adc_clkctl_write_word(&s, ADC_CLKCTL_WORD_48, 0, 0xffffu) == ADC_CLKCTL_OK);
    assert(adc_clkctl_host_rmw_low3(&s, 2) == ADC_CLKCTL_OK);
    assert(adc_clkctl_read_word(&s, ADC_CLKCTL_WORD_48, 0, &out) == ADC_CLKCTL_OK && out == 0xfffau);
    assert(adc_clkctl_host_rmw_low3(&s, 7) == ADC_CLKCTL_OK);
    assert(adc_clkctl_read_word(&s, ADC_CLKCTL_WORD_48, 0, &out) == ADC_CLKCTL_OK && out == 0xffffu);
    assert(adc_clkctl_host_rmw_low3(&s, 0) == ADC_CLKCTL_OK);
    assert(adc_clkctl_read_word(&s, ADC_CLKCTL_WORD_48, 0, &out) == ADC_CLKCTL_OK && out == 0xfff8u);
    assert(adc_clkctl_write_word(&s, ADC_CLKCTL_WORD_48, 0, 0x1234u) == ADC_CLKCTL_OK);
    assert(adc_clkctl_host_rmw_low3(&s, 0x13u) == ADC_CLKCTL_OK);
    assert(adc_clkctl_read_word(&s, ADC_CLKCTL_WORD_48, 0, &out) == ADC_CLKCTL_OK && out == 0x1233u);

    assert(adc_clkctl_write_word(&s, ADC_CLKCTL_WORD_4C, 0, 0xabcd) == ADC_CLKCTL_OK);
    assert(adc_clkctl_host_rmw_low4(&s, 7) == ADC_CLKCTL_OK);
    assert(adc_clkctl_read_word(&s, ADC_CLKCTL_WORD_4C, 0, &out) == ADC_CLKCTL_OK && out == 0xabc7u);
    assert(adc_clkctl_host_rmw_low4(&s, 0) == ADC_CLKCTL_OK);
    assert(adc_clkctl_read_word(&s, ADC_CLKCTL_WORD_4C, 0, &out) == ADC_CLKCTL_OK && out == 0xabc0u);
    assert(adc_clkctl_host_rmw_low4(&s, 0x1fu) == ADC_CLKCTL_OK);
    assert(adc_clkctl_read_word(&s, ADC_CLKCTL_WORD_4C, 0, &out) == ADC_CLKCTL_OK && out == 0xabcfu);

    /* r98: the third configuration word is a bit-0 RMW latch with the upper bits preserved. */
    assert(adc_clkctl_write_word(&s, ADC_CLKCTL_WORD_44, 0, 0xabcdu) == ADC_CLKCTL_OK);
    assert(adc_clkctl_host_rmw_low1(&s, 1) == ADC_CLKCTL_OK);
    assert(adc_clkctl_read_word(&s, ADC_CLKCTL_WORD_44, 0, &out) == ADC_CLKCTL_OK && out == 0xabcdu);
    assert(adc_clkctl_host_rmw_low1(&s, 0) == ADC_CLKCTL_OK);
    assert(adc_clkctl_read_word(&s, ADC_CLKCTL_WORD_44, 0, &out) == ADC_CLKCTL_OK && out == 0xabccu);
    assert(adc_clkctl_host_rmw_low1(&s, 0x3u) == ADC_CLKCTL_OK);
    assert(adc_clkctl_read_word(&s, ADC_CLKCTL_WORD_44, 0, &out) == ADC_CLKCTL_OK && out == 0xabcdu);

    /* r99: the fourth word is an OR-bit4 configuration latch; bit0 is storage only, never a status producer. */
    assert(adc_clkctl_write_word(&s, ADC_CLKCTL_WORD_0C, 0, 0xabcdu) == ADC_CLKCTL_OK);
    assert(adc_clkctl_host_or_bit4(&s, 1) == ADC_CLKCTL_OK);
    assert(adc_clkctl_read_word(&s, ADC_CLKCTL_WORD_0C, 0, &out) == ADC_CLKCTL_OK && out == 0xabddu);  /* 0xabcd | 0x10 */
    assert(adc_clkctl_write_word(&s, ADC_CLKCTL_WORD_0C, 0, 0xabccu) == ADC_CLKCTL_OK);
    assert(adc_clkctl_host_or_bit4(&s, 1) == ADC_CLKCTL_OK);
    assert(adc_clkctl_read_word(&s, ADC_CLKCTL_WORD_0C, 0, &out) == ADC_CLKCTL_OK && out == 0xabdcu);  /* 0xabcc | 0x10 */
    assert(adc_clkctl_write_word(&s, ADC_CLKCTL_WORD_0C, 0, 0x8000u) == ADC_CLKCTL_OK);
    assert(adc_clkctl_host_or_bit4(&s, 0x10u) == ADC_CLKCTL_OK);
    assert(adc_clkctl_read_word(&s, ADC_CLKCTL_WORD_0C, 0, &out) == ADC_CLKCTL_OK && out == 0x8010u);
    assert(adc_clkctl_host_or_bit4(&s, 0) == ADC_CLKCTL_OK);
    assert(adc_clkctl_read_word(&s, ADC_CLKCTL_WORD_0C, 0, &out) == ADC_CLKCTL_OK && out == 0x8000u);

    /* The words are independent. */
    assert(adc_clkctl_read_word(&s, ADC_CLKCTL_WORD_48, 0, &out) == ADC_CLKCTL_OK && out == 0x1233u);
    assert(adc_clkctl_read_word(&s, ADC_CLKCTL_WORD_4C, 0, &out) == ADC_CLKCTL_OK && out == 0xabcfu);
    assert(adc_clkctl_read_word(&s, ADC_CLKCTL_WORD_44, 0, &out) == ADC_CLKCTL_OK && out == 0xabcdu);
    assert(adc_clkctl_read_word(&s, ADC_CLKCTL_WORD_0C, 0, &out) == ADC_CLKCTL_OK && out == 0x8000u);
    assert(adc_clkctl_init(&s) == ADC_CLKCTL_OK);
    assert(adc_clkctl_read_word(&s, ADC_CLKCTL_WORD_48, 0, &out) == ADC_CLKCTL_OK && out == 0);
    assert(adc_clkctl_read_word(&s, ADC_CLKCTL_WORD_4C, 0, &out) == ADC_CLKCTL_OK && out == 0);
    assert(adc_clkctl_read_word(&s, ADC_CLKCTL_WORD_44, 0, &out) == ADC_CLKCTL_OK && out == 0);
    assert(adc_clkctl_read_word(&s, ADC_CLKCTL_WORD_0C, 0, &out) == ADC_CLKCTL_OK && out == 0);
    puts("ALL ADC_CLKCTL CHECKS PASSED");
    return 0;
}
