/* Host-only diagnostic selftest; no MMIO read-back is used as evidence. */
#include "srst-misc-clr.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    struct srst_misc_clr s;
    uint32_t out = 0xfeedface;

    assert(srst_misc_clr_init(&s) == SRST_MISC_CLR_OK);
    assert(s.diagnostic_last_write == 0 && s.diagnostic_write_count == 0);
    assert(srst_misc_clr_read(&s, 0, &out) == SRST_MISC_CLR_ERR_ACCESS && out == 0xfeedface);
    assert(srst_misc_clr_read(&s, 4, &out) == SRST_MISC_CLR_ERR_ACCESS && out == 0xfeedface);
    assert(srst_misc_clr_write(NULL, 0, 1) == SRST_MISC_CLR_ERR_ACCESS);

    assert(srst_misc_clr_write(&s, 0, 0x00100000u) == SRST_MISC_CLR_OK);
    assert(s.diagnostic_last_write == 0x00100000u && s.diagnostic_write_count == 1);
    assert(srst_misc_clr_write(&s, 4, 0xdeadbeefu) == SRST_MISC_CLR_ERR_ACCESS);
    assert(s.diagnostic_last_write == 0x00100000u && s.diagnostic_write_count == 1);
    assert(srst_misc_clr_read(&s, 0, &out) == SRST_MISC_CLR_ERR_ACCESS && out == 0xfeedface);

    assert(srst_misc_clr_write(&s, 0, 0) == SRST_MISC_CLR_OK);
    assert(srst_misc_clr_write(&s, 0, 0xffffffffu) == SRST_MISC_CLR_OK);
    assert(srst_misc_clr_write(&s, 0, 0xdeadbeefu) == SRST_MISC_CLR_OK);
    assert(s.diagnostic_last_write == 0xdeadbeefu && s.diagnostic_write_count == 4);

    assert(srst_misc_clr_init(&s) == SRST_MISC_CLR_OK);
    assert(s.diagnostic_last_write == 0 && s.diagnostic_write_count == 0);
    puts("ALL SRST_MISC_CLR DIAGNOSTIC CHECKS PASSED");
    return 0;
}
