/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef A7C2_CP_F55A_WORD_H
#define A7C2_CP_F55A_WORD_H

#include <stdbool.h>
#include <stdint.h>

/* Experimental storage only. The observed byte read aborted before returning data. */
static inline bool f55a_accepts(uint64_t offset, unsigned size, bool write)
{
    return write ? offset == 0 && size == 4 : offset < 4 && size == 1;
}

static inline bool f55a_read(uint32_t word, uint64_t offset, unsigned size, uint64_t *out)
{
    if (!f55a_accepts(offset, size, false)) {
        return false;
    }
    *out = (uint8_t)(word >> (offset * 8));
    return true;
}

static inline bool f55a_write(uint32_t *word, uint64_t offset, unsigned size, uint64_t data)
{
    if (!f55a_accepts(offset, size, true)) {
        return false;
    }
    *word = (uint32_t)data;
    return true;
}

#endif
