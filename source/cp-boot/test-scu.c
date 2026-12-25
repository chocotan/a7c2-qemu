/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * Host self-test for cp_scu (profile virtual-cp-scu-i2c-v1).
 *
 * Build & run:
 *   cc -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined \
 *      scu.c test-scu.c -o test-scu && ./test-scu
 *
 * Covers: invalid profiles, failed init keeps state, all-zero virtual
 * reset, full 32-bit DATA writes on every mapped group, SET/CLR OR/AND~
 * semantics, ch0/ch7/ch21/ch32/ch34/ch35 shared reads, five independent PLL words,
 * the plain SCU+0x124 PLL word 9 (r61: write 0x11, read back, no status bit),
 * read-only/delayed/cancellable PLL lock, unknown/unaligned/past-
 * range offsets reject for read+write with sentinel *out and untouched
 * state, SRST group 4 (0x340/0x344/0x348) and 0x3a0 WDT_MISC rejection
 * with the watchdog-owned latch untouched, the original CP I2C0 bring-up
 * sequence (SET 0x54 bit18, then CLR 0x358 bit24), NULL args, re-init.
 */
#include "scu.h"

#include <stdint.h>
#include <stdio.h>

static int failures;
static int checks;

#define CHECK(cond) do {                                                  \
        checks++;                                                         \
        if (!(cond)) {                                                    \
            failures++;                                                   \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        }                                                                 \
    } while (0)

static void test_init_profile(void)
{
    struct cp_scu s;

    CHECK(cp_scu_init(NULL, CP_SCU_PROFILE) == -1);
    CHECK(cp_scu_init(&s, NULL) == -1);
    CHECK(cp_scu_init(&s, "") == -1);
    CHECK(cp_scu_init(&s, "virtual-cp-scu-i2c-v2") == -1);
    CHECK(cp_scu_init(&s, "virtual-cp-scu-i2c-v1x") == -1);
    CHECK(cp_scu_init(&s, "virtual-cp-scu-i2c-") == -1);
    CHECK(cp_scu_init(&s, "Virtual-cp-scu-i2c-v1") == -1);
    CHECK(cp_scu_init(&s, "virtual-gpio18-loader-state-v1") == -1);
    CHECK(cp_scu_init(&s, CP_SCU_PROFILE) == 0);
}

static void test_failed_init_keeps_state(void)
{
    struct cp_scu s;
    int i;

    CHECK(cp_scu_init(&s, CP_SCU_PROFILE) == 0);
    for (i = 0; i < 9; i++) {
        s.clock[i] = 0x10000000u + (uint32_t)i;
    }
    for (i = 0; i < 6; i++) {
        s.reset[i] = 0x20000000u + (uint32_t)i;
    }
    CHECK(cp_scu_init(&s, "nope") == -1);
    CHECK(cp_scu_init(&s, NULL) == -1);
    for (i = 0; i < 9; i++) {
        CHECK(s.clock[i] == 0x10000000u + (uint32_t)i);
    }
    for (i = 0; i < 6; i++) {
        CHECK(s.reset[i] == 0x20000000u + (uint32_t)i);
    }
}

static void test_virtual_reset_zero(void)
{
    struct cp_scu s;
    unsigned i;

    CHECK(cp_scu_init(&s, CP_SCU_PROFILE) == 0);
    /* Declared virtual reset = all zero; NOT the Sony physical reset. */
    for (i = 0; i < 9; i++) {
        CHECK(s.clock[i] == 0u);
    }
    CHECK(s.clock21 == 0u);
    CHECK(s.clock32 == 0u);
    CHECK(s.clock34 == 0u);
    CHECK(s.clock35 == 0u);
    for (i = 0; i < CP_SCU_PLL_WORDS; i++) {
        CHECK(s.pll[i].control == 0u && s.pll[i].generation == 0u);
        CHECK(!s.pll[i].pending && !s.pll[i].locked);
    }
    for (i = 0; i < 6; i++) {
        CHECK(s.reset[i] == 0u);
    }
}

/* DATA offsets of all 14 mapped groups: clock ch0..8 then SRST 0,1,2,3,5. */
static const uint32_t mapped_groups[14] = {
    0x00u, 0x10u, 0x20u, 0x30u, 0x40u, 0x50u, 0x60u, 0x70u, 0x80u,
    0x300u, 0x310u, 0x320u, 0x330u, 0x350u,
};

static void test_direct_32bit_writes_all_groups(void)
{
    struct cp_scu s;
    uint32_t v;
    size_t i;

    CHECK(cp_scu_init(&s, CP_SCU_PROFILE) == 0);
    for (i = 0; i < 14; i++) {
        uint32_t pattern = 0x10001u * ((uint32_t)i + 1u);

        CHECK(cp_scu_write(&s, mapped_groups[i], pattern) == 0);
        CHECK(cp_scu_read(&s, mapped_groups[i], &v) == 0);
        CHECK(v == pattern); /* full 32-bit retention */
        CHECK(cp_scu_write(&s, mapped_groups[i], 0xffffffffu) == 0);
        CHECK(cp_scu_read(&s, mapped_groups[i], &v) == 0);
        CHECK(v == 0xffffffffu);
        CHECK(cp_scu_write(&s, mapped_groups[i], 0xdeadbeefu) == 0);
        CHECK(cp_scu_read(&s, mapped_groups[i], &v) == 0);
        CHECK(v == 0xdeadbeefu);
    }
    /* struct-level spot check of the bank mapping */
    CHECK(s.clock[0] == 0xdeadbeefu);
    CHECK(s.clock[8] == 0xdeadbeefu);
    CHECK(s.reset[0] == 0xdeadbeefu);
    CHECK(s.reset[3] == 0xdeadbeefu);
    CHECK(s.reset[5] == 0xdeadbeefu);
    CHECK(s.reset[4] == 0u); /* watchdog-owned latch never touched */
}

