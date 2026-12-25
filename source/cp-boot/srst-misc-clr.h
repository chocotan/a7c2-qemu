/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef A7C2_CP_SRST_MISC_CLR_H
#define A7C2_CP_SRST_MISC_CLR_H

#include <stdint.h>

#define SRST_MISC_CLR_ADDRESS 0xf1388368u
#define SRST_MISC_CLR_WINDOW_SIZE 0x4u
#define SRST_MISC_CLR_LOG_CAP 32u

enum srst_misc_clr_result {
    SRST_MISC_CLR_OK = 0,
    SRST_MISC_CLR_ERR_ACCESS = -1,
};

struct srst_misc_clr {
    /* Diagnostic only: never exposed as a physical reset/read-back value. */
    uint32_t diagnostic_last_write;
    uint32_t diagnostic_write_count;
};

int srst_misc_clr_init(struct srst_misc_clr *s);
/* Accept only offset zero, a full 32-bit write; no reset/ADC/clock/IRQ/DmmCfg effect. */
int srst_misc_clr_write(struct srst_misc_clr *s, uint32_t offset, uint32_t value);
/* Every guest read, including offset zero, is rejected. */
int srst_misc_clr_read(const struct srst_misc_clr *s, uint32_t offset, uint32_t *out);

#endif
