/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef CP_GPIO1_FUNC_H
#define CP_GPIO1_FUNC_H

#include <stdint.h>

#define CP_GPIO1_FUNC_PROFILE "virtual-cp-gpio1-func-v1"
#define CP_GPIO1_WORD_COUNT 3u

enum cp_gpio1_word {
    CP_GPIO1_WORD_DIR = 0,  /* r88: GPIO1_DIR 0xf101e000, opaque latch */
    CP_GPIO1_WORD_FUNC = 1, /* r87: GPIO1_FUNC 0xf101e030, unchanged behavior */
    CP_GPIO1_WORD_INEN = 2, /* r89: GPIO1_INEN 0xf101e020, opaque latch */
};

struct cp_gpio1_func {
    uint32_t dir;  /* model reset=0; real direction and physical reset are UNKNOWN */
    uint32_t latch; /* FUNC model reset=0; physical reset and real FUNC semantics are UNKNOWN */
    uint32_t inen; /* INEN model reset=0; physical reset and real input-enable semantics are UNKNOWN */
};

/* Each word is one independent aligned 4-byte opaque latch; only core offset 0 is valid. */
int cp_gpio1_func_init(struct cp_gpio1_func *s, const char *profile);
int cp_gpio1_func_read_word(const struct cp_gpio1_func *s, unsigned word, uint32_t offset, uint32_t *out);
int cp_gpio1_func_write_word(struct cp_gpio1_func *s, unsigned word, uint32_t offset, uint32_t value);
/* r87 FUNC-only entry points retained as wrappers around CP_GPIO1_WORD_FUNC. */
int cp_gpio1_func_read(struct cp_gpio1_func *s, uint32_t offset, uint32_t *out);
int cp_gpio1_func_write(struct cp_gpio1_func *s, uint32_t offset, uint32_t value);

#endif /* CP_GPIO1_FUNC_H */