static void test_set_clr_semantics(void)
{
    struct cp_scu s;
    uint32_t v;

    CHECK(cp_scu_init(&s, CP_SCU_PROFILE) == 0);
    /* SET only ORs and is idempotent */
    CHECK(cp_scu_write(&s, 0x54u, 1u << 18) == 0);
    CHECK(cp_scu_read(&s, 0x50u, &v) == 0 && v == (1u << 18));
    CHECK(cp_scu_write(&s, 0x54u, 1u << 18) == 0);
    CHECK(cp_scu_read(&s, 0x50u, &v) == 0 && v == (1u << 18));
    CHECK(cp_scu_write(&s, 0x54u, 0x10u) == 0);
    CHECK(cp_scu_read(&s, 0x50u, &v) == 0 && v == ((1u << 18) | 0x10u));
    /* CLR only ANDs ~ and preserves unrelated bits */
    CHECK(cp_scu_write(&s, 0x58u, 0x10u) == 0);
    CHECK(cp_scu_read(&s, 0x50u, &v) == 0 && v == (1u << 18));
    CHECK(cp_scu_write(&s, 0x58u, 0xffffffffu) == 0);
    CHECK(cp_scu_read(&s, 0x50u, &v) == 0 && v == 0u);
    /* full 32-bit width via SET/CLR companions */
    CHECK(cp_scu_write(&s, 0x04u, 0xffffffffu) == 0);
    CHECK(cp_scu_read(&s, 0x00u, &v) == 0 && v == 0xffffffffu);
    CHECK(cp_scu_write(&s, 0x08u, 0x0f0f0f0fu) == 0);
    CHECK(cp_scu_read(&s, 0x00u, &v) == 0 && v == 0xf0f0f0f0u);
    /* same triple on an SRST group */
    CHECK(cp_scu_write(&s, 0x310u, 0xf0000000u) == 0);
    CHECK(cp_scu_write(&s, 0x314u, 0x0000000fu) == 0);
    CHECK(cp_scu_read(&s, 0x310u, &v) == 0 && v == 0xf000000fu);
    CHECK(cp_scu_write(&s, 0x318u, 0x0000000fu) == 0);
    CHECK(cp_scu_read(&s, 0x310u, &v) == 0 && v == 0xf0000000u);
}

static void test_i2c0_evidence_sequence(void)
{
    struct cp_scu s;
    uint32_t v;

    CHECK(cp_scu_init(&s, CP_SCU_PROFILE) == 0);
    /* Original CP USER_TSK_DRV_INIT path (findings.json): SET CLK ch5
     * (CLKEN_SERIAL) bit 18 = I2C0 gate (STR 0xf1388054), then CLR SRST
     * ch5 bit 24 releases the I2C0 reset (GPL RST id 184 = ch5 bit24,
     * write 0xf1388358). Pure latch: no ready/IRQ/ACK is consumed. */
    CHECK(cp_scu_write(&s, 0x54u, 1u << 18) == 0);
    CHECK(cp_scu_read(&s, 0x50u, &v) == 0 && v == (1u << 18));
    CHECK(cp_scu_write(&s, 0x350u, 1u << 24) == 0); /* bit24 held */
    CHECK(cp_scu_read(&s, 0x350u, &v) == 0 && v == (1u << 24));
    CHECK(cp_scu_write(&s, 0x358u, 1u << 24) == 0); /* release */
    CHECK(cp_scu_read(&s, 0x350u, &v) == 0 && v == 0u);
}

static void test_clock0_original_sequence(void)
{
    struct cp_scu s;
    uint32_t v = 0xfeedfaceu;

    CHECK(cp_scu_init(&s, CP_SCU_PROFILE) == 0);
    /* Fresh r16: CLR 0x100 then read the still-zero shared DATA latch. */
    CHECK(cp_scu_write(&s, 0x08u, 0x100u) == 0);
    CHECK(cp_scu_read(&s, 0x08u, &v) == 0 && v == 0u);
    CHECK(cp_scu_write(&s, 0x00u, 0x10u) == 0);
    CHECK(cp_scu_write(&s, 0x04u, 0x20u) == 0);
    CHECK(cp_scu_read(&s, 0x04u, &v) == 0 && v == 0x30u);
    CHECK(cp_scu_write(&s, 0x08u, 0x10u) == 0);
    CHECK(cp_scu_read(&s, 0x08u, &v) == 0 && v == 0x20u);
    CHECK(cp_scu_read(&s, 0x00u, &v) == 0 && v == 0x20u);
    /* Ch1 and other unobserved companion reads remain unimplemented. */
    v = 0xfeedfaceu;
    CHECK(cp_scu_read(&s, 0x14u, &v) == -1 && v == 0xfeedfaceu);
    CHECK(cp_scu_read(&s, 0x18u, &v) == -1 && v == 0xfeedfaceu);
    CHECK(cp_scu_read(&s, 0x24u, &v) == -1 && v == 0xfeedfaceu);
    CHECK(cp_scu_read(&s, 0x28u, &v) == -1 && v == 0xfeedfaceu);
    CHECK(cp_scu_read(&s, 0x0cu, &v) == -1 && v == 0xfeedfaceu);
}

