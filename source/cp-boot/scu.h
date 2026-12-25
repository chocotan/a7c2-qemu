/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * cp_scu: bounded functional model of the CP-side SCU clock-gate and
 * soft-reset (SRST) register banks for the virtual CP boot path.
 * Profile: virtual-cp-scu-i2c-v1.
 *
 * Layout follows the public same-SoC kernel headers: regs-scu.h triple
 * (SCU_DATA +0x00 / SCU_SET +0x04 / SCU_CLR +0x08), regs-clk.h channels
 * 0..8 (groups 0x000..0x080, step 0x10) and regs-srst.h channels 0..5
 * (groups 0x300..0x350, step 0x10). Original CP USER_TSK_INIT2 additionally
 * proves CLK ch35 at 0x230: 0xb716b8/b716be write/read SET+0x234 and
 * 0xb716d4/b716da write/read CLR+0x238. Fresh r9 then proves ch32 SET+0x204
 * at 0xb716b8 with value 0xcc10; r10/r11 reach ch16 then ch21 DATA reads
 * at 0xb715f2. Fresh r14 then proves ch7 CLR+0x78 at 0xb716da after
 * writing 0x400000; ch7 reads return the existing clock[7] DATA latch.
 * Fresh r16 then proves ch0 CLR+0x08 at the same instruction after writing
 * 0x100; ch0 SET/CLR reads likewise return the existing clock[0] latch.
 * Fresh r15 and the original htp_pll0_on_cp sequence reclassify 0x100 as
 * PLL0, not CLK ch16: 0x100..0x110 are five independent PLL words.
 * Fresh r60 then stops at ch34 (group 0x220): 0xb716b8 writes SET+0x224 with 0
 * from the bits[1:0] setter b743e4 (r0 = 0; r60 had predicted b742b2), 0xb716be
 * reads it back, and the same setter writes/reads CLR+0x228 (3); the debug dump
 * b71c38 reads DATA/SET/CLR. ch34 shares the DATA/SET/CLR latch like ch35.
 * Fresh r61 then stops at SCU+0x124 = CXD900XX_PLL(9) per the public platform.h
 * PLL(ch) formula (the named words of that array, PLL4_DIVN1..5, are plain
 * divider configuration): 0xb715f6 writes 0x11 (init 0x4700fa via thunk b74486),
 * the accessor reads it back into a shadow that nothing reads, and the debug
 * dump b72864 reads it. It is plain storage: no status/LOCK bit is synthesized
 * and the PLL0..4 lock logic does not apply. Neighbours 0x11c..0x144 stay unmapped.
 * Fresh r62 crosses it (0x11 written and read back) and the ch7 bit18 SET, then
 * stops at the unmapped HTP read 0xf5410118 (b9808a/b98098), outside this model.
 * Naming note: platform.h calls 0x200/0x220/0x230 CLKSEL_PLL/_MEDIA/_SPI; this
 * model's ch32/ch34/ch35 names for them predate that reading.
 * Other clock holes and unobserved SET/CLR reads stay unmapped.
 * Earlier evidence:
 * analysis/scratch/cp-wait-20261111/scu-first-write-review/findings.json
 * (first CP write = STR 0xf1388054 = CLK ch5 SET bit 18, CLKEN_SERIAL
 * I2C0 gate; then CLR 0xf1388358 = SRST ch5 CLR bit 24 releases I2C0).
 */
#ifndef CP_SCU_H
#define CP_SCU_H

#include <stdint.h>

#define CP_SCU_PROFILE "virtual-cp-scu-i2c-v1"
#define CP_SCU_PLL_WORDS 5u
#define CP_SCU_PLL_BASE 0x100u
#define CP_SCU_PLL_LOCK (1u << 24)
#define CP_SCU_PLL_ON (1u << 27)
#define CP_SCU_PLL_PREPARE (1u << 28)
#define CP_SCU_PLL_WORD9 0x124u /* CXD900XX_PLL(9): plain configuration word */

struct cp_scu_pll {
    uint32_t control; /* writable configuration/control; LOCK is not stored */
    uint32_t pending_control;
    uint64_t generation;
    unsigned pending, locked;
};

