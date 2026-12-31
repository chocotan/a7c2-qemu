/* Host-only core selftest: both widths, last-write, model reset, whole 32-bit rejection without partial write,
 * window boundaries and independence. No hardware behaviour is claimed. */
#include "opaque-reg.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static int reads_ok(const struct opaque_reg *s, uint64_t offset, unsigned size, uint32_t expect)
{
    uint32_t out = 0xfeedface;

    return opaque_reg_read(s, offset, size, &out) == OPAQUE_REG_OK && out == expect;
}

/* The access is refused by accepts, write and read alike; read leaves *out untouched; state is byte-identical. */
static int rejected_unchanged(struct opaque_reg *s, uint64_t offset, unsigned size, uint32_t value)
{
    struct opaque_reg before;
    uint32_t out = 0xfeedface;
    int ok = 1;

    memcpy(&before, s, sizeof(before));
    ok &= !opaque_reg_accepts(s, offset, size);
    ok &= opaque_reg_write(s, offset, size, value) == OPAQUE_REG_ERR_ACCESS;
    ok &= opaque_reg_read(s, offset, size, &out) == OPAQUE_REG_ERR_ACCESS;
    ok &= out == 0xfeedface;
    ok &= memcmp(&before, s, sizeof(before)) == 0;
    return ok;
}

