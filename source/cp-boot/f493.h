/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef A7C2_CP_F493_CONFIG_H
#define A7C2_CP_F493_CONFIG_H

#include <stdbool.h>
#include <stdint.h>

/* ec/e4/e8 have independent exact 4-byte windows; all other neighbours stay unmapped. */
#define F493_CONFIG_E4_ADDRESS 0xf49300e4u
#define F493_CONFIG_E8_ADDRESS 0xf49300e8u
#define F493_CONFIG_EC_ADDRESS 0xf49300ecu
/* r83/r84/r85: bank0/bank1/bank2 only; bank3 and all other offsets remain unmapped. */
#define F493_CONFIG_BANK0_100_ADDRESS 0xf4830100u
#define F493_CONFIG_BANK0_F8_ADDRESS 0xf48300f8u
#define F493_CONFIG_BANK1_100_ADDRESS 0xf4840100u
#define F493_CONFIG_BANK1_F8_ADDRESS 0xf48400f8u
#define F493_CONFIG_BANK2_100_ADDRESS 0xf4850100u
#define F493_CONFIG_BANK2_F8_ADDRESS 0xf48500f8u
/* r106: bank0 B-channel7 high/low words, independent exact 4-byte last-write windows.
 * 0x12647a (counter+delta) and the static successor 0x10 are only candidates; no timer/compare or IRQ semantics. */
#define F493_CONFIG_BCH7_HIGH_ADDRESS 0xf483014cu
#define F493_CONFIG_BCH7_LOW_ADDRESS 0xf4830148u
/* r140: bank1 i=6 write at 0x27418a; aligned W32, write-only, same 7-byte A-class prefix. */
#define F493_CONFIG_BANK1_058_ADDRESS 0xf4840058u
/* r150: second-family bank1 i=30 write at 0x2743d8; same independent W32 write-only scope. */
#define F493_CONFIG_BANK1_0D8_ADDRESS 0xf48400d8u
/* r155: first-family bank0 i=5 write at 0x27418a; same independent W32 write-only scope. */
#define F493_CONFIG_BANK0_054_ADDRESS 0xf4830054u
#define F493_CONFIG_WINDOW_SIZE 0x4u
#define F493_CONFIG_WORD_COUNT 18u
#define F493_CONFIG_LOG_CAP 206u /* 188 legacy + 8 A3 + 2 r140 + 2 r150 + 2 r155 writes. */

enum f493_config_word {
    F493_CONFIG_WORD_EC = 0,
    F493_CONFIG_WORD_E4 = 1,
    F493_CONFIG_WORD_E8 = 2,
    F493_CONFIG_WORD_BANK0_100 = 3,
    F493_CONFIG_WORD_BANK0_F8 = 4,
    F493_CONFIG_WORD_BANK1_100 = 5,
    F493_CONFIG_WORD_BANK1_F8 = 6,
    F493_CONFIG_WORD_BANK2_100 = 7,
    F493_CONFIG_WORD_BANK2_F8 = 8,
    F493_CONFIG_WORD_BCH7_HIGH = 9,
    F493_CONFIG_WORD_BCH7_LOW = 10,
    F493_CONFIG_WORD_BANK2_A3_SELECT = 11,
    F493_CONFIG_WORD_BANK2_INPUT20_CONFIG = 12,
    F493_CONFIG_WORD_BANK0_A3_SELECT = 13,
    F493_CONFIG_WORD_BANK0_INPUT21_CONFIG = 14,
    F493_CONFIG_WORD_BANK1_058 = 15,
    F493_CONFIG_WORD_BANK1_0D8 = 16,
    F493_CONFIG_WORD_BANK0_054 = 17,
};

enum f493_config_result {
    F493_CONFIG_OK = 0,
    F493_CONFIG_ERR_ACCESS = -1,
};

struct f493_config {
    /* Explicit model reset=0 for each word; physical reset values are UNKNOWN. */
    uint32_t e4_last_write;
    uint32_t e8_last_write;
    uint32_t ec_last_write;
    /* Independent bank0/bank1/bank2 state, never shared with ordinary RAM descriptors. */
    uint32_t bank0_100_last_write;
    uint32_t bank0_f8_last_write;
    uint32_t bank1_100_last_write;
    uint32_t bank1_f8_last_write;
    uint32_t bank2_100_last_write;
    uint32_t bank2_f8_last_write;
    /* r106: independent opaque last-write storage; never timer/compare/IRQ state. */
    uint32_t bch7_high_last_write;
    uint32_t bch7_low_last_write;
    /* A-channel registration writes do not supply guest read values. */
    uint32_t bank2_a3_select;
    uint32_t bank2_input20_config;
    uint32_t bank0_a3_select;
    uint32_t bank0_input21_config;
    uint32_t bank1_058;
    uint32_t bank1_0d8;
    uint32_t bank0_054;
};

int f493_config_init(struct f493_config *s);
/* The only valid core offset is zero (each exact 4-byte window). No other side effect exists. */
int f493_config_read_word(const struct f493_config *s, unsigned word, uint32_t offset, uint32_t *out);
int f493_config_write_word(struct f493_config *s, unsigned word, uint32_t offset, uint32_t value);
/* r81 ec-only entry points retained as wrappers around WORD_EC. */
int f493_config_read(const struct f493_config *s, uint32_t offset, uint32_t *out);
int f493_config_write(struct f493_config *s, uint32_t offset, uint32_t value);

/* QEMU adapter: eleven R/W and seven write-only aligned 4-byte words, including bank0/bank1/bank2 and
 * the r106 B-channel7 high/low words. Full-width last-write storage only: no read-back comparison, DSB,
 * ACK, timer, compare, IRQ, clock, reset or DmmCfg side effect. Sub-word/unaligned/out-of-window accesses
 * are rejected. */
#endif