static void test_clock7_original_sequence(void)
{
    struct cp_scu s;
    uint32_t v = 0xfeedfaceu;

    CHECK(cp_scu_init(&s, CP_SCU_PROFILE) == 0);
    /* Fresh r14: CLR 0x400000 then read the still-zero shared DATA latch. */
    CHECK(cp_scu_write(&s, 0x78u, 0x400000u) == 0);
    CHECK(cp_scu_read(&s, 0x78u, &v) == 0 && v == 0u);
    CHECK(cp_scu_write(&s, 0x70u, 0x10u) == 0);
    CHECK(cp_scu_write(&s, 0x74u, 0x20u) == 0);
    CHECK(cp_scu_read(&s, 0x74u, &v) == 0 && v == 0x30u);
    CHECK(cp_scu_write(&s, 0x78u, 0x10u) == 0);
    CHECK(cp_scu_read(&s, 0x78u, &v) == 0 && v == 0x20u);
    CHECK(cp_scu_read(&s, 0x70u, &v) == 0 && v == 0x20u);
    /* Neighboring base-channel companion reads remain unimplemented. */
    v = 0xfeedfaceu;
    CHECK(cp_scu_read(&s, 0x64u, &v) == -1 && v == 0xfeedfaceu);
    CHECK(cp_scu_read(&s, 0x68u, &v) == -1 && v == 0xfeedfaceu);
    CHECK(cp_scu_read(&s, 0x84u, &v) == -1 && v == 0xfeedfaceu);
    CHECK(cp_scu_read(&s, 0x88u, &v) == -1 && v == 0xfeedfaceu);
    CHECK(cp_scu_read(&s, 0x7cu, &v) == -1 && v == 0xfeedfaceu);
}

static void test_clock35_original_sequence(void)
{
    struct cp_scu s;
    uint32_t v = 0xfeedfaceu;

    CHECK(cp_scu_init(&s, CP_SCU_PROFILE) == 0);
    /* USER_TSK_INIT2: original SET and CLR writes are both read back. */
    CHECK(cp_scu_write(&s, 0x234u, 0u) == 0);
    CHECK(cp_scu_read(&s, 0x234u, &v) == 0 && v == 0u);
    CHECK(cp_scu_write(&s, 0x238u, 0x30000u) == 0);
    CHECK(cp_scu_read(&s, 0x238u, &v) == 0 && v == 0u);
    /* SET and CLR retain independent OR/AND~ semantics on the same latch. */
    CHECK(cp_scu_write(&s, 0x230u, 0x10u) == 0);
    CHECK(cp_scu_write(&s, 0x234u, 0x20u) == 0);
    CHECK(cp_scu_read(&s, 0x234u, &v) == 0 && v == 0x30u);
    CHECK(cp_scu_write(&s, 0x238u, 0x10u) == 0);
    CHECK(cp_scu_read(&s, 0x230u, &v) == 0 && v == 0x20u);
    CHECK(cp_scu_read(&s, 0x238u, &v) == 0 && v == 0x20u);
    CHECK(cp_scu_write(&s, 0x234u, 0x08u) == 0);
    CHECK(cp_scu_read(&s, 0x238u, &v) == 0 && v == 0x28u);
    CHECK(cp_scu_write(&s, 0x238u, 0x20u) == 0);
    CHECK(cp_scu_read(&s, 0x234u, &v) == 0 && v == 0x08u);
    /* Adjacent unobserved clock groups remain unmapped (ch30, ch33, ch36). */
    CHECK(cp_scu_write(&s, 0x1e0u, 1u) == -1);
    CHECK(cp_scu_write(&s, 0x210u, 1u) == -1);
    CHECK(cp_scu_write(&s, 0x240u, 1u) == -1);
}

static void test_clock34_original_sequence(void)
{
    struct cp_scu s;
    uint32_t v = 0xfeedfaceu;

    CHECK(cp_scu_init(&s, CP_SCU_PROFILE) == 0);
    /* r60: the bit20 setter b742b2 with r0 = 0 writes SET 0 and reads it back,
     * then writes CLR 0x100000 and reads that back (b716b0/b716cc). */
    CHECK(cp_scu_write(&s, 0x224u, 0u) == 0);
    CHECK(cp_scu_read(&s, 0x224u, &v) == 0 && v == 0u);
    CHECK(cp_scu_write(&s, 0x228u, 0x100000u) == 0);
    CHECK(cp_scu_read(&s, 0x228u, &v) == 0 && v == 0u);
    /* DATA/SET/CLR share one latch with the same OR/AND~ semantics as ch35. */
    CHECK(cp_scu_write(&s, 0x220u, 0x10u) == 0);
    CHECK(cp_scu_write(&s, 0x224u, 0x20u) == 0);
    CHECK(cp_scu_read(&s, 0x224u, &v) == 0 && v == 0x30u);
    CHECK(cp_scu_write(&s, 0x228u, 0x10u) == 0);
    CHECK(cp_scu_read(&s, 0x220u, &v) == 0 && v == 0x20u);
    CHECK(cp_scu_read(&s, 0x228u, &v) == 0 && v == 0x20u);
    CHECK(cp_scu_write(&s, 0x224u, 0x100000u) == 0);
    CHECK(cp_scu_read(&s, 0x228u, &v) == 0 && v == 0x100020u);
    /* ch34 is independent from its mapped neighbour ch35. */
    CHECK(cp_scu_read(&s, 0x230u, &v) == 0 && v == 0u);
    /* Unknown sub-offset and unaligned words of ch34 still reject. */
    v = 0xfeedfaceu;
    CHECK(cp_scu_read(&s, 0x22cu, &v) == -1);
    CHECK(v == 0xfeedfaceu);
    CHECK(cp_scu_write(&s, 0x22cu, 1u) == -1);
    CHECK(cp_scu_write(&s, 0x221u, 1u) == -1);
}