struct cp_scu {
    uint32_t clock[9]; /* CLK ch0..8 DATA latches (groups 0x000..0x080) */
    uint32_t clock21; /* Original-CP-observed CLK ch21 (group 0x150). */
    uint32_t clock32; /* Original-CP-observed CLK ch32 (group 0x200). */
    uint32_t clock35; /* Original-CP-observed CLK ch35 (group 0x230). */
    uint32_t clock34; /* r60-observed CLK ch34 (group 0x220). */
    uint32_t clksel5; /* r86 candidate CLKSEL(5) latch at SCU+0x250; physical semantics UNKNOWN. */
    struct cp_scu_pll pll[CP_SCU_PLL_WORDS]; /* SCU+0x100..0x110 */
    uint32_t pll_word9; /* SCU+0x124: plain storage, no status bit, no lock logic */
    uint32_t dfs_request, dfs_init, dfs_trigger, dfs_target, dfs_status;
    uint32_t dfs_mode;
    unsigned dfs_initialized, dfs_prepared, dfs_latched, dfs_busy;
    uint32_t reset[6]; /* SRST ch0..5 DATA latches (groups 0x300..0x350);
                        * reset[4] is unreachable by design: the original
                        * watchdog owns SRST group 4 and this model must
                        * never shadow it. */
};

/*
 * Initialize s to the declared virtual reset: all latches zero. This is a
 * functional initial state, NOT a measured Sony physical reset value; no
 * physical reset polarity, clock tree or calibration is claimed. Rejects
 * NULL s, NULL or unknown profile (s untouched). Returns 0 on success,
 * -1 on error.
 */
int cp_scu_init(struct cp_scu *s, const char *profile);

/*
 * Read DATA for clock 0x00..0x80, ch21 0x150, ch32 0x200, ch34 0x220, ch35 0x230,
 * CLKSEL5 0x250, PLL words 0x100..0x110, or SRST 0x300..0x330/0x350. The original CP also
 * reads ch0/ch7 SET/CLR and the observed extra channels' SET/CLR; all return
 * the same DATA latch only for those observed channels. Other SET (+4) and CLR (+8)
 * registers are write-only companions: reads fail. CLKSEL5 SET/CLR reads likewise fail.
 * SRST group 4
 * (0x340/0x344/0x348) always
 * fails: the original watchdog owns that group with real semantics and
 * this model must not shadow it; 0x3a0 (WDT_MISC) likewise fails.
 * Only aligned4 accesses are valid. Returns 0 on success; on any failure
 * (-1, incl. NULL args, unknown/unaligned offsets) *out and state are
 * untouched. Reads never clear, set or acknowledge anything; there is no
 * clock-ready/ACK concept in this model.
 */
int cp_scu_read(struct cp_scu *s, uint32_t offset, uint32_t *out);

/*
 * Write a register: DATA (+0) assigns the full 32-bit value, SET (+4)
 * ORs, CLR (+8) ANDs with the complement. Same exclusions as read: SRST
 * group 4 and 0x3a0 fail; unknown and unaligned offsets fail and leave
 * state untouched. The model is pure storage: it gates no real device
 * clock and asserts no reset line (physical clock-tree/calibration is
 * unproven); downstream QEMU devices are wired at board level, not here.
 * Returns 0 on success, -1 on error.
 */
int cp_scu_write(struct cp_scu *s, uint32_t offset, uint32_t value);

/* PLL0..4 are independent words per the local UDIF platform.h PLL(ch)
 * formula. All bits except read-only LOCK retain normal latch semantics.
 * A LOCK_PENDING generation starts only when PREPARE is already set and ON
 * rises without a simultaneous configuration change. Configuration changes
 * and loss of PREPARE/ON cancel pending and clear LOCK; relocking then needs
 * a new original on sequence. A timer callback publishes LOCK only if its
 * generation and pending_control still match and both control bits remain
 * set. Returns 1 when published, 0 for a stale/inactive callback, -1 for an
 * invalid argument. No IRQ is generated. Virtual delay and reset zero are
 * functional choices; physical PLL timing/reset semantics are uncalibrated. */
int cp_scu_pll_complete(struct cp_scu *s, unsigned index, uint64_t generation);

/* CP-only virtual DFS selector at SCU+0xf48. No physical clocks or IRQs. */
int cp_scu_dfs_read(struct cp_scu *s, uint32_t offset, uint32_t *out);
int cp_scu_dfs_write(struct cp_scu *s, uint32_t offset, uint32_t value);
int cp_scu_dfs_complete(struct cp_scu *s);

#endif /* CP_SCU_H */
