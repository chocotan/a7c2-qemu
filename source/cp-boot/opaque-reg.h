/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef A7C2_CP_OPAQUE_REG_H
#define A7C2_CP_OPAQUE_REG_H

#include <stdbool.h>
#include <stdint.h>

/* One generic opaque configuration word. `width` selects an aligned 32-bit word (4) or an aligned halfword (2).
 * The word is plain last-write storage: reads return the stored value, writes store it, nothing else happens.
 * Model reset is 0; the physical reset value is UNKNOWN and is never claimed. */
#define OPAQUE_REG_WIDTH32 4u
#define OPAQUE_REG_WIDTH16 2u
/* The QEMU adapter maps one 4-byte window per word and keeps the register in its top `width` bytes:
 * full32 -> window offset 0, halfword -> window offset 2 (the lower half is a guard that rejects whole). */
#define OPAQUE_REG_WINDOW_SIZE 4u
#define OPAQUE_REG_LOG_CAP 32u

enum opaque_reg_result {
    OPAQUE_REG_OK = 0,
    OPAQUE_REG_ERR_ACCESS = -1,
};

struct opaque_reg {
    uint32_t last_write; /* full-16 storage for the halfword width; model reset = 0 */
    uint8_t width;       /* OPAQUE_REG_WIDTH16 or OPAQUE_REG_WIDTH32; anything else rejects every access */
};

int opaque_reg_init(struct opaque_reg *s, unsigned width);
/* Register offset inside the 4-byte window: 0 for full32, 2 for the halfword. */
uint32_t opaque_reg_offset(const struct opaque_reg *s);
/* Exactly one (offset, size) pair is accepted per width: (offset, width). Reads and writes share the rule. */
bool opaque_reg_accepts(const struct opaque_reg *s, uint64_t offset, unsigned size);
int opaque_reg_read(const struct opaque_reg *s, uint64_t offset, unsigned size, uint32_t *out);
int opaque_reg_write(struct opaque_reg *s, uint64_t offset, unsigned size, uint32_t value);

/* QEMU adapter: one a7c2-cp-opaque-reg instance per word, property "width" = 2 or 4 (default 4).
 * No IRQ, ready, status producer, clock, reset or any other side effect is modelled. */

#endif