static void test_clock21_original_sequence(void)
{
    struct cp_scu s;
    uint32_t v = 0xfeedfaceu;

    CHECK(cp_scu_init(&s, CP_SCU_PROFILE) == 0);
    /* Fresh r11 reached a ch21 DATA read; SET/CLR use synthetic patterns. */
    CHECK(cp_scu_read(&s, 0x150u, &v) == 0 && v == 0u);
    CHECK(cp_scu_write(&s, 0x150u, 0x55u) == 0);
    CHECK(cp_scu_write(&s, 0x154u, 0x0au) == 0);
    CHECK(cp_scu_read(&s, 0x154u, &v) == 0 && v == 0x5fu);
    CHECK(cp_scu_write(&s, 0x158u, 0x05u) == 0);
    CHECK(cp_scu_read(&s, 0x158u, &v) == 0 && v == 0x5au);
    CHECK(cp_scu_read(&s, 0x150u, &v) == 0 && v == 0x5au);
    /* Adjacent unobserved ch20/ch22 remain unmapped. */
    CHECK(cp_scu_write(&s, 0x140u, 1u) == -1);
    CHECK(cp_scu_write(&s, 0x160u, 1u) == -1);
}

static uint64_t pll_on(struct cp_scu *s, unsigned index, uint32_t config)
{
    uint32_t offset = CP_SCU_PLL_BASE + 4u * index;

    CHECK(cp_scu_write(s, offset, config) == 0);
    CHECK(cp_scu_write(s, offset, config | CP_SCU_PLL_PREPARE) == 0);
    CHECK(cp_scu_write(s, offset,
                       config | CP_SCU_PLL_PREPARE | CP_SCU_PLL_ON) == 0);
    return s->pll[index].generation;
}

static void test_pll_lock_sequence(void)
{
    struct cp_scu s;
    uint32_t v = 0xfeedfaceu;
    uint32_t config = 0x16b00u;
    uint64_t generation;

    CHECK(cp_scu_init(&s, CP_SCU_PROFILE) == 0);
    /* LOCK is status, not a guest-writable ready input. */
    CHECK(cp_scu_write(&s, 0x100u, CP_SCU_PLL_LOCK) == 0);
    CHECK(cp_scu_read(&s, 0x100u, &v) == 0 && v == 0u);
    CHECK(cp_scu_pll_complete(&s, 0, s.pll[0].generation) == 0);
    /* ON alone, and ON+PREPARE without the original two-step sequence, fail. */
    CHECK(cp_scu_write(&s, 0x100u, CP_SCU_PLL_ON) == 0);
    CHECK(cp_scu_pll_complete(&s, 0, s.pll[0].generation) == 0);
    CHECK(cp_scu_read(&s, 0x100u, &v) == 0 && v == CP_SCU_PLL_ON);
    CHECK(cp_scu_write(&s, 0x100u, CP_SCU_PLL_ON | CP_SCU_PLL_PREPARE) == 0);
    CHECK(cp_scu_pll_complete(&s, 0, s.pll[0].generation) == 0);
    CHECK(!s.pll[0].pending && !s.pll[0].locked);

    generation = pll_on(&s, 0, config);
    CHECK(s.pll[0].pending && !s.pll[0].locked);
    CHECK(cp_scu_read(&s, 0x100u, &v) == 0 && v == 0x18016b00u);
    CHECK(cp_scu_pll_complete(&s, 0, generation - 1u) == 0);
    CHECK(cp_scu_read(&s, 0x100u, &v) == 0 && v == 0x18016b00u);
    CHECK(cp_scu_pll_complete(&s, 0, generation) == 1);
    CHECK(cp_scu_read(&s, 0x100u, &v) == 0 && v == 0x19016b00u);
    /* RMW of an already-visible LOCK preserves it; the write did not create it. */
    CHECK(cp_scu_write(&s, 0x100u, 0x19016b00u) == 0);
    CHECK(cp_scu_read(&s, 0x100u, &v) == 0 && v == 0x19016b00u);
    CHECK(cp_scu_write(&s, 0x100u, config | CP_SCU_PLL_PREPARE) == 0);
    CHECK(cp_scu_read(&s, 0x100u, &v) == 0 && v == 0x10016b00u);
    CHECK(cp_scu_pll_complete(&s, 0, generation) == 0);
}

static void test_pll_pending_cancel(void)
{
    struct cp_scu s;
    uint32_t v;
    uint64_t generation;

    CHECK(cp_scu_init(&s, CP_SCU_PROFILE) == 0);
    generation = pll_on(&s, 0, 0x16b00u);
    CHECK(cp_scu_write(&s, 0x100u, 0x10016b00u) == 0);
    CHECK(!s.pll[0].pending && !s.pll[0].locked);
    CHECK(cp_scu_pll_complete(&s, 0, generation) == 0);
    CHECK(cp_scu_read(&s, 0x100u, &v) == 0 && v == 0x10016b00u);

    generation = pll_on(&s, 0, 0x16b00u);
    CHECK(s.pll[0].pending);
    CHECK(cp_scu_write(&s, 0x100u, 0x18016a00u) == 0);
    CHECK(!s.pll[0].pending && !s.pll[0].locked);
    CHECK(cp_scu_pll_complete(&s, 0, generation) == 0);
    CHECK(cp_scu_read(&s, 0x100u, &v) == 0 && v == 0x18016a00u);
    /* Reconfiguration alone does not silently manufacture a later lock. */
    CHECK(cp_scu_pll_complete(&s, 0, s.pll[0].generation) == 0);
}

