/* SPDX-License-Identifier: GPL-2.0-or-later */
/* SRST_MISC CLR candidate: write-only diagnostics, no inferred reset semantics. */
#include "srst-misc-clr.h"

#include <stddef.h>
#include <string.h>

int srst_misc_clr_init(struct srst_misc_clr *s)
{
    if (s == NULL) {
        return SRST_MISC_CLR_ERR_ACCESS;
    }
    memset(s, 0, sizeof(*s));
    return SRST_MISC_CLR_OK;
}

int srst_misc_clr_write(struct srst_misc_clr *s, uint32_t offset, uint32_t value)
{
    if (s == NULL || offset != 0) {
        return SRST_MISC_CLR_ERR_ACCESS;
    }
    s->diagnostic_last_write = value;
    s->diagnostic_write_count++;
    return SRST_MISC_CLR_OK;
}

int srst_misc_clr_read(const struct srst_misc_clr *s, uint32_t offset, uint32_t *out)
{
    (void)s;
    (void)offset;
    (void)out;
    return SRST_MISC_CLR_ERR_ACCESS;
}