int main(void)
{
    struct opaque_reg w32, w16, other32, other16;
    uint32_t out = 0xfeedface;

    /* Init: only the two widths, model reset 0, register offset 0 (full32) or 2 (halfword). */
    assert(opaque_reg_init(NULL, OPAQUE_REG_WIDTH32) == OPAQUE_REG_ERR_ACCESS);
    assert(opaque_reg_init(&w32, 0) == OPAQUE_REG_ERR_ACCESS);
    assert(opaque_reg_init(&w32, 1) == OPAQUE_REG_ERR_ACCESS);
    assert(opaque_reg_init(&w32, 3) == OPAQUE_REG_ERR_ACCESS);
    assert(opaque_reg_init(&w32, 8) == OPAQUE_REG_ERR_ACCESS);
    assert(opaque_reg_init(&w32, OPAQUE_REG_WIDTH32) == OPAQUE_REG_OK && w32.width == OPAQUE_REG_WIDTH32);
    assert(opaque_reg_init(&w16, OPAQUE_REG_WIDTH16) == OPAQUE_REG_OK && w16.width == OPAQUE_REG_WIDTH16);
    assert(opaque_reg_offset(&w32) == 0 && opaque_reg_offset(&w16) == 2);
    assert(reads_ok(&w32, 0, 4, 0) && reads_ok(&w16, 2, 2, 0));
    assert(opaque_reg_read(NULL, 0, 4, &out) == OPAQUE_REG_ERR_ACCESS);
    assert(opaque_reg_read(&w32, 0, 4, NULL) == OPAQUE_REG_ERR_ACCESS);
    assert(opaque_reg_write(NULL, 0, 4, 1) == OPAQUE_REG_ERR_ACCESS);
    assert(!opaque_reg_accepts(NULL, 0, 4) && opaque_reg_offset(NULL) == OPAQUE_REG_WINDOW_SIZE);

    /* full32: only (offset 0, size 4). Last write wins, all 32 bits kept. */
    assert(opaque_reg_write(&w32, 0, 4, 0x12345678u) == OPAQUE_REG_OK);
    assert(reads_ok(&w32, 0, 4, 0x12345678u));
    assert(opaque_reg_write(&w32, 0, 4, 0xffffffffu) == OPAQUE_REG_OK);
    assert(reads_ok(&w32, 0, 4, 0xffffffffu));
    assert(opaque_reg_write(&w32, 0, 4, 0) == OPAQUE_REG_OK && reads_ok(&w32, 0, 4, 0));
    assert(opaque_reg_write(&w32, 0, 4, 0x87654321u) == OPAQUE_REG_OK);
    assert(opaque_reg_accepts(&w32, 0, 4));
    assert(rejected_unchanged(&w32, 0, 2, 0x1111u));       /* halfword of a full32 word */
    assert(rejected_unchanged(&w32, 2, 2, 0x1111u));
    assert(rejected_unchanged(&w32, 2, 4, 0x11111111u));   /* neighbour word above */
    assert(rejected_unchanged(&w32, 0, 1, 0x11));          /* byte */
    assert(rejected_unchanged(&w32, 1, 1, 0x11));          /* odd byte */
    assert(rejected_unchanged(&w32, 1, 2, 0x1111u));       /* odd halfword */
    assert(rejected_unchanged(&w32, 0, 8, 1));
    assert(rejected_unchanged(&w32, 4, 4, 1));
    for (uint64_t offset = 0; offset <= OPAQUE_REG_WINDOW_SIZE + 2; offset++) {
        for (unsigned size = 1; size <= 8; size++) {
            if (offset == 0 && size == 4) {
                continue;
            }
            assert(rejected_unchanged(&w32, offset, size, 0xdeadbeefu));
        }
    }
    assert(rejected_unchanged(&w32, UINT64_C(0x100000000), 4, 1));
    assert(rejected_unchanged(&w32, UINT64_MAX, 4, 1));
    assert(rejected_unchanged(&w32, UINT64_C(0xffffffff00000000), 4, 1));
    assert(reads_ok(&w32, 0, 4, 0x87654321u));

    /* halfword: only (offset 2, size 2). The original 32-bit access at the register is rejected whole. */
    assert(opaque_reg_accepts(&w16, 2, 2));
    assert(opaque_reg_write(&w16, 2, 2, 0x1234u) == OPAQUE_REG_OK && reads_ok(&w16, 2, 2, 0x1234u));
    assert(opaque_reg_write(&w16, 2, 2, 0xabcd1234u) == OPAQUE_REG_OK && reads_ok(&w16, 2, 2, 0x1234u));
    assert(opaque_reg_write(&w16, 2, 2, 0xffffu) == OPAQUE_REG_OK && reads_ok(&w16, 2, 2, 0xffffu));
    assert(rejected_unchanged(&w16, 2, 4, 0x0002beefu));   /* size 4 at the register: nothing stored */
    assert(rejected_unchanged(&w16, 2, 4, 0xffffffffu));
    assert(rejected_unchanged(&w16, 0, 4, 0x0002u));       /* size 4 at the window base */
    assert(rejected_unchanged(&w16, 2, 1, 0x5a));          /* byte at the register */
    assert(rejected_unchanged(&w16, 3, 1, 0x5a));          /* odd byte */
    assert(rejected_unchanged(&w16, 3, 2, 1));             /* odd halfword */
    assert(rejected_unchanged(&w16, 1, 2, 1));
    assert(rejected_unchanged(&w16, 0, 2, 1));             /* guard halfword below the register */
    assert(rejected_unchanged(&w16, 4, 2, 1));             /* halfword above the window (neighbour) */
    assert(rejected_unchanged(&w16, 4, 4, 1));             /* neighbour word */
    assert(rejected_unchanged(&w16, 0, 8, 1));
    assert(rejected_unchanged(&w16, 2, 8, 1));
    for (uint64_t offset = 0; offset <= OPAQUE_REG_WINDOW_SIZE + 2; offset++) {
        for (unsigned size = 1; size <= 8; size++) {
            if (offset == 2 && size == 2) {
                continue;
            }
            assert(rejected_unchanged(&w16, offset, size, 0xbeefu));
        }
    }
    assert(rejected_unchanged(&w16, UINT64_C(0x100000002), 2, 1));  /* 64-bit offsets never truncate */
    assert(rejected_unchanged(&w16, UINT64_MAX, 2, 1));
    assert(rejected_unchanged(&w16, UINT64_C(0xfffffffffffffffe), 2, 1));
    assert(reads_ok(&w16, 2, 2, 0xffffu));

    /* Model reset: last write cleared to 0, width kept; the physical reset value is never produced. */
    assert(opaque_reg_init(&w32, OPAQUE_REG_WIDTH32) == OPAQUE_REG_OK && reads_ok(&w32, 0, 4, 0));
    assert(opaque_reg_init(&w16, OPAQUE_REG_WIDTH16) == OPAQUE_REG_OK && reads_ok(&w16, 2, 2, 0));
    assert(w32.width == OPAQUE_REG_WIDTH32 && w16.width == OPAQUE_REG_WIDTH16);

    /* Independence: words of either width never share state. */
    assert(opaque_reg_init(&other32, OPAQUE_REG_WIDTH32) == OPAQUE_REG_OK);
    assert(opaque_reg_init(&other16, OPAQUE_REG_WIDTH16) == OPAQUE_REG_OK);
    assert(opaque_reg_write(&w32, 0, 4, 0x11111111u) == OPAQUE_REG_OK);
    assert(opaque_reg_write(&w16, 2, 2, 0x2222u) == OPAQUE_REG_OK);
    assert(opaque_reg_write(&other32, 0, 4, 0x33333333u) == OPAQUE_REG_OK);
    assert(opaque_reg_write(&other16, 2, 2, 0x4444u) == OPAQUE_REG_OK);
    assert(opaque_reg_init(&other32, OPAQUE_REG_WIDTH32) == OPAQUE_REG_OK);
    assert(reads_ok(&w32, 0, 4, 0x11111111u) && reads_ok(&w16, 2, 2, 0x2222u));
    assert(reads_ok(&other32, 0, 4, 0) && reads_ok(&other16, 2, 2, 0x4444u));

    /* A struct with any other width rejects everything (fail closed). */
    memset(&other16, 0, sizeof(other16));
    assert(!opaque_reg_accepts(&other16, 0, 4) && !opaque_reg_accepts(&other16, 2, 2));
    assert(opaque_reg_write(&other16, 2, 2, 1) == OPAQUE_REG_ERR_ACCESS && other16.last_write == 0);
    other16.width = 7;
    assert(!opaque_reg_accepts(&other16, 0, 4) && !opaque_reg_accepts(&other16, 0, 7) &&
           !opaque_reg_accepts(&other16, UINT64_C(0xfffffffd), 7));

    puts("ALL OPAQUE_REG CHECKS PASSED");
    return 0;
}