static void test_pll_family_independent(void)
{
    struct cp_scu s;
    uint64_t generations[CP_SCU_PLL_WORDS];
    uint32_t v;
    unsigned i;

    CHECK(cp_scu_init(&s, CP_SCU_PROFILE) == 0);
    for (i = 0; i < CP_SCU_PLL_WORDS; i++) {
        generations[i] = pll_on(&s, i, 0x2000u + 4u * i);
        CHECK(s.pll[i].pending && !s.pll[i].locked);
    }
    CHECK(cp_scu_write(&s, 0x104u, 0x10002004u) == 0);
    CHECK(cp_scu_pll_complete(&s, 2, generations[2]) == 1);
    for (i = 0; i < CP_SCU_PLL_WORDS; i++) {
        uint32_t expected = 0x2000u + 4u * i;
        if (i != 1) expected |= CP_SCU_PLL_PREPARE | CP_SCU_PLL_ON;
        else expected |= CP_SCU_PLL_PREPARE;
        if (i == 2) expected |= CP_SCU_PLL_LOCK;
        CHECK(cp_scu_read(&s, CP_SCU_PLL_BASE + 4u * i, &v) == 0 &&
              v == expected);
    }
    CHECK(cp_scu_pll_complete(&s, 1, generations[1]) == 0);
    for (i = 0; i < CP_SCU_PLL_WORDS; i++) {
        if (i == 1 || i == 2) continue;
        CHECK(cp_scu_pll_complete(&s, i, generations[i]) == 1);
        CHECK(s.pll[i].locked && !s.pll[i].pending);
    }
    CHECK(cp_scu_pll_complete(NULL, 0, 0) == -1);
    CHECK(cp_scu_pll_complete(&s, CP_SCU_PLL_WORDS, 0) == -1);
}

static void test_pll_word9(void)
{
    struct cp_scu s;
    uint32_t v = 0xfeedfaceu;
    unsigned i;

    CHECK(cp_scu_init(&s, CP_SCU_PROFILE) == 0);
    CHECK(s.pll_word9 == 0u);
    /* r61: 0xb715f6 writes 0x11 and the accessor reads the word back; plain storage. */
    CHECK(cp_scu_write(&s, 0x124u, 0x11u) == 0);
    CHECK(cp_scu_read(&s, 0x124u, &v) == 0 && v == 0x11u);
    CHECK(cp_scu_write(&s, 0x124u, 1u) == 0);
    CHECK(cp_scu_write(&s, 0x124u, 0u) == 0);
    CHECK(cp_scu_read(&s, 0x124u, &v) == 0 && v == 0u);
    CHECK(cp_scu_write(&s, 0x124u, 0xffffffffu) == 0);
    CHECK(cp_scu_read(&s, 0x124u, &v) == 0 && v == 0xffffffffu);
    CHECK(cp_scu_write(&s, 0x124u, 0x11u) == 0);
    /* No lock/status logic: nothing changes without a write. */
    CHECK(cp_scu_read(&s, 0x124u, &v) == 0 && v == 0x11u);
    CHECK(cp_scu_read(&s, 0x124u, &v) == 0 && v == 0x11u);
    /* The PLL0..4 words and the 0x220 group are independent. */
    for (i = 0; i < CP_SCU_PLL_WORDS; i++) {
        CHECK(s.pll[i].control == 0u && !s.pll[i].pending && !s.pll[i].locked);
    }
    CHECK(s.clock34 == 0u);
    CHECK(cp_scu_read(&s, 0x100u, &v) == 0 && v == 0u);
    /* Neighbours, unaligned and unknown words stay rejected and leave the word alone. */
    CHECK(cp_scu_write(&s, 0x120u, 0x11u) == -1);
    CHECK(cp_scu_write(&s, 0x128u, 0x11u) == -1);
    CHECK(cp_scu_write(&s, 0x11cu, 0x11u) == -1);
    CHECK(cp_scu_write(&s, 0x125u, 0x11u) == -1);
    v = 0xfeedfaceu;
    CHECK(cp_scu_read(&s, 0x120u, &v) == -1 && v == 0xfeedfaceu);
    CHECK(cp_scu_read(&s, 0x128u, &v) == -1 && v == 0xfeedfaceu);
    CHECK(cp_scu_read(&s, 0x125u, &v) == -1 && v == 0xfeedfaceu);
    CHECK(cp_scu_read(&s, 0x124u, &v) == 0 && v == 0x11u);
    /* Re-init returns it to the declared all-zero virtual reset. */
    CHECK(cp_scu_init(&s, CP_SCU_PROFILE) == 0);
    CHECK(s.pll_word9 == 0u);
}

static void test_clock32_original_sequence(void)
{
    struct cp_scu s;
    uint32_t v = 0xfeedfaceu;

    CHECK(cp_scu_init(&s, CP_SCU_PROFILE) == 0);
    /* Fresh r9: SET 0xcc10 at 0xb716b8, then the shared latch is read. */
    CHECK(cp_scu_write(&s, 0x204u, 0xcc10u) == 0);
    CHECK(cp_scu_read(&s, 0x204u, &v) == 0 && v == 0xcc10u);
    CHECK(cp_scu_write(&s, 0x208u, 0x10u) == 0);
    CHECK(cp_scu_read(&s, 0x208u, &v) == 0 && v == 0xcc00u);
    CHECK(cp_scu_read(&s, 0x200u, &v) == 0 && v == 0xcc00u);
    CHECK(cp_scu_write(&s, 0x204u, 0x20u) == 0);
    CHECK(cp_scu_read(&s, 0x208u, &v) == 0 && v == 0xcc20u);
    CHECK(cp_scu_write(&s, 0x208u, 0xcc00u) == 0);
    CHECK(cp_scu_read(&s, 0x204u, &v) == 0 && v == 0x20u);
    /* Adjacent unobserved ch31/ch33 remain unmapped. */
    CHECK(cp_scu_write(&s, 0x1f0u, 1u) == -1);
    CHECK(cp_scu_write(&s, 0x210u, 1u) == -1);
}

