/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Opaque GPIO1 word storage only: no pin direction/function/IRQ/clock semantics. */
#include "gpio1-func.h"

#include <stddef.h>
#include <string.h>

int cp_gpio1_func_init(struct cp_gpio1_func *s, const char *profile)
{
    if (s == NULL || profile == NULL || strcmp(profile, CP_GPIO1_FUNC_PROFILE) != 0) {
        return -1;
    }
    memset(s, 0, sizeof(*s));
    return 0;
}

int cp_gpio1_func_read_word(const struct cp_gpio1_func *s, unsigned word, uint32_t offset, uint32_t *out)
{
    if (s == NULL || out == NULL || offset != 0 || word >= CP_GPIO1_WORD_COUNT) {
        return -1;
    }
    switch (word) {
    case CP_GPIO1_WORD_DIR:
        *out = s->dir;
        break;
    case CP_GPIO1_WORD_FUNC:
        *out = s->latch;
        break;
    case CP_GPIO1_WORD_INEN:
        *out = s->inen;
        break;
    default:
        return -1;
    }
    return 0;
}

int cp_gpio1_func_write_word(struct cp_gpio1_func *s, unsigned word, uint32_t offset, uint32_t value)
{
    if (s == NULL || offset != 0 || word >= CP_GPIO1_WORD_COUNT) {
        return -1;
    }
    switch (word) {
    case CP_GPIO1_WORD_DIR:
        s->dir = value;
        break;
    case CP_GPIO1_WORD_FUNC:
        s->latch = value;
        break;
    case CP_GPIO1_WORD_INEN:
        s->inen = value;
        break;
    default:
        return -1;
    }
    return 0;
}

int cp_gpio1_func_read(struct cp_gpio1_func *s, uint32_t offset, uint32_t *out)
{
    return cp_gpio1_func_read_word(s, CP_GPIO1_WORD_FUNC, offset, out);
}

int cp_gpio1_func_write(struct cp_gpio1_func *s, uint32_t offset, uint32_t value)
{
    return cp_gpio1_func_write_word(s, CP_GPIO1_WORD_FUNC, offset, value);
}
