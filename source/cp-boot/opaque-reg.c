/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Generic opaque configuration word: last-write storage only, no hardware semantics are inferred. */
#include "opaque-reg.h"

#include <stddef.h>
#include <string.h>

static bool width_ok(unsigned width)
{
    return width == OPAQUE_REG_WIDTH16 || width == OPAQUE_REG_WIDTH32;
}

int opaque_reg_init(struct opaque_reg *s, unsigned width)
{
    if (s == NULL || !width_ok(width)) {
        return OPAQUE_REG_ERR_ACCESS;
    }
    memset(s, 0, sizeof(*s));
    s->width = (uint8_t)width;
    return OPAQUE_REG_OK;
}

uint32_t opaque_reg_offset(const struct opaque_reg *s)
{
    /* An uninitialised struct (width 0) has no register; the offset below is then never accepted. */
    return s == NULL ? OPAQUE_REG_WINDOW_SIZE : OPAQUE_REG_WINDOW_SIZE - s->width;
}

bool opaque_reg_accepts(const struct opaque_reg *s, uint64_t offset, unsigned size)
{
    return s != NULL && width_ok(s->width) && size == s->width && offset == opaque_reg_offset(s);
}

int opaque_reg_read(const struct opaque_reg *s, uint64_t offset, unsigned size, uint32_t *out)
{
    if (out == NULL || !opaque_reg_accepts(s, offset, size)) {
        return OPAQUE_REG_ERR_ACCESS;
    }
    *out = s->last_write;
    return OPAQUE_REG_OK;
}

int opaque_reg_write(struct opaque_reg *s, uint64_t offset, unsigned size, uint32_t value)
{
    if (!opaque_reg_accepts(s, offset, size)) {
        return OPAQUE_REG_ERR_ACCESS;
    }
    s->last_write = s->width == OPAQUE_REG_WIDTH16 ? (value & 0xffffu) : value;
    return OPAQUE_REG_OK;
}