static void test_pll3_original_sequence(void)
{
    struct cp_scu s;
    uint32_t v = 0xfeedfaceu;

    CHECK(cp_scu_init(&s, CP_SCU_PROFILE) == 0);
    /* r12 reached PLL(3) at SCU+0x10c; divider/reset remain virtual. */
    CHECK(cp_scu_read(&s, 0x10cu, &v) == 0 && v == 0u);
    CHECK(cp_scu_write(&s, 0x10cu, 0xdeadbeefu) == 0);
    CHECK(cp_scu_read(&s, 0x10cu, &v) == 0 && v == 0xdeadbeefu);
    CHECK(cp_scu_write(&s, 0x10du, 1u) == -1);
    CHECK(cp_scu_write(&s, 0x114u, 1u) == -1);
    CHECK(cp_scu_read(&s, 0x10cu, &v) == 0 && v == 0xdeadbeefu);
    CHECK(cp_scu_init(&s, CP_SCU_PROFILE) == 0);
    CHECK(cp_scu_read(&s, 0x10cu, &v) == 0 && v == 0u);
}

static void test_pll4_original_sequence(void)
{
    struct cp_scu s;
    uint32_t v = 0xfeedfaceu;

    CHECK(cp_scu_init(&s, CP_SCU_PROFILE) == 0);
    /* r13 reached PLL(4) at SCU+0x110; it must not alias PLL(3). */
    CHECK(cp_scu_read(&s, 0x110u, &v) == 0 && v == 0u);
    CHECK(cp_scu_write(&s, 0x110u, 0x2468ace0u) == 0);
    CHECK(cp_scu_read(&s, 0x110u, &v) == 0 && v == 0x2468ace0u);
    CHECK(cp_scu_read(&s, 0x10cu, &v) == 0 && v == 0u);
    CHECK(cp_scu_write(&s, 0x10cu, 0x13579bdfu) == 0);
    CHECK(cp_scu_read(&s, 0x110u, &v) == 0 && v == 0x2468ace0u);
    v = 0xfeedfaceu;
    CHECK(cp_scu_read(&s, 0x111u, &v) == -1 && v == 0xfeedfaceu);
    CHECK(cp_scu_write(&s, 0x111u, 1u) == -1);
    v = 0xfeedfaceu;
    CHECK(cp_scu_read(&s, 0x114u, &v) == -1 && v == 0xfeedfaceu);
    CHECK(cp_scu_write(&s, 0x114u, 1u) == -1);
    CHECK(cp_scu_read(&s, 0x110u, &v) == 0 && v == 0x2468ace0u);
    CHECK(cp_scu_init(&s, CP_SCU_PROFILE) == 0);
    CHECK(cp_scu_read(&s, 0x110u, &v) == 0 && v == 0u);
}

static void test_set_clr_reads_reject(void)
{
    struct cp_scu s;
    uint32_t v;
    size_t i;

    CHECK(cp_scu_init(&s, CP_SCU_PROFILE) == 0);
    for (i = 0; i < 14; i++) {
        if (mapped_groups[i] == 0x00u || mapped_groups[i] == 0x70u) {
            continue; /* observed ch0/ch7 companions are covered above */
        }
        v = 0xfeedfaceu;
        CHECK(cp_scu_read(&s, mapped_groups[i] + 4u, &v) == -1);
        CHECK(v == 0xfeedfaceu); /* *out untouched on failure */
        v = 0xfeedfaceu;
        CHECK(cp_scu_read(&s, mapped_groups[i] + 8u, &v) == -1);
        CHECK(v == 0xfeedfaceu);
    }
}

/* Offsets that must fail for BOTH reads and writes. */
static const uint32_t bad_rw[] = {
    0x01u, 0x02u, 0x03u,             /* unaligned clock ch0 */
    0x41u, 0x42u,                    /* unaligned clock ch4 */
    0x0cu, 0x1cu, 0x8cu,             /* unknown sub-offset 0xc */
    0x90u, 0x94u, 0x98u,             /* past clock ch8 */
    0x0f0u, 0x114u, 0x120u, 0x125u, 0x128u, 0x140u, 0x160u, /* adjacent clock/PLL holes; 0x124 is PLL word 9 */
    0x1f0u, 0x210u, 0x22cu, 0x240u, 0x290u, 0x2f0u,
    0x301u, 0x305u, 0x349u, 0x351u,  /* unaligned SRST */
    0x30cu, 0x34cu, 0x35cu,          /* unknown sub-offset 0xc in SRST */
    0x340u, 0x344u, 0x348u,          /* SRST ch4: original watchdog */
    0x360u, 0x368u, 0x370u,          /* past SRST ch5 */
    0x3a0u, 0x3a4u, 0x3a8u,          /* WDT_MISC (watchdog) and beyond */
    0xffffffffu,                     /* wraparound */
};

static void test_unknown_reject(void)
{
    struct cp_scu s;
    uint32_t v;
    size_t i;
    int k;

    CHECK(cp_scu_init(&s, CP_SCU_PROFILE) == 0);
    /* sentinels everywhere so rejection must leave state untouched */
    for (k = 0; k < 9; k++) {
        s.clock[k] = 0x10000000u + (uint32_t)k;
    }
    for (k = 0; k < 6; k++) {
        s.reset[k] = 0x20000000u + (uint32_t)k;
    }
    for (i = 0; i < sizeof(bad_rw) / sizeof(bad_rw[0]); i++) {
        v = 0xfeedfaceu;
        CHECK(cp_scu_read(&s, bad_rw[i], &v) == -1);
        CHECK(v == 0xfeedfaceu); /* *out untouched */
        CHECK(cp_scu_write(&s, bad_rw[i], 0xffffffffu) == -1);
    }
    for (k = 0; k < 9; k++) {
        CHECK(s.clock[k] == 0x10000000u + (uint32_t)k);
    }
    for (k = 0; k < 6; k++) {
        CHECK(s.reset[k] == 0x20000000u + (uint32_t)k);
    }
}

static void test_watchdog_group_and_wdt_misc_reject(void)
{
    struct cp_scu s;
    uint32_t v;

    CHECK(cp_scu_init(&s, CP_SCU_PROFILE) == 0);
    s.reset[4] = 0xcafebeefu; /* sentinel in the unreachable latch */
    /* SRST group 4 DATA/SET/CLR: watchdog-owned, must never map */
    v = 0xfeedfaceu;
    CHECK(cp_scu_read(&s, 0x340u, &v) == -1);
    CHECK(v == 0xfeedfaceu);
    CHECK(cp_scu_write(&s, 0x340u, 0xffffffffu) == -1);
    CHECK(cp_scu_write(&s, 0x344u, 0xffffffffu) == -1);
    CHECK(cp_scu_write(&s, 0x348u, 0xffffffffu) == -1);
    CHECK(s.reset[4] == 0xcafebeefu); /* watchdog latch untouched */
    /* 0x3a0 WDT_MISC: original watchdog peripheral, not ours */
    v = 0xfeedfaceu;
    CHECK(cp_scu_read(&s, 0x3a0u, &v) == -1);
    CHECK(v == 0xfeedfaceu);
    CHECK(cp_scu_write(&s, 0x3a0u, 0xffffffffu) == -1);
    /* neighbors still work: SRST ch3 0x330 and ch5 0x350 */
    CHECK(cp_scu_write(&s, 0x330u, 0x33u) == 0);
    CHECK(cp_scu_read(&s, 0x330u, &v) == 0 && v == 0x33u);
    CHECK(cp_scu_write(&s, 0x350u, 0x55u) == 0);
    CHECK(cp_scu_read(&s, 0x350u, &v) == 0 && v == 0x55u);
    CHECK(s.reset[4] == 0xcafebeefu);
}

static void test_null_args(void)
{
    struct cp_scu s;
    uint32_t v = 0;

    CHECK(cp_scu_init(&s, CP_SCU_PROFILE) == 0);
    CHECK(cp_scu_read(NULL, 0x00u, &v) == -1);
    CHECK(cp_scu_read(&s, 0x00u, NULL) == -1);
    CHECK(cp_scu_write(NULL, 0x00u, 0u) == -1);
    CHECK(cp_scu_write(NULL, 0x340u, 0u) == -1);
    CHECK(s.clock[0] == 0u && s.reset[5] == 0u && s.reset[4] == 0u);
}

static void test_reinit_reset(void)
{
    struct cp_scu s;
    uint32_t v;
    unsigned i;

    CHECK(cp_scu_init(&s, CP_SCU_PROFILE) == 0);
    CHECK(cp_scu_write(&s, 0x50u, 0xffffffffu) == 0);
    CHECK(cp_scu_write(&s, 0x350u, 0xffffffffu) == 0);
    s.reset[4] = 0x12345678u; /* poke the reserved latch directly */
    CHECK(cp_scu_read(&s, 0x50u, &v) == 0 && v == 0xffffffffu);
    CHECK(cp_scu_init(&s, CP_SCU_PROFILE) == 0);
    /* back to the declared all-zero virtual reset, incl. reserved ch4 */
    for (i = 0; i < 9; i++) {
        CHECK(s.clock[i] == 0u);
    }
    CHECK(s.clock21 == 0u);
    CHECK(s.clock32 == 0u);
    CHECK(s.clock34 == 0u);
    CHECK(s.clock35 == 0u);
    for (i = 0; i < CP_SCU_PLL_WORDS; i++) {
        CHECK(s.pll[i].control == 0u && s.pll[i].generation == 0u);
        CHECK(!s.pll[i].pending && !s.pll[i].locked);
    }
    for (i = 0; i < 6; i++) {
        CHECK(s.reset[i] == 0u);
    }
    CHECK(cp_scu_read(&s, 0x50u, &v) == 0 && v == 0u);
}

static void test_cp_dfs_transactions(void)
{
    struct cp_scu s;
    uint32_t v = 0xdeadbeefu;
    CHECK(cp_scu_init(&s, CP_SCU_PROFILE) == 0);
    CHECK(cp_scu_dfs_write(&s, 0, 0x101) == -1);
    CHECK(cp_scu_dfs_write(&s, 4, 0x101) == 0);
    CHECK(cp_scu_dfs_write(&s, 0, 0x101) == 0);
    CHECK(cp_scu_dfs_read(&s, 16, &v) == 0 && !(v & 0x100));
    CHECK(cp_scu_dfs_write(&s, 12, 0x106) == 0);
    CHECK(cp_scu_dfs_write(&s, 8, 1) == 0);
    CHECK(cp_scu_dfs_read(&s, 16, &v) == 0 && (v & 0x100));
    CHECK(cp_scu_dfs_write(&s, 0, 0x101) == 0);
    CHECK(cp_scu_dfs_write(&s, 12, 3) == -1);
    CHECK(cp_scu_dfs_complete(&s) == 1);
    CHECK(cp_scu_dfs_read(&s, 0, &v) == 0 && v == 0x101);
    CHECK(cp_scu_dfs_read(&s, 16, &v) == 0 && v == 6);
    CHECK(cp_scu_dfs_write(&s, 12, 3) == 0);
    CHECK(cp_scu_dfs_write(&s, 8, 1) == 0);
    CHECK(cp_scu_dfs_complete(&s) == 1);
    CHECK(cp_scu_dfs_read(&s, 0, &v) == 0 && v == 1);
    CHECK(cp_scu_dfs_read(&s, 16, &v) == 0 && v == 3);
    CHECK(cp_scu_dfs_write(&s, 0, 0x101) == 0);
    CHECK(cp_scu_dfs_write(&s, 12, 7) == -1);
    CHECK(cp_scu_dfs_write(&s, 12, 0x200) == -1);
    CHECK(cp_scu_dfs_write(&s, 8, 1) == -1);
    CHECK(cp_scu_dfs_read(&s, 3, &v) == -1);
    CHECK(cp_scu_dfs_write(&s, 20, 1) == -1);
    CHECK(cp_scu_init(&s, CP_SCU_PROFILE) == 0 && !s.dfs_initialized && !s.dfs_busy);
}

static void test_clksel5_candidate(void)
{
    struct cp_scu s;
    uint32_t v = 0x11223344;

    CHECK(cp_scu_init(&s, CP_SCU_PROFILE) == 0);
    CHECK(s.clksel5 == 0u);  /* model reset only; physical reset is unknown */
    CHECK(cp_scu_read(&s, 0x250, &v) == 0 && v == 0u);
    /* r85b actual CLR=3, followed by static SET=1 and selector6 CLR=0xc/SET=4. */
    CHECK(cp_scu_write(&s, 0x258, 3) == 0);
    CHECK(cp_scu_read(&s, 0x250, &v) == 0 && v == 0u);
    CHECK(cp_scu_write(&s, 0x254, 1) == 0);
    CHECK(cp_scu_read(&s, 0x250, &v) == 0 && v == 1u);
    CHECK(cp_scu_write(&s, 0x258, 0xc) == 0);
    CHECK(cp_scu_read(&s, 0x250, &v) == 0 && v == 1u);
    CHECK(cp_scu_write(&s, 0x254, 4) == 0);
    CHECK(cp_scu_read(&s, 0x250, &v) == 0 && v == 5u);
    /* Generic full-width storage, independent of the candidate sequence. */
    CHECK(cp_scu_write(&s, 0x250, 0xdeadbeef) == 0);
    CHECK(cp_scu_read(&s, 0x250, &v) == 0 && v == 0xdeadbeefu);
    CHECK(cp_scu_write(&s, 0x254, 0x11111111) == 0);
    CHECK(cp_scu_read(&s, 0x250, &v) == 0 && v == 0xdfbdbfffu);
    CHECK(cp_scu_write(&s, 0x258, 0x22222222) == 0);
    CHECK(cp_scu_read(&s, 0x250, &v) == 0 && v == 0xdd9d9dddu);
    CHECK(cp_scu_write(&s, 0x250, 0) == 0);
    CHECK(cp_scu_write(&s, 0x254, 0x80000001) == 0);
    CHECK(cp_scu_read(&s, 0x250, &v) == 0 && v == 0x80000001u);
    CHECK(cp_scu_write(&s, 0x258, 1) == 0);
    CHECK(cp_scu_read(&s, 0x250, &v) == 0 && v == 0x80000000u);
    /* SET/CLR reads and unknown/unaligned/sub-word accesses remain rejected. */
    v = 0x11223344;
    CHECK(cp_scu_read(&s, 0x254, &v) == -1 && v == 0x11223344u);
    CHECK(cp_scu_read(&s, 0x258, &v) == -1 && v == 0x11223344u);
    CHECK(cp_scu_read(&s, 0x25c, &v) == -1 && v == 0x11223344u);
    CHECK(cp_scu_read(&s, 0x251, &v) == -1 && v == 0x11223344u);
    CHECK(cp_scu_write(&s, 0x25c, 1) == -1);
    CHECK(cp_scu_write(&s, 0x251, 1) == -1);
    CHECK(cp_scu_read(&s, 0x260, &v) == -1 && v == 0x11223344u);
    CHECK(cp_scu_write(&s, 0x260, 1) == -1);
    /* Existing SCU groups are not aliases of the new latch. */
    s.clock34 = 0x28;
    s.clock35 = 0x28;
    CHECK(cp_scu_write(&s, 0x254, 1) == 0);
    CHECK(s.clock34 == 0x28 && s.clock35 == 0x28);
    CHECK(cp_scu_init(&s, CP_SCU_PROFILE) == 0 && s.clksel5 == 0u);
}

int main(void)
{
    test_init_profile();
    test_failed_init_keeps_state();
    test_virtual_reset_zero();
    test_direct_32bit_writes_all_groups();
    test_set_clr_semantics();
    test_i2c0_evidence_sequence();
    test_clock0_original_sequence();
    test_clock7_original_sequence();
    test_clock35_original_sequence();
    test_clock34_original_sequence();
    test_clock32_original_sequence();
    test_clock21_original_sequence();
    test_pll_lock_sequence();
    test_pll_pending_cancel();
    test_pll_family_independent();
    test_pll_word9();
    test_clksel5_candidate();
    test_pll3_original_sequence();
    test_pll4_original_sequence();
    test_set_clr_reads_reject();
    test_unknown_reject();
    test_watchdog_group_and_wdt_misc_reject();
    test_null_args();
    test_reinit_reset();
    test_cp_dfs_transactions();

    if (failures != 0) {
        fprintf(stderr, "scu self-test: %d/%d checks FAILED\n",
                failures, checks);
        return 1;
    }
    printf("scu self-test: ALL %d CHECKS PASSED\n", checks);
    return 0;
}
