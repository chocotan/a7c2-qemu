/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "htp.h"

#include <stdio.h>
#include <string.h>

static unsigned checks;
static unsigned failures;
#define CHECK(cond) do {                                                   \
    checks++;                                                              \
    if (!(cond)) {                                                         \
        failures++;                                                        \
        fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);       \
    }                                                                      \
} while (0)

static void test_original_write_read_sequence(void)
{
    static const uint32_t values5d4[] = {
        1u, 4u, 0x10u, 0x100u, 0x400u, 0x1000u, 0x4000u,
    };
    static const uint32_t values5e4[] = {1u, 4u, 0x10u, 0x40u};
    static const uint32_t valuesdd4[] = {1u, 0x10u};
    static const uint32_t valuesdd0[] = {1u};
    static const uint32_t values5d0[] = {1u};
    static const uint32_t values5e0[] = {1u};
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_REG5D4_ADDRESS == 0xf54005d4u);
    CHECK(CP_HTP_REG5E4_ADDRESS == 0xf54005e4u);
    CHECK(CP_HTP_REGDD4_ADDRESS == 0xf5400dd4u);
    CHECK(CP_HTP_REGDD0_ADDRESS == 0xf5400dd0u);
    CHECK(CP_HTP_REG5D0_ADDRESS == 0xf54005d0u);
    CHECK(CP_HTP_REG5E0_ADDRESS == 0xf54005e0u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(!s.reg5d4_initialized);
    CHECK(!s.reg5e4_initialized);
    CHECK(!s.regdd4_initialized);
    CHECK(!s.regdd0_initialized);
    CHECK(!s.reg5d0_initialized);
    CHECK(!s.reg5e0_initialized);
    CHECK(cp_htp_read(&s, CP_HTP_REG5D4_OFFSET, &value) ==
          CP_HTP_ERR_UNINITIALIZED);
    CHECK(value == 0xfeedfaceu);
    for (unsigned i = 0; i < sizeof(values5d4) / sizeof(values5d4[0]); i++) {
        CHECK(cp_htp_write(&s, CP_HTP_REG5D4_OFFSET, values5d4[i]) == CP_HTP_OK);
        CHECK(cp_htp_read(&s, CP_HTP_REG5D4_OFFSET, &value) == CP_HTP_OK);
        CHECK(value == values5d4[i]);
    }
    CHECK(cp_htp_write(&s, CP_HTP_REG5D4_OFFSET, 0xdeadbeefu) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_REG5D4_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0xdeadbeefu);
    CHECK(cp_htp_read(&s, CP_HTP_REG5E4_OFFSET, &value) ==
          CP_HTP_ERR_UNINITIALIZED);
    for (unsigned i = 0; i < sizeof(values5e4) / sizeof(values5e4[0]); i++) {
        CHECK(cp_htp_write(&s, CP_HTP_REG5E4_OFFSET, values5e4[i]) == CP_HTP_OK);
        CHECK(cp_htp_read(&s, CP_HTP_REG5E4_OFFSET, &value) == CP_HTP_OK);
        CHECK(value == values5e4[i]);
    }
    CHECK(cp_htp_write(&s, CP_HTP_REG5E4_OFFSET, 0x90abcdefu) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_REG5E4_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x90abcdefu);
    CHECK(cp_htp_read(&s, CP_HTP_REG5D4_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0xdeadbeefu);
    CHECK(cp_htp_read(&s, CP_HTP_REGDD4_OFFSET, &value) ==
          CP_HTP_ERR_UNINITIALIZED);
    for (unsigned i = 0; i < sizeof(valuesdd4) / sizeof(valuesdd4[0]); i++) {
        CHECK(cp_htp_write(&s, CP_HTP_REGDD4_OFFSET, valuesdd4[i]) == CP_HTP_OK);
        CHECK(cp_htp_read(&s, CP_HTP_REGDD4_OFFSET, &value) == CP_HTP_OK);
        CHECK(value == valuesdd4[i]);
    }
    CHECK(cp_htp_write(&s, CP_HTP_REGDD4_OFFSET, 0x13579bdfu) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_REGDD4_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x13579bdfu);
    CHECK(cp_htp_read(&s, CP_HTP_REG5E4_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x90abcdefu);
    CHECK(cp_htp_read(&s, CP_HTP_REG5D4_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0xdeadbeefu);
    CHECK(cp_htp_read(&s, CP_HTP_REGDD0_OFFSET, &value) ==
          CP_HTP_ERR_UNINITIALIZED);
    for (unsigned i = 0; i < sizeof(valuesdd0) / sizeof(valuesdd0[0]); i++) {
        CHECK(cp_htp_write(&s, CP_HTP_REGDD0_OFFSET, valuesdd0[i]) == CP_HTP_OK);
        CHECK(cp_htp_read(&s, CP_HTP_REGDD0_OFFSET, &value) == CP_HTP_OK);
        CHECK(value == valuesdd0[i]);
    }
    CHECK(cp_htp_write(&s, CP_HTP_REGDD0_OFFSET, 0x2468ace0u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_REGDD0_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x2468ace0u);
    CHECK(cp_htp_read(&s, CP_HTP_REGDD4_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x13579bdfu);
    CHECK(cp_htp_read(&s, CP_HTP_REG5E4_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x90abcdefu);
    CHECK(cp_htp_read(&s, CP_HTP_REG5D4_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0xdeadbeefu);
    CHECK(cp_htp_read(&s, CP_HTP_REG5D0_OFFSET, &value) ==
          CP_HTP_ERR_UNINITIALIZED);
    for (unsigned i = 0; i < sizeof(values5d0) / sizeof(values5d0[0]); i++) {
        CHECK(cp_htp_write(&s, CP_HTP_REG5D0_OFFSET, values5d0[i]) == CP_HTP_OK);
        CHECK(cp_htp_read(&s, CP_HTP_REG5D0_OFFSET, &value) == CP_HTP_OK);
        CHECK(value == values5d0[i]);
    }
    CHECK(cp_htp_write(&s, CP_HTP_REG5D0_OFFSET, 0x0f0f0f0fu) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_REG5D0_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x0f0f0f0fu);
    CHECK(cp_htp_read(&s, CP_HTP_REGDD0_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x2468ace0u);
    CHECK(cp_htp_read(&s, CP_HTP_REGDD4_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x13579bdfu);
    CHECK(cp_htp_read(&s, CP_HTP_REG5E4_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x90abcdefu);
    CHECK(cp_htp_read(&s, CP_HTP_REG5D4_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0xdeadbeefu);
    CHECK(cp_htp_read(&s, CP_HTP_REG5E0_OFFSET, &value) ==
          CP_HTP_ERR_UNINITIALIZED);
    for (unsigned i = 0; i < sizeof(values5e0) / sizeof(values5e0[0]); i++) {
        CHECK(cp_htp_write(&s, CP_HTP_REG5E0_OFFSET, values5e0[i]) == CP_HTP_OK);
        CHECK(cp_htp_read(&s, CP_HTP_REG5E0_OFFSET, &value) == CP_HTP_OK);
        CHECK(value == values5e0[i]);
    }
    CHECK(cp_htp_write(&s, CP_HTP_REG5E0_OFFSET, 0x33cc55aau) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_REG5E0_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x33cc55aau);
    CHECK(cp_htp_read(&s, CP_HTP_REG5D0_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x0f0f0f0fu);
    CHECK(cp_htp_read(&s, CP_HTP_REGDD0_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x2468ace0u);
    CHECK(cp_htp_read(&s, CP_HTP_REGDD4_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x13579bdfu);
    CHECK(cp_htp_read(&s, CP_HTP_REG5E4_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x90abcdefu);
    CHECK(cp_htp_read(&s, CP_HTP_REG5D4_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0xdeadbeefu);
}

static void test_unknown_boundaries_and_reset(void)
{
    static const uint32_t bad[] = {
        /* r134 maps core keys 0 (0xf54005c0) and 0x800 (0xf5400dc0); r135 maps core key 0x30
         * (0xf54005f0, TBH selector 105); all three were removed from the rejection list. */
        1u, 3u, 5u, 8u, 0xcu, 0x11u, 0x18u, 0x1cu, 0x21u,
        0x25u, 0x28u, 0x2cu,
        0x80cu, 0x811u, 0x818u, 0x81cu, 0x820u, 0xffffffffu,
    };
    struct cp_htp s, before;
    uint32_t value = 0xfeedfaceu;

    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_REG5D4_OFFSET, 0x12345678u) == CP_HTP_OK);
    memcpy(&before, &s, sizeof(s));
    for (unsigned i = 0; i < sizeof(bad) / sizeof(bad[0]); i++) {
        CHECK(cp_htp_read(&s, bad[i], &value) == CP_HTP_ERR_ACCESS);
        CHECK(value == 0xfeedfaceu);
        CHECK(cp_htp_write(&s, bad[i], 0xffffffffu) == CP_HTP_ERR_ACCESS);
        CHECK(memcmp(&s, &before, sizeof(s)) == 0);
    }
    CHECK(cp_htp_init(NULL) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(NULL, CP_HTP_REG5D4_OFFSET, &value) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_REG5D4_OFFSET, NULL) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(NULL, CP_HTP_REG5D4_OFFSET, 1u) == CP_HTP_ERR_ACCESS);
    CHECK(memcmp(&s, &before, sizeof(s)) == 0);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(!s.reg5d4_initialized);
    CHECK(!s.reg5e4_initialized);
    CHECK(!s.regdd4_initialized);
    CHECK(!s.regdd0_initialized);
    CHECK(!s.reg5d0_initialized);
    CHECK(!s.reg5e0_initialized);
    CHECK(cp_htp_read(&s, CP_HTP_REG5D4_OFFSET, &value) ==
          CP_HTP_ERR_UNINITIALIZED);
    CHECK(cp_htp_read(&s, CP_HTP_REG5E4_OFFSET, &value) ==
          CP_HTP_ERR_UNINITIALIZED);
    CHECK(cp_htp_read(&s, CP_HTP_REGDD4_OFFSET, &value) ==
          CP_HTP_ERR_UNINITIALIZED);
    CHECK(cp_htp_read(&s, CP_HTP_REGDD0_OFFSET, &value) ==
          CP_HTP_ERR_UNINITIALIZED);
    CHECK(cp_htp_read(&s, CP_HTP_REG5D0_OFFSET, &value) ==
          CP_HTP_ERR_UNINITIALIZED);
    CHECK(cp_htp_read(&s, CP_HTP_REG5E0_OFFSET, &value) ==
          CP_HTP_ERR_UNINITIALIZED);
    CHECK(value == 0xfeedfaceu);
}

static void test_frcrtg2_rmw(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_REG8038_ADDRESS == 0xf5408038u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_REG8038_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_REG8038_OFFSET,
                       value | CP_HTP_FRCRTG2_SEL_MASK) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_REG8038_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == CP_HTP_FRCRTG2_SEL_MASK);
    CHECK(cp_htp_write(&s, CP_HTP_REG8038_OFFSET,
                       CP_HTP_FRCRTG2_SEL_MASK | 1u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_REG8038_OFFSET, 0xdeadbeefu) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_REG8038_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == CP_HTP_FRCRTG2_SEL_MASK);
    /* r66: the lower word is opaque 0x8034 config and is accepted; 0x803c stays unmapped. */
    CHECK(cp_htp_read(&s, CP_HTP_REG8038_OFFSET - 4u, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_REG8038_OFFSET + 4u, &value) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_REG8038_OFFSET - 4u, 0u) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_REG8038_OFFSET + 4u, 0u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_REG8038_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == CP_HTP_FRCRTG2_SEL_MASK);
    CHECK(cp_htp_write(&s, CP_HTP_REG8038_OFFSET,
                       value & ~CP_HTP_FRCRTG2_SEL_MASK) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_REG8038_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_REG8038_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
}

static void test_mtg_sel_rmw(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_MTG_SEL_ADDRESS == 0xf5411000u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    for (uint32_t mode = 0; mode <= CP_HTP_MTG_SEL_MASK; mode++) {
        CHECK(cp_htp_write(&s, CP_HTP_MTG_SEL_OFFSET, mode) == CP_HTP_OK);
        CHECK(cp_htp_read(&s, CP_HTP_MTG_SEL_OFFSET, &value) == CP_HTP_OK);
        CHECK(value == mode);
    }
    CHECK(value == CP_HTP_MTG_SEL_MASK);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SEL_OFFSET, 4u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SEL_OFFSET, 0xffffffffu) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == CP_HTP_MTG_SEL_MASK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SEL_OFFSET - 4u, &value) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SEL_OFFSET + 4u, &value) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SEL_OFFSET - 4u, 0u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SEL_OFFSET + 4u, 0u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == CP_HTP_MTG_SEL_MASK);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
}

static void test_mtg_sel_periods(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_MTG_SEL_HD_PERIOD_ADDRESS == 0xf5411010u);
    CHECK(CP_HTP_MTG_SEL_24_PERIOD_ADDRESS == 0xf5411014u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SEL_OFFSET, 2u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SEL_HD_PERIOD_OFFSET, &value) ==
          CP_HTP_ERR_UNINITIALIZED);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SEL_HD_PERIOD_OFFSET, 0x1b7e47u) ==
          CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SEL_HD_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x1b7e47u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SEL_HD_PERIOD_OFFSET, 0xa5c35a7eu) ==
          CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SEL_HD_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0xa5c35a7eu);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SEL_HD_PERIOD_OFFSET - 4u, &value) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SEL_24_PERIOD_OFFSET, &value) ==
          CP_HTP_ERR_UNINITIALIZED);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SEL_HD_PERIOD_OFFSET - 4u, 0u) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SEL_24_PERIOD_OFFSET, 0x225dd9u) ==
          CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SEL_24_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x225dd9u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SEL_24_PERIOD_OFFSET, 0x5aa5c33cu) ==
          CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SEL_24_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x5aa5c33cu);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SEL_24_PERIOD_OFFSET + 4u, &value) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SEL_24_PERIOD_OFFSET + 4u, 0u) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SEL_24_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x5aa5c33cu);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SEL_HD_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0xa5c35a7eu);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 2u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SEL_HD_PERIOD_OFFSET, &value) ==
          CP_HTP_ERR_UNINITIALIZED);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SEL_24_PERIOD_OFFSET, &value) ==
          CP_HTP_ERR_UNINITIALIZED);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
}

static void test_mtg_ref_det_rmw(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_MTG_REF_DET_ADDRESS == 0xf5410004u);
    CHECK(CP_HTP_MTG_REF_HD_ADDRESS == 0xf5410008u);
    CHECK(CP_HTP_MTG_REF_24_ADDRESS == 0xf541000cu);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_REF_DET_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    value = (value & ~0x3u) | 1u;
    CHECK(cp_htp_write(&s, CP_HTP_MTG_REF_DET_OFFSET, value) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_REF_DET_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 1u);
    value = (value & ~(0x3u << 8)) | (2u << 8);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_REF_DET_OFFSET, value) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_REF_DET_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x201u);
    value = (value & ~(0x3u << 16)) | (1u << 16);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_REF_DET_OFFSET, value) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_REF_DET_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x10201u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_REF_DET_OFFSET, value | 0x10u) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_REF_DET_OFFSET, 0xffffffffu) ==
          CP_HTP_ERR_ACCESS);
    /* r69: 0xfa40 below REF_DET is the 0xf5410000 strobe word (tested in test_r69_vfc). */
    CHECK(cp_htp_read(&s, CP_HTP_MTG_REF_DET_OFFSET + 0xcu, &value) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_REF_HD_OFFSET, &value) ==
          CP_HTP_ERR_UNINITIALIZED);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_REF_DET_OFFSET + 0xcu, 0u) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_REF_HD_OFFSET, 0x1b7e47u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_REF_HD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x1b7e47u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_REF_HD_OFFSET, 0xc35aa55cu) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_REF_HD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0xc35aa55cu);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_REF_24_OFFSET, &value) ==
          CP_HTP_ERR_UNINITIALIZED);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_REF_24_OFFSET, 0x225dd9u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_REF_24_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x225dd9u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_REF_24_OFFSET, 0x3cc55aa3u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_REF_24_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x3cc55aa3u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_REF_24_OFFSET + 4u, &value) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_REF_24_OFFSET + 4u, 0u) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_REF_24_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x3cc55aa3u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_REF_HD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0xc35aa55cu);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_REF_DET_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x10201u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_REF_DET_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_REF_HD_OFFSET, &value) ==
          CP_HTP_ERR_UNINITIALIZED);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_REF_24_OFFSET, &value) ==
          CP_HTP_ERR_UNINITIALIZED);
}

static void test_mtg_cdc_recv_sel_rmw(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_MTG_CDC_RECV_SEL_ADDRESS == 0xf5410210u);
    CHECK(CP_HTP_MTG_CDC_RECV_OFST_ADDRESS == 0xf5410214u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_RECV_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    value = (value & ~0xfu) | 1u;
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_RECV_SEL_OFFSET, value) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_RECV_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 1u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_RECV_SEL_OFFSET, 0xfu) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_RECV_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0xfu);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_RECV_SEL_OFFSET, 0x11u) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_RECV_SEL_OFFSET, 0xffffffffu) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_RECV_SEL_OFFSET - 4u, &value) ==
          CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_RECV_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_RECV_OFST_OFFSET, 0u) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_RECV_OFST_OFFSET, 0x003fffffu) ==
          CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_RECV_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x003fffffu);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_RECV_OFST_OFFSET, 0x803fffffu) ==
          CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_RECV_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x803fffffu);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_RECV_OFST_OFFSET, 0x80400000u) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_RECV_OFST_OFFSET + 4u, &value) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_RECV_SEL_OFFSET - 4u, 0u) ==
          CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_RECV_OFST_OFFSET + 4u, 0u) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_RECV_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0xfu);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_RECV_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x803fffffu);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_RECV_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_RECV_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
}

static void test_mtg_syn_recv_period_rmw(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_MTG_SYN_RECV_PERIOD_ADDRESS == 0xf5410a30u);
    CHECK(CP_HTP_MTG_SYN_RECV_WINDOW_ADDRESS == 0xf5410a34u);
    CHECK(CP_HTP_MTG_SYN_RECV_HSMODE_ADDRESS == 0xf5410a38u);
    CHECK(CP_HTP_MTG_SYN_RECV_HSPERIOD_ADDRESS == 0xf5410a3cu);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_RECV_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    value = (value & ~0x003fffffu) | 0x000dbf23u;
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_RECV_PERIOD_OFFSET, value) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_RECV_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x000dbf23u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_RECV_PERIOD_OFFSET, 0x003fffffu) ==
          CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_RECV_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x003fffffu);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_RECV_PERIOD_OFFSET, 0x803fffffu) ==
          CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_RECV_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x803fffffu);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_RECV_PERIOD_OFFSET, 0x003fffffu) ==
          CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_RECV_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x003fffffu);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_RECV_PERIOD_OFFSET, 0x00400000u) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_RECV_PERIOD_OFFSET, 0xffffffffu) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_RECV_PERIOD_OFFSET - 4u, &value) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_RECV_WINDOW_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    value = (value & ~0x003fffffu) | 2u;
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_RECV_WINDOW_OFFSET, value) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_RECV_WINDOW_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 2u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_RECV_WINDOW_OFFSET, 0x003fffffu) ==
          CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_RECV_WINDOW_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x003fffffu);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_RECV_WINDOW_OFFSET, 0x00400000u) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_RECV_HSMODE_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_RECV_HSMODE_OFFSET, 0u) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_RECV_HSMODE_OFFSET, 0x3fu) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_RECV_HSMODE_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x3fu);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_RECV_HSMODE_OFFSET, 0x003f003fu) ==
          CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_RECV_HSMODE_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x003f003fu);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_RECV_HSMODE_OFFSET, 0x40u) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_RECV_HSPERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    value = (value & ~0x003fffffu) | 0x000dbf23u;
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_RECV_HSPERIOD_OFFSET, value) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_RECV_HSPERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x000dbf23u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_RECV_HSPERIOD_OFFSET, 0x003fffffu) ==
          CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_RECV_HSPERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x003fffffu);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_RECV_HSPERIOD_OFFSET, 0x00400000u) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_RECV_HSPERIOD_OFFSET + 4u, &value) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_RECV_PERIOD_OFFSET - 4u, 0u) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_RECV_HSPERIOD_OFFSET + 4u, 0u) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_RECV_WINDOW_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x003fffffu);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_RECV_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x003fffffu);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_RECV_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_RECV_WINDOW_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_RECV_HSMODE_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_RECV_HSPERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
}

static void test_mtg_syn_finv_async_rmw(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_MTG_SYN_FINV_1_ADDRESS == 0xf5410808u);
    CHECK(CP_HTP_MTG_SYN_ASYNC_0_ADDRESS == 0xf541080cu);
    CHECK(CP_HTP_MTG_SYN_ASYNC_1_ADDRESS == 0xf5410810u);
    CHECK(CP_HTP_MTG_SYN_ASYNC_2_ADDRESS == 0xf5410814u);
    CHECK(CP_HTP_MTG_SYN_DMYVBB0_PERIOD_ADDRESS == 0xf5410900u);
    CHECK(CP_HTP_MTG_SYN_DMYVBB0_WINDOW_ADDRESS == 0xf5410904u);
    CHECK(CP_HTP_MTG_SYN_DMYVBB0_HSMODE_ADDRESS == 0xf5410908u);
    CHECK(CP_HTP_MTG_SYN_DMYVBB0_HSPERIOD_ADDRESS == 0xf541090cu);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_FINV_1_OFFSET - 4u, &value) ==
          CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_FINV_1_OFFSET - 4u, 0u) ==
          CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_FINV_1_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_FINV_1_OFFSET, 0u) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_FINV_1_OFFSET, 0x00100000u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_FINV_1_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x00100000u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_FINV_1_OFFSET, 0u) == CP_HTP_OK);
    /* bit2 is outside the narrowed r63 mask (bit20 only for FINV_1). */
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_FINV_1_OFFSET, 4u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_FINV_1_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);

    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_ASYNC_0_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ASYNC_0_OFFSET, 0u) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ASYNC_0_OFFSET, 0x01000000u) ==
          CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_ASYNC_0_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x01000000u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ASYNC_0_OFFSET, 0u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_ASYNC_0_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ASYNC_0_OFFSET, 1u) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ASYNC_0_OFFSET, 0x00100000u) ==
          CP_HTP_ERR_ACCESS);

    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_ASYNC_1_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ASYNC_1_OFFSET, 0u) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ASYNC_1_OFFSET, 0x00100000u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_ASYNC_1_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x00100000u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ASYNC_1_OFFSET, 0u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_ASYNC_1_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ASYNC_1_OFFSET, 4u) == CP_HTP_ERR_ACCESS);

    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_ASYNC_2_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    value = (value & ~0x01000000u) | 0u;
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ASYNC_2_OFFSET, value) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_ASYNC_2_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ASYNC_2_OFFSET, 0x01000000u) ==
          CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_ASYNC_2_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x01000000u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ASYNC_2_OFFSET, 0u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_ASYNC_2_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ASYNC_2_OFFSET, 0x00100000u) ==
          CP_HTP_ERR_ACCESS);
    /* r67: 0x818 is accepted for the zero-valued VPH_PNL bit0 path. */
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_ASYNC_2_OFFSET + 4u, &value) ==
          CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ASYNC_2_OFFSET + 4u, 0u) ==
          CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_FINV_1_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_ASYNC_0_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_ASYNC_1_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_ASYNC_2_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);

    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_DMYVBB0_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    value = (value & ~0x03ffffffu) | 0x000dbf23u;
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_DMYVBB0_PERIOD_OFFSET, value) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_DMYVBB0_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x000dbf23u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_DMYVBB0_PERIOD_OFFSET, 0x800dbf23u) ==
          CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_DMYVBB0_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x800dbf23u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_DMYVBB0_PERIOD_OFFSET, 0x83ffffffu) ==
          CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_DMYVBB0_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x83ffffffu);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_DMYVBB0_PERIOD_OFFSET, 0x03ffffffu) ==
          CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_DMYVBB0_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x03ffffffu);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_DMYVBB0_PERIOD_OFFSET, 0x04000000u) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_DMYVBB0_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x03ffffffu);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_DMYVBB0_PERIOD_OFFSET - 4u, &value) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_DMYVBB0_PERIOD_OFFSET - 4u, 0u) ==
          CP_HTP_ERR_ACCESS);

    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_DMYVBB0_WINDOW_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    value = (value & ~0x03ffffffu) | 2u;
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_DMYVBB0_WINDOW_OFFSET, value) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_DMYVBB0_WINDOW_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 2u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_DMYVBB0_WINDOW_OFFSET, 0x03ffffffu) ==
          CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_DMYVBB0_WINDOW_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x03ffffffu);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_DMYVBB0_WINDOW_OFFSET, 0x04000000u) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_DMYVBB0_WINDOW_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x03ffffffu);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_DMYVBB0_HSMODE_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    value = (value & ~0x003f003fu) | 0u;
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_DMYVBB0_HSMODE_OFFSET, value) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_DMYVBB0_HSMODE_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_DMYVBB0_HSMODE_OFFSET, 0x3fu) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_DMYVBB0_HSMODE_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x3fu);
    value = (value & ~0x003f0000u) | 0x003f0000u;
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_DMYVBB0_HSMODE_OFFSET, value) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_DMYVBB0_HSMODE_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x003f003fu);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_DMYVBB0_HSMODE_OFFSET, 0x00400040u) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_DMYVBB0_HSMODE_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x003f003fu);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_DMYVBB0_HSPERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    value = (value & ~0x03ffffffu) | 0x000dbf23u;
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_DMYVBB0_HSPERIOD_OFFSET, value) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_DMYVBB0_HSPERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x000dbf23u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_DMYVBB0_HSPERIOD_OFFSET, 0x03ffffffu) ==
          CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_DMYVBB0_HSPERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x03ffffffu);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_DMYVBB0_HSPERIOD_OFFSET, 0x04000000u) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_DMYVBB0_HSPERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x03ffffffu);
    /* r67: the next word is DMYVBB1_PERIOD and is accepted. */
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_DMYVBB0_HSPERIOD_OFFSET + 4u, &value) ==
          CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_DMYVBB0_HSPERIOD_OFFSET + 4u, 0u) ==
          CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_DMYVBB0_HSMODE_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x003f003fu);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_DMYVBB0_WINDOW_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x03ffffffu);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_DMYVBB0_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x03ffffffu);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_FINV_1_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_ASYNC_0_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_ASYNC_1_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_ASYNC_2_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_FINV_1_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_ASYNC_0_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_ASYNC_1_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_ASYNC_2_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_DMYVBB0_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_DMYVBB0_WINDOW_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_DMYVBB0_HSMODE_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_DMYVBB0_HSPERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
}

static void test_mtg_cdc_abb_sel_rmw(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_MTG_CDC_ABB_SEL_ADDRESS == 0xf5410200u);
    CHECK(CP_HTP_MTG_CDC_ABB_OFST_ADDRESS == 0xf5410204u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_ABB_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    value = (value & ~0xfu) | 1u;
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_ABB_SEL_OFFSET, value) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_ABB_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 1u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_ABB_SEL_OFFSET, 0xfu) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_ABB_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0xfu);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_ABB_SEL_OFFSET, 0x11u) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_ABB_SEL_OFFSET, 0xffffffffu) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_ABB_SEL_OFFSET - 4u, &value) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_ABB_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_ABB_OFST_OFFSET, 0u) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_ABB_OFST_OFFSET, 0x003fffffu) ==
          CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_ABB_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x003fffffu);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_ABB_OFST_OFFSET, 0x803fffffu) ==
          CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_ABB_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x803fffffu);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_ABB_OFST_OFFSET, 0x80400000u) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_AUD_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_ABB_SEL_OFFSET - 4u, 0u) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_AUD_SEL_OFFSET, 0u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_ABB_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0xfu);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_ABB_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x803fffffu);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_ABB_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_ABB_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
}

static void test_mtg_cdc_aud_sel_rmw(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_MTG_CDC_AUD_SEL_ADDRESS == 0xf5410208u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_AUD_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    value = (value & ~0xfu) | 0u;
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_AUD_SEL_OFFSET, value) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_AUD_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_AUD_SEL_OFFSET, 0xfu) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_AUD_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0xfu);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_AUD_SEL_OFFSET, 0x11u) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_AUD_SEL_OFFSET, 0x00010000u) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_AUD_SEL_OFFSET, 0xffffffffu) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_AUD_SEL_OFFSET + 4u, &value) ==
          CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_AUD_SEL_OFFSET + 4u, 0u) ==
          CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_AUD_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0xfu);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_ABB_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_ABB_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_AUD_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
}

static void test_mtg_cdc_aud_ofst_rmw(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_MTG_CDC_AUD_OFST_ADDRESS == 0xf541020cu);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_AUD_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    value = (value & ~0x803fffffu) | 0u;
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_AUD_OFST_OFFSET, value) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_AUD_OFST_OFFSET, 0x003fffffu) ==
          CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_AUD_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x003fffffu);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_AUD_OFST_OFFSET, 0x803fffffu) ==
          CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_AUD_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x803fffffu);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_AUD_OFST_OFFSET, 0x003fffffu) ==
          CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_AUD_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x003fffffu);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_AUD_OFST_OFFSET, 0x80400000u) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_AUD_OFST_OFFSET, 0x00400000u) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_AUD_SEL_OFFSET, 0xfu) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_RECV_SEL_OFFSET, 0xfu) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_AUD_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x003fffffu);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_AUD_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0xfu);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_RECV_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0xfu);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_AUD_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
}

static void test_mtg_syn_aud_group_rmw(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_MTG_SYN_FINV_0_ADDRESS == 0xf5410804u);
    CHECK(CP_HTP_MTG_SYN_AUD_PERIOD_ADDRESS == 0xf5410a20u);
    CHECK(CP_HTP_MTG_SYN_AUD_WINDOW_ADDRESS == 0xf5410a24u);
    CHECK(CP_HTP_MTG_SYN_AUD_HALFPERIOD_ADDRESS == 0xf5410a28u);
    CHECK(CP_HTP_MTG_SYN_FINV_0_WINDOW_SIZE == 4u);
    CHECK(CP_HTP_MTG_SYN_AUD_WINDOW_WINDOW_SIZE == 8u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    /* b9e62e entry 0: FINV_0.bit28 <- 0, AUD_PERIOD <- 0x1b7e47,
     * AUD_WINDOW <- 2 and AUD_HALFPERIOD <- 0. */
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_FINV_0_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    value = (value & ~CP_HTP_MTG_SYN_FINV_0_MASK) | 0u;
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_FINV_0_OFFSET, value) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_FINV_0_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_FINV_0_OFFSET, 0x10000000u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_FINV_0_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x10000000u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_FINV_0_OFFSET, 0u) == CP_HTP_OK);
    /* r67b: VPH_PNL writes FINV_0 bit8 as zero (fresh raw #621-622), so bit8 stays
     * rejected together with bit0 and leaves the word unchanged. */
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_FINV_0_OFFSET, 0x1u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_FINV_0_OFFSET, 0x100u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_FINV_0_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_FINV_0_OFFSET, 0u) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_FINV_0_OFFSET, 0x20000000u) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_FINV_0_OFFSET, 0x80000000u) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_FINV_0_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_AUD_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_AUD_PERIOD_OFFSET, 0x1b7e47u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_AUD_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x1b7e47u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_AUD_PERIOD_OFFSET, 0x225dd9u) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_AUD_PERIOD_OFFSET, 0x003fffffu) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_AUD_PERIOD_OFFSET, 0x00400000u) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_AUD_PERIOD_OFFSET, 0x803fffffu) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_AUD_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x003fffffu);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_AUD_WINDOW_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_AUD_WINDOW_OFFSET, 2u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_AUD_WINDOW_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 2u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_AUD_WINDOW_OFFSET, 0x003fffffu) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_AUD_WINDOW_OFFSET, 0x00400000u) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_AUD_HALFPERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_AUD_HALFPERIOD_OFFSET, 0u) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_AUD_HALFPERIOD_OFFSET, 0x003fffffu) ==
          CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_AUD_HALFPERIOD_OFFSET, 0x80000000u) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_AUD_HALFPERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x003fffffu);
    /* Each word keeps its own state; the words outside the closed set stay rejected. */
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_FINV_0_OFFSET - 4u, &value) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_FINV_0_OFFSET - 4u, 0u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_FINV_1_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_ABB_WINDOW_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_RECV_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_AUD_HALFPERIOD_OFFSET + 4u, &value) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_FINV_0_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_AUD_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_AUD_WINDOW_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_AUD_HALFPERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
}

static void test_mtg_cdc_dmyvbb3_group_rmw(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_MTG_CDC_DMYVBB3_SEL_ADDRESS == 0xf5410180u);
    CHECK(CP_HTP_MTG_CDC_DMYVBB3_OFST_ADDRESS == 0xf5410184u);
    CHECK(CP_HTP_MTG_CDC_DMYVBB3_SEL_WINDOW_SIZE == 8u);
    CHECK(CP_HTP_MTG_SYN_DMYVBB3_PERIOD_ADDRESS == 0xf5410930u);
    CHECK(CP_HTP_MTG_SYN_DMYVBB3_WINDOW_ADDRESS == 0xf5410934u);
    CHECK(CP_HTP_MTG_SYN_DMYVBB3_HSMODE_ADDRESS == 0xf5410938u);
    CHECK(CP_HTP_MTG_SYN_DMYVBB3_HSPERIOD_ADDRESS == 0xf541093cu);
    CHECK(CP_HTP_MTG_SYN_DMYVBB3_PERIOD_WINDOW_SIZE == 16u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    /* b98ed2 entry 0: SEL <- 1, OFST <- 0, bit31 <- 0. */
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_DMYVBB3_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    value = (value & ~CP_HTP_MTG_CDC_DMYVBB3_SEL_MASK) | 1u;
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_DMYVBB3_SEL_OFFSET, value) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_DMYVBB3_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 1u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_DMYVBB3_SEL_OFFSET, 0xfu) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_DMYVBB3_SEL_OFFSET, 0x11u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_DMYVBB3_SEL_OFFSET, 0x00010000u) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_DMYVBB3_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_DMYVBB3_OFST_OFFSET, 0u) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_DMYVBB3_OFST_OFFSET, 0x03ffffffu) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_DMYVBB3_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x03ffffffu);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_DMYVBB3_OFST_OFFSET, 0x83ffffffu) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_DMYVBB3_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x83ffffffu);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_DMYVBB3_OFST_OFFSET, 0x84000000u) ==
          CP_HTP_ERR_ACCESS);
    /* b9cfaa/b9d04e entry 0 and b9cf4a: PERIOD <- 0xdbf23 then bit31 <- 1,
     * WINDOW <- 2, HSMODE <- 0, HSPERIOD <- 0xdbf23. */
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_DMYVBB3_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_DMYVBB3_PERIOD_OFFSET, 0x000dbf23u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_DMYVBB3_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x000dbf23u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_DMYVBB3_PERIOD_OFFSET, 0x800dbf23u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_DMYVBB3_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x800dbf23u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_DMYVBB3_PERIOD_OFFSET, 0x03ffffffu) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_DMYVBB3_PERIOD_OFFSET, 0x04000000u) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_DMYVBB3_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x03ffffffu);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_DMYVBB3_WINDOW_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_DMYVBB3_WINDOW_OFFSET, 2u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_DMYVBB3_WINDOW_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 2u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_DMYVBB3_WINDOW_OFFSET, 0x03ffffffu) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_DMYVBB3_WINDOW_OFFSET, 0x04000000u) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_DMYVBB3_HSMODE_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_DMYVBB3_HSMODE_OFFSET, 0u) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_DMYVBB3_HSMODE_OFFSET, 0x003f003fu) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_DMYVBB3_HSMODE_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x003f003fu);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_DMYVBB3_HSMODE_OFFSET, 0x00400040u) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_DMYVBB3_HSPERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_DMYVBB3_HSPERIOD_OFFSET, 0x000dbf23u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_DMYVBB3_HSPERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x000dbf23u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_DMYVBB3_HSPERIOD_OFFSET, 0x03ffffffu) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_DMYVBB3_HSPERIOD_OFFSET, 0x80000000u) ==
          CP_HTP_ERR_ACCESS);
    /* Each word keeps its own state; the words outside the two windows stay rejected. */
    /* r68: 0x17c below the SEL window is DMYVBB2_OFST and is tested there. */
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_DMYVBB3_OFST_OFFSET + 4u, &value) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_DMYVBB3_HSPERIOD_OFFSET + 4u, &value) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_DMYVBB3_HSPERIOD_OFFSET + 4u, &value) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_FINV_1_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_ASYNC_1_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_DMYVBB0_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_DMYVBB3_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_DMYVBB3_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_DMYVBB3_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_DMYVBB3_WINDOW_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_DMYVBB3_HSMODE_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_DMYVBB3_HSPERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
}

static void test_mtg_syn_abb_period_rmw(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_MTG_SYN_ABB_PERIOD_ADDRESS == 0xf5410a18u);
    CHECK(CP_HTP_MTG_SYN_ABB_WINDOW_ADDRESS == 0xf5410a1cu);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_ABB_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    value = (value & ~0x003fffffu) | 0x000dbf23u;
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ABB_PERIOD_OFFSET, value) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_ABB_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x000dbf23u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ABB_PERIOD_OFFSET, 0x003fffffu) ==
          CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_ABB_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x003fffffu);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ABB_PERIOD_OFFSET, 0x803fffffu) ==
          CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_ABB_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x803fffffu);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ABB_PERIOD_OFFSET, 0x003fffffu) ==
          CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_ABB_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x003fffffu);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ABB_PERIOD_OFFSET, 0x00400000u) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ABB_PERIOD_OFFSET, 0xffffffffu) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_ABB_PERIOD_OFFSET - 4u, &value) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_ABB_WINDOW_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    value = (value & ~0x003fffffu) | 2u;
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ABB_WINDOW_OFFSET, value) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_ABB_WINDOW_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 2u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ABB_WINDOW_OFFSET, 0x003fffffu) ==
          CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_ABB_WINDOW_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x003fffffu);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ABB_WINDOW_OFFSET, 0x00400000u) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_ABB_WINDOW_OFFSET + 4u, &value) ==
          CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ABB_PERIOD_OFFSET - 4u, 0u) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ABB_WINDOW_OFFSET + 4u, 0u) ==
          CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_ABB_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x003fffffu);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_ABB_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_ABB_WINDOW_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
}

static void test_mtg_cdc_dmyvbb0_sel_rmw(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_MTG_CDC_DMYVBB0_SEL_ADDRESS == 0xf5410168u);
    CHECK(CP_HTP_MTG_CDC_DMYVBB0_OFST_ADDRESS == 0xf541016cu);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_DMYVBB0_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    value = (value & ~0xfu) | 1u;
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_DMYVBB0_SEL_OFFSET, value) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_DMYVBB0_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 1u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_DMYVBB0_SEL_OFFSET, 0xfu) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_DMYVBB0_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0xfu);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_DMYVBB0_SEL_OFFSET, 0x11u) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_DMYVBB0_SEL_OFFSET, 0xffffffffu) ==
          CP_HTP_ERR_ACCESS);
    /* r63: 0xf5410164 is the MTG g9 OFST word, reached through this window. */
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_DMYVBB0_SEL_OFFSET - 4u, &value) ==
          CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_DMYVBB0_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    value = (value & ~0x03ffffffu) | 0x36u;
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_DMYVBB0_OFST_OFFSET, value) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_DMYVBB0_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x36u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_DMYVBB0_OFST_OFFSET, 0x03ffffffu) ==
          CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_DMYVBB0_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x03ffffffu);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_DMYVBB0_OFST_OFFSET, 0x83ffffffu) ==
          CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_DMYVBB0_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x83ffffffu);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_DMYVBB0_OFST_OFFSET, 0x84000000u) ==
          CP_HTP_ERR_ACCESS);
    /* r67: the next word is DMYVBB1_SEL and is accepted. */
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_DMYVBB0_OFST_OFFSET + 4u, &value) ==
          CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_DMYVBB0_SEL_OFFSET - 4u, 0u) ==
          CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_DMYVBB0_OFST_OFFSET + 4u, 0u) ==
          CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_DMYVBB0_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0xfu);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_DMYVBB0_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x83ffffffu);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_DMYVBB0_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_DMYVBB0_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
}

static void test_mtg_cdc_reglt1_sel_rmw(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_MTG_CDC_REGLT1_SEL_ADDRESS == 0xf5410250u);
    CHECK(CP_HTP_MTG_CDC_REGLT1_OFST_ADDRESS == 0xf5410254u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    /* r64: 0xf541024c is ZPD OFST, the first word of this existing window. */
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_REGLT1_SEL_OFFSET - 4u, &value) ==
          CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_REGLT1_SEL_OFFSET - 4u, 0u) ==
          CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_REGLT1_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    value = (value & ~0xfu) | 1u;
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_REGLT1_SEL_OFFSET, value) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_REGLT1_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 1u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_REGLT1_SEL_OFFSET, 0xfu) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_REGLT1_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0xfu);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_REGLT1_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    value = (value & ~0x03ffffffu) | 0u;
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_REGLT1_OFST_OFFSET, value) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_REGLT1_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_REGLT1_OFST_OFFSET, 0x03ffffffu) ==
          CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_REGLT1_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x03ffffffu);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_REGLT1_OFST_OFFSET, 0x83ffffffu) ==
          CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_REGLT1_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x83ffffffu);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_REGLT1_SEL_OFFSET, 0x11u) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_REGLT1_SEL_OFFSET, 0xffffffffu) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_REGLT1_OFST_OFFSET, 0x04000000u) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_REGLT1_OFST_OFFSET + 4u, &value) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_CDC_REGLT1_OFST_OFFSET + 4u, 0u) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_REGLT1_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0xfu);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_REGLT1_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x83ffffffu);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_DMYVBB0_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_DMYVBB0_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_REGLT1_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_REGLT1_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
}

static void test_mtg_syn_reglt1_period_rmw(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_MTG_SYN_REGLT1_PERIOD_ADDRESS == 0xf5410a98u);
    CHECK(CP_HTP_MTG_SYN_REGLT1_WINDOW_ADDRESS == 0xf5410a9cu);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    /* r64: 0xf5410a94 is ZPD HSPERIOD, the first word of this existing window. */
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_REGLT1_PERIOD_OFFSET - 4u, &value) ==
          CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_REGLT1_PERIOD_OFFSET - 4u, 0u) ==
          CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_REGLT1_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    value = (value & ~0x03ffffffu) | 0x000dbf23u;
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_REGLT1_PERIOD_OFFSET, value) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_REGLT1_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x000dbf23u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_REGLT1_PERIOD_OFFSET, 0x03ffffffu) ==
          CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_REGLT1_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x03ffffffu);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_REGLT1_PERIOD_OFFSET, 0x800dbf23u) ==
          CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_REGLT1_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x800dbf23u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_REGLT1_PERIOD_OFFSET, 0x83ffffffu) ==
          CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_REGLT1_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x83ffffffu);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_REGLT1_PERIOD_OFFSET, 0x03ffffffu) ==
          CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_REGLT1_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x03ffffffu);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_REGLT1_PERIOD_OFFSET, 0x04000000u) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_REGLT1_PERIOD_OFFSET, 0xffffffffu) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_REGLT1_WINDOW_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    value = (value & ~0x03ffffffu) | 2u;
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_REGLT1_WINDOW_OFFSET, value) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_REGLT1_WINDOW_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 2u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_REGLT1_WINDOW_OFFSET, 0x03ffffffu) ==
          CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_REGLT1_WINDOW_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x03ffffffu);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_REGLT1_WINDOW_OFFSET, 0x04000000u) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_REGLT1_WINDOW_OFFSET + 4u, &value) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_REGLT1_WINDOW_OFFSET + 4u, 0u) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_REGLT1_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x03ffffffu);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_REGLT1_WINDOW_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x03ffffffu);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_ABB_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_DMYVBB0_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_REGLT1_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_REGLT1_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_REGLT1_WINDOW_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
}

static void test_mtg_groups_r63(void)
{
    /* The wrappers pass zero to every FINV_1 field. Only these ASYNC_1 bits are
     * nonzero in the original sequence; 32 means a zero write, not a shift. */
    static const uint32_t async_bit[CP_HTP_MTG_GROUPS] = {32u, 32u, 32u, 32u, 32u, 32u, 32u,
                                                          5u, 12u, 13u};
    static const uint32_t period_value[CP_HTP_MTG_GROUPS] = {
        0x0012542fu, 0x0012542fu, 0x000dbf23u, 0x000dbf23u, 0x000dbf23u,
        0x000dbf23u, 0x000dbf23u, 0x000dbf23u, 0x000dbf23u, 0x000dbf23u};
    static const uint32_t ofst_value[CP_HTP_MTG_GROUPS] = {
        0u, 0u, 0u, 0u, 0u, 0u, 0u, 0x0000fd20u, 0x0000fd20u, 0x0000fd20u};
    static const uint32_t window_value[CP_HTP_MTG_GROUPS] = {
        4u, 4u, 3u, 3u, 3u, 3u, 3u, 0x000093abu, 0x000093abu, 0x000093abu};
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;
    uint32_t finv = 0u;
    uint32_t async = 0u;

    CHECK(CP_HTP_MTG_GROUP_SEL_WINDOW_BASE == 0xf5410118u);
    CHECK(CP_HTP_MTG_GROUP_SEL_WINDOW_SIZE == 0x4cu);
    CHECK(CP_HTP_MTG_GROUP_PERIOD_WINDOW_BASE == 0xf5410858u);
    CHECK(CP_HTP_MTG_GROUP_PERIOD_WINDOW_SIZE == 0xa0u);
    CHECK(CP_HTP_MTG_GROUP_OFST_ADDRESS(0) == 0xf541011cu);
    CHECK(CP_HTP_MTG_GROUP_OFST_ADDRESS(9) == 0xf5410164u);
    CHECK(CP_HTP_MTG_GROUP_OFST_ADDRESS(9) - CP_HTP_WINDOW_BASE ==
          CP_HTP_MTG_CDC_DMYVBB0_SEL_OFFSET - 4u);
    CHECK(CP_HTP_MTG_GROUP_PERIOD_ADDRESS(9) == 0xf54108e8u);
    CHECK(CP_HTP_MTG_SYN_FINV_1_MASK == 0x00100000u);
    CHECK(CP_HTP_MTG_SYN_ASYNC_1_MASK == 0x00103020u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    for (unsigned g = 0; g < CP_HTP_MTG_GROUPS; g++) {
        uint32_t sel = CP_HTP_MTG_GROUP_SEL_WINDOW_BASE - CP_HTP_WINDOW_BASE + 8u * g;
        uint32_t period = CP_HTP_MTG_GROUP_PERIOD_WINDOW_BASE - CP_HTP_WINDOW_BASE + 16u * g;
        uint32_t low = g < 2u ? 0x0fffffffu : 0x03ffffffu;
        uint32_t bad = g < 2u ? 0x10000000u : 0x04000000u;
        uint32_t bit31 = g == 1u ? 0u : 0x80000000u;

        /* C_g (b9808a..b98a2c, r0 = 0): read, [17:16] <- 0, write, read-back. */
        CHECK(cp_htp_read(&s, sel, &value) == CP_HTP_OK);
        CHECK(value == 0u);
        CHECK(cp_htp_write(&s, sel, value & ~0x30000u) == CP_HTP_OK);
        CHECK(cp_htp_read(&s, sel, &value) == CP_HTP_OK);
        CHECK(value == 0u);
        /* A_g part 1: SEL[3:0] <- 1; OFST uses the actual wrapper value. */
        CHECK(cp_htp_write(&s, sel, (value & ~0xfu) | 1u) == CP_HTP_OK);
        CHECK(cp_htp_read(&s, sel + 4u, &value) == CP_HTP_OK);
        CHECK(value == 0u);
        CHECK(cp_htp_write(&s, sel + 4u, (value & ~low) | ofst_value[g]) == CP_HTP_OK);
        CHECK(cp_htp_read(&s, sel + 4u, &value) == CP_HTP_OK);
        CHECK(value == ofst_value[g]);
        CHECK(cp_htp_write(&s, sel + 4u, (value & ~0x80000000u) | ofst_value[g]) == CP_HTP_OK);
        CHECK(cp_htp_read(&s, sel + 4u, &value) == CP_HTP_OK);
        CHECK(value == ofst_value[g]);
        CHECK(cp_htp_read(&s, sel, &value) == CP_HTP_OK);
        CHECK(value == 1u);
        /* A_g part 2: every FINV_1 argument is zero on this path. */
        if (g != 7u) {
            CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_FINV_1_OFFSET, &value) == CP_HTP_OK);
            CHECK(value == finv);
            CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_FINV_1_OFFSET, value) == CP_HTP_OK);
            CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_FINV_1_OFFSET, &value) == CP_HTP_OK);
            CHECK(value == finv);
        }
        CHECK(cp_htp_read(&s, period, &value) == CP_HTP_OK);
        CHECK(value == 0u);
        CHECK(cp_htp_write(&s, period, (value & ~low) | period_value[g]) == CP_HTP_OK);
        CHECK(cp_htp_write(&s, period, bad) == CP_HTP_ERR_ACCESS);
        CHECK(cp_htp_read(&s, period, &value) == CP_HTP_OK);
        CHECK(value == period_value[g]);
        CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_ASYNC_1_OFFSET, &value) == CP_HTP_OK);
        CHECK(value == async);
        if (async_bit[g] != 32u) {
            async |= 1u << async_bit[g];
            CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ASYNC_1_OFFSET,
                               value | (1u << async_bit[g])) == CP_HTP_OK);
        } else {
            CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ASYNC_1_OFFSET, value) == CP_HTP_OK);
        }
        CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_ASYNC_1_OFFSET, &value) == CP_HTP_OK);
        CHECK(value == async);
        CHECK(cp_htp_read(&s, period + 4u, &value) == CP_HTP_OK);
        CHECK(value == 0u);
        CHECK(cp_htp_write(&s, period + 4u, (value & ~low) | window_value[g]) == CP_HTP_OK);
        CHECK(cp_htp_write(&s, period + 4u, bad) == CP_HTP_ERR_ACCESS);
        CHECK(cp_htp_read(&s, period + 4u, &value) == CP_HTP_OK);
        CHECK(value == window_value[g]);
        /* A_g part 3: HSMODE[5:0] <- 0, HSPERIOD <- period_value, HSMODE[21:16] <- 0. */
        CHECK(cp_htp_read(&s, period + 8u, &value) == CP_HTP_OK);
        CHECK(value == 0u);
        CHECK(cp_htp_write(&s, period + 8u, value & ~0x3fu) == CP_HTP_OK);
        CHECK(cp_htp_read(&s, period + 12u, &value) == CP_HTP_OK);
        CHECK(value == 0u);
        CHECK(cp_htp_write(&s, period + 12u, (value & ~low) | period_value[g]) == CP_HTP_OK);
        CHECK(cp_htp_write(&s, period + 12u, bad) == CP_HTP_ERR_ACCESS);
        CHECK(cp_htp_read(&s, period + 8u, &value) == CP_HTP_OK);
        CHECK(cp_htp_write(&s, period + 8u, value & ~0x003f0000u) == CP_HTP_OK);
        CHECK(cp_htp_read(&s, period + 8u, &value) == CP_HTP_OK);
        CHECK(value == 0u);
        CHECK(cp_htp_write(&s, period + 8u, 0x003f003fu) == CP_HTP_OK);
        CHECK(cp_htp_write(&s, period + 8u, 0x00000040u) == CP_HTP_ERR_ACCESS);
        CHECK(cp_htp_write(&s, period + 8u, 0x00400000u) == CP_HTP_ERR_ACCESS);
        CHECK(cp_htp_write(&s, period + 8u, 0u) == CP_HTP_OK);
        CHECK(cp_htp_read(&s, period + 12u, &value) == CP_HTP_OK);
        CHECK(value == period_value[g]);
        /* B_g (b9bb36..b9c90a, r0 = 1 except g1): PERIOD bit31 <- r0. */
        CHECK(cp_htp_write(&s, period, (period_value[g] & ~0x80000000u) | bit31) == CP_HTP_OK);
        CHECK(cp_htp_read(&s, period, &value) == CP_HTP_OK);
        CHECK(value == (bit31 | period_value[g]));
    }
    /* Every word keeps its own state; the words around the two windows stay rejected. */
    for (unsigned g = 0; g < CP_HTP_MTG_GROUPS; g++) {
        uint32_t sel = CP_HTP_MTG_GROUP_SEL_WINDOW_BASE - CP_HTP_WINDOW_BASE + 8u * g;
        uint32_t period = CP_HTP_MTG_GROUP_PERIOD_WINDOW_BASE - CP_HTP_WINDOW_BASE + 16u * g;
        CHECK(cp_htp_read(&s, sel, &value) == CP_HTP_OK);
        CHECK(value == 1u);
        CHECK(cp_htp_read(&s, sel + 4u, &value) == CP_HTP_OK);
        CHECK(value == ofst_value[g]);
        CHECK(cp_htp_read(&s, period, &value) == CP_HTP_OK);
        CHECK(value == ((g == 1u ? 0u : 0x80000000u) | period_value[g]));
    }
    CHECK(finv == 0u && async == 0x00003020u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_DMYVBB0_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_CDC_DMYVBB3_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_FINV_1_OFFSET, 0x00100000u) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_FINV_1_OFFSET, 0x00000001u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_FINV_1_OFFSET, 0x00004000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_FINV_1_OFFSET, 0x00200000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ASYNC_1_OFFSET, 0x00103020u) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ASYNC_1_OFFSET, 0x00000001u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ASYNC_1_OFFSET, 0x00000002u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ASYNC_1_OFFSET, 0x00004000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ASYNC_1_OFFSET, 0x00800000u) == CP_HTP_ERR_ACCESS);
    value = 0xfeedfaceu;
    CHECK(cp_htp_read(&s, CP_HTP_MTG_GROUP_SEL_WINDOW_BASE - CP_HTP_WINDOW_BASE - 4u, &value) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_GROUP_SEL_WINDOW_BASE - CP_HTP_WINDOW_BASE + 1u, &value) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_GROUP_PERIOD_WINDOW_BASE - CP_HTP_WINDOW_BASE - 4u, &value) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_GROUP_PERIOD_WINDOW_BASE - CP_HTP_WINDOW_BASE + CP_HTP_MTG_GROUP_PERIOD_WINDOW_SIZE, &value) ==
          CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_GROUP_PERIOD_WINDOW_BASE - CP_HTP_WINDOW_BASE + 2u, &value) ==
          CP_HTP_ERR_ACCESS);
    CHECK(value == 0xfeedfaceu);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    for (unsigned g = 0; g < CP_HTP_MTG_GROUPS; g++) {
        for (unsigned w = 0; w < 6u; w++) {
            CHECK(s.mtg_group[g][w] == 0u);
        }
    }
}

static void test_mtg_special_r64(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_MTG_LNZCV_SEL_WINDOW_BASE == 0xf5410228u);
    CHECK(CP_HTP_MTG_LNZCV_PERIOD_WINDOW_BASE == 0xf5410a58u);
    CHECK(CP_HTP_MTG_ZPD_SEL_WINDOW_BASE == 0xf5410248u);
    CHECK(CP_HTP_MTG_ZPD_PERIOD_WINDOW_BASE == 0xf5410a88u);
    CHECK(CP_HTP_MTG_LNZCV_OFST_MASK == 0x803fffffu);
    CHECK(CP_HTP_MTG_ZPD_OFST_MASK == 0x83ffffffu);
    CHECK(CP_HTP_MTG_SYN_ASYNC_2_MASK == 0x01010100u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);

    /* MTG_LNZCV: SEL[17:16]<-0, SEL[3:0]<-1, OFST=0, PERIOD=0x1ace,
     * ASYNC_2 bit8, WINDOW=3, then PERIOD=0x80001ace. */
    CHECK(cp_htp_read(&s, CP_HTP_MTG_LNZCV_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_LNZCV_SEL_OFFSET, value & ~0x30000u) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_LNZCV_SEL_OFFSET, 1u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_LNZCV_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 1u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_LNZCV_SEL_OFFSET, 0x10u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_LNZCV_SEL_OFFSET, 0x40000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_LNZCV_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_LNZCV_OFST_OFFSET, 0u) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_LNZCV_OFST_OFFSET, 0x003fffffu) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_LNZCV_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x003fffffu);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_LNZCV_OFST_OFFSET, 0x803fffffu) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_LNZCV_OFST_OFFSET, 0x00400000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_LNZCV_OFST_OFFSET, 0x40000000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_LNZCV_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_LNZCV_PERIOD_OFFSET, 0x1aceu) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_LNZCV_PERIOD_OFFSET, 0x80001aceu) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_LNZCV_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x80001aceu);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_LNZCV_PERIOD_OFFSET, 0x00400000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_LNZCV_WINDOW_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_LNZCV_WINDOW_OFFSET, 3u) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_LNZCV_WINDOW_OFFSET, 0x003fffffu) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_LNZCV_WINDOW_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x003fffffu);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_LNZCV_WINDOW_OFFSET, 0x00400000u) == CP_HTP_ERR_ACCESS);

    /* ZPD: OFST=0, PERIOD/WINDOW/HSPERIOD=T1, HSMODE two zero fields,
     * ASYNC_2 bit16, then PERIOD bit31. */
    CHECK(cp_htp_read(&s, CP_HTP_MTG_ZPD_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_ZPD_SEL_OFFSET, value & ~0x30000u) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_ZPD_SEL_OFFSET, 1u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_ZPD_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 1u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_ZPD_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_ZPD_OFST_OFFSET, 0u) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_ZPD_OFST_OFFSET, 0x03ffffffu) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_ZPD_OFST_OFFSET, 0x83ffffffu) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_ZPD_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x83ffffffu);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_ZPD_OFST_OFFSET, 0x04000000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_ZPD_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_ZPD_PERIOD_OFFSET, 0x000dbf23u) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_ZPD_PERIOD_OFFSET, 0x800dbf23u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_ZPD_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x800dbf23u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_ZPD_PERIOD_OFFSET, 0x04000000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_ZPD_WINDOW_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_ZPD_WINDOW_OFFSET, 0x000dbf23u) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_ZPD_WINDOW_OFFSET, 0x03ffffffu) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_ZPD_WINDOW_OFFSET, 0x04000000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_ZPD_HSMODE_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_ZPD_HSMODE_OFFSET, 0x003f003fu) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_ZPD_HSMODE_OFFSET, 0x00000040u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_ZPD_HSMODE_OFFSET, 0x00400000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_ZPD_HSPERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_ZPD_HSPERIOD_OFFSET, 0x000dbf23u) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_ZPD_HSPERIOD_OFFSET, 0x03ffffffu) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_ZPD_HSPERIOD_OFFSET, 0x04000000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_ZPD_HSPERIOD_OFFSET, 0x80000000u) == CP_HTP_ERR_ACCESS);

    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_ASYNC_2_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ASYNC_2_OFFSET, 0x00000100u) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ASYNC_2_OFFSET, 0x00010100u) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ASYNC_2_OFFSET, 0x01010100u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_ASYNC_2_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x01010100u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ASYNC_2_OFFSET, 1u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ASYNC_2_OFFSET, 2u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ASYNC_2_OFFSET, 0x00800000u) == CP_HTP_ERR_ACCESS);

    /* Only the documented holes stay rejected; ZPD OFST/HSPERIOD are accepted
     * through the existing REGLT1 windows. */
    value = 0xfeedfaceu;
    CHECK(cp_htp_read(&s, CP_HTP_MTG_LNZCV_SEL_OFFSET - 4u, &value) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_LNZCV_OFST_OFFSET + 4u, &value) == CP_HTP_ERR_ACCESS);
    /* r67: FCS SEL is accepted. */
    CHECK(cp_htp_read(&s, CP_HTP_MTG_ZPD_SEL_OFFSET - 4u, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_LNZCV_PERIOD_OFFSET - 4u, &value) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_LNZCV_WINDOW_OFFSET + 4u, &value) == CP_HTP_ERR_ACCESS);
    /* r67: FCS WINDOW is accepted. */
    CHECK(cp_htp_read(&s, CP_HTP_MTG_ZPD_PERIOD_OFFSET - 4u, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    value = 0xfeedfaceu;
    CHECK(cp_htp_read(&s, CP_HTP_MTG_LNZCV_SEL_OFFSET + 1u, &value) == CP_HTP_ERR_ACCESS);
    CHECK(value == 0xfeedfaceu);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    for (unsigned g = 0; g < CP_HTP_MTG_SPECIAL_GROUPS; g++) {
        for (unsigned w = 0; w < 6u; w++) {
            CHECK(s.mtg_special[g][w] == 0u);
        }
    }
}

static void test_bit_table_r65(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_BIT_TABLE_WINDOW_BASE == 0xf5410828u);
    CHECK(CP_HTP_BIT_TABLE_WINDOW_SIZE == 0x10u);
    CHECK(CP_HTP_BIT_TABLE_828_MASK == 0xffu);
    CHECK(CP_HTP_BIT_TABLE_82C_MASK == 0x3u);
    CHECK(CP_HTP_BIT_TABLE_830_MASK == 0x1f00001fu);
    CHECK(CP_HTP_BIT_TABLE_834_MASK == 1u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);

    /* The actual call order is k0, k1, k41, k10..k17, k48, k46, k49, k50, k51. */
    CHECK(cp_htp_read(&s, CP_HTP_BIT_TABLE_82C_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_BIT_TABLE_82C_OFFSET, 1u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_BIT_TABLE_82C_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 1u);
    CHECK(cp_htp_write(&s, CP_HTP_BIT_TABLE_82C_OFFSET, 3u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_BIT_TABLE_82C_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 3u);
    CHECK(cp_htp_write(&s, CP_HTP_BIT_TABLE_82C_OFFSET, 4u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_BIT_TABLE_82C_OFFSET, 0x80000000u) == CP_HTP_ERR_ACCESS);

    CHECK(cp_htp_read(&s, CP_HTP_BIT_TABLE_834_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_BIT_TABLE_834_OFFSET, 1u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_BIT_TABLE_834_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 1u);
    CHECK(cp_htp_write(&s, CP_HTP_BIT_TABLE_834_OFFSET, 2u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_BIT_TABLE_834_OFFSET, 0x80000000u) == CP_HTP_ERR_ACCESS);

    for (unsigned bit = 0; bit < 8u; bit++) {
        uint32_t want = (1u << (bit + 1u)) - 1u;
        CHECK(cp_htp_read(&s, CP_HTP_BIT_TABLE_828_OFFSET, &value) == CP_HTP_OK);
        CHECK(value == (bit ? (1u << bit) - 1u : 0u));
        CHECK(cp_htp_write(&s, CP_HTP_BIT_TABLE_828_OFFSET, value | (1u << bit)) == CP_HTP_OK);
        CHECK(cp_htp_read(&s, CP_HTP_BIT_TABLE_828_OFFSET, &value) == CP_HTP_OK);
        CHECK(value == want);
    }
    CHECK(cp_htp_write(&s, CP_HTP_BIT_TABLE_828_OFFSET, 0x100u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_BIT_TABLE_828_OFFSET, 0x80000000u) == CP_HTP_ERR_ACCESS);

    static const uint32_t seq[5] = {0x10u, 0x11u, 0x19u, 0x1bu, 0x1fu};
    for (unsigned i = 0; i < 5u; i++) {
        CHECK(cp_htp_read(&s, CP_HTP_BIT_TABLE_830_OFFSET, &value) == CP_HTP_OK);
        CHECK(value == (i ? seq[i - 1u] : 0u));
        CHECK(cp_htp_write(&s, CP_HTP_BIT_TABLE_830_OFFSET, seq[i]) == CP_HTP_OK);
        CHECK(cp_htp_read(&s, CP_HTP_BIT_TABLE_830_OFFSET, &value) == CP_HTP_OK);
        CHECK(value == seq[i]);
    }
    CHECK(cp_htp_write(&s, CP_HTP_BIT_TABLE_830_OFFSET, 0x20u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_BIT_TABLE_830_OFFSET, 0x80000000u) == CP_HTP_ERR_ACCESS);

    CHECK(cp_htp_read(&s, CP_HTP_BIT_TABLE_82C_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 3u);
    CHECK(cp_htp_read(&s, CP_HTP_BIT_TABLE_834_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 1u);
    CHECK(cp_htp_read(&s, CP_HTP_BIT_TABLE_828_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0xffu);
    CHECK(cp_htp_read(&s, CP_HTP_BIT_TABLE_830_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x1fu);
    value = 0xfeedfaceu;
    CHECK(cp_htp_read(&s, CP_HTP_BIT_TABLE_828_OFFSET - 4u, &value) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_BIT_TABLE_834_OFFSET + 4u, &value) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_BIT_TABLE_828_OFFSET + 1u, &value) == CP_HTP_ERR_ACCESS);
    CHECK(value == 0xfeedfaceu);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    for (unsigned i = 0; i < 4u; i++) {
        CHECK(s.bit_table[i] == 0u);
    }
}

static void test_mtg_jpeg_iec_r128(void)
{
    static const uint32_t words[CP_HTP_MTG_JPEG_IEC_SYNCSEL_WORDS] = {
        0u, 4u, 8u, 12u, 16u,
    };
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;
    uint32_t want;

    CHECK(CP_HTP_MTG_JPEG_IEC_SYNCSEL_OFFSET == 0x10600u);
    CHECK(CP_HTP_MTG_JPEG_IEC_SYNCSEL_WINDOW_BASE == 0xf5410bc0u);
    CHECK(CP_HTP_MTG_JPEG_IEC_SYNCSEL_WINDOW_SIZE == 0x14u);
    CHECK(CP_HTP_MTG_JPEG_IEC_SYNCSEL_WORDS == 5u);
    CHECK(CP_HTP_MTG_JPEG_IEC_SYNCSEL_MASK == 0x0003003fu);
    CHECK(CP_HTP_BIT_TABLE_830_MASK == 0x1f00001fu);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);

    /* Original 0x5378bc setter: read, low6=7 / bits16..17=1, write, readback. */
    for (unsigned i = 0; i < CP_HTP_MTG_JPEG_IEC_SYNCSEL_WORDS; i++) {
        uint32_t off = CP_HTP_MTG_JPEG_IEC_SYNCSEL_OFFSET + words[i];
        CHECK(cp_htp_read(&s, off, &value) == CP_HTP_OK && value == 0u);
        CHECK(cp_htp_write(&s, off, 0x00010007u) == CP_HTP_OK);
        CHECK(cp_htp_read(&s, off, &value) == CP_HTP_OK && value == 0x00010007u);
    }
    for (unsigned i = 0; i < CP_HTP_MTG_JPEG_IEC_SYNCSEL_WORDS; i++) {
        uint32_t off = CP_HTP_MTG_JPEG_IEC_SYNCSEL_OFFSET + words[i];
        CHECK(cp_htp_read(&s, off, &value) == CP_HTP_OK && value == 0x00010007u);
        CHECK(cp_htp_write(&s, off, 0x0003003fu) == CP_HTP_OK);
        CHECK(cp_htp_read(&s, off, &value) == CP_HTP_OK && value == 0x0003003fu);
        CHECK(cp_htp_write(&s, off, 0x00000040u) == CP_HTP_ERR_ACCESS);
        CHECK(cp_htp_write(&s, off, 0x00040000u) == CP_HTP_ERR_ACCESS);
        CHECK(cp_htp_write(&s, off, 0x80000000u) == CP_HTP_ERR_ACCESS);
        CHECK(cp_htp_read(&s, off, &value) == CP_HTP_OK && value == 0x0003003fu);
    }
    CHECK(cp_htp_read(&s, CP_HTP_MTG_JPEG_IEC_SYNCSEL_OFFSET - 4u, &value) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_JPEG_IEC_SYNCSEL_OFFSET + 0x14u, &value) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_JPEG_IEC_SYNCSEL_OFFSET + 1u, &value) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_JPEG_IEC_SYNCSEL_OFFSET + 4u, 0x00010007u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_JPEG_IEC_SYNCSEL_OFFSET, &value) == CP_HTP_OK && value == 0x0003003fu);

    /* 0x5384a0 setter indices 0x41..0x45 set bits 24..28 on 0x830. */
    CHECK(cp_htp_write(&s, CP_HTP_BIT_TABLE_830_OFFSET, 0x1fu) == CP_HTP_OK);
    want = 0x1fu;
    for (unsigned bit = 24u; bit <= 28u; bit++) {
        want |= 1u << bit;
        CHECK(cp_htp_write(&s, CP_HTP_BIT_TABLE_830_OFFSET, want) == CP_HTP_OK);
        CHECK(cp_htp_read(&s, CP_HTP_BIT_TABLE_830_OFFSET, &value) == CP_HTP_OK && value == want);
    }
    CHECK(want == 0x1f00001fu);
    CHECK(cp_htp_write(&s, CP_HTP_BIT_TABLE_830_OFFSET, 0x20000000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_BIT_TABLE_830_OFFSET, 0x20u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_BIT_TABLE_830_OFFSET, 0x80000000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_BIT_TABLE_830_OFFSET, &value) == CP_HTP_OK && value == 0x1f00001fu);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    for (unsigned i = 0; i < CP_HTP_MTG_JPEG_IEC_SYNCSEL_WORDS; i++) {
        CHECK(s.mtg_jpeg_iec_syncsel[i] == 0u);
    }
}

static void test_reg803x_r66(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_REG8030_MASK == 0x02400000u);
    CHECK(CP_HTP_REG8034_MASK == 0x01200000u);
    CHECK(CP_HTP_FRCRTG2_SEL_MASK == 0x0001c000u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);

    /* b746e0: clear bit22 then set bit25; also prove an actual set bit22 clears. */
    CHECK(cp_htp_read(&s, CP_HTP_REG8030_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_REG8030_OFFSET, 0u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_REG8030_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_REG8030_OFFSET, 0x02000000u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_REG8030_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x02000000u);
    CHECK(cp_htp_write(&s, CP_HTP_REG8030_OFFSET, 0x02400000u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_REG8030_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x02400000u);
    CHECK(cp_htp_write(&s, CP_HTP_REG8030_OFFSET, 0x02000000u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_REG8030_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x02000000u);
    CHECK(cp_htp_write(&s, CP_HTP_REG8030_OFFSET, 1u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_REG8030_OFFSET, 0x00800000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_REG8030_OFFSET, 0x80000000u) == CP_HTP_ERR_ACCESS);

    /* b74708: set bit21 then bit24. */
    CHECK(cp_htp_read(&s, CP_HTP_REG8034_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_REG8034_OFFSET, 0x00200000u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_REG8034_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x00200000u);
    CHECK(cp_htp_write(&s, CP_HTP_REG8034_OFFSET, 0x01200000u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_REG8034_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x01200000u);
    CHECK(cp_htp_write(&s, CP_HTP_REG8034_OFFSET, 1u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_REG8034_OFFSET, 0x00400000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_REG8034_OFFSET, 0x80000000u) == CP_HTP_ERR_ACCESS);

    /* b74730: the existing bit14 base plus bit15 and bit16. */
    CHECK(cp_htp_read(&s, CP_HTP_REG8038_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_REG8038_OFFSET, 0x00004000u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_REG8038_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x00004000u);
    CHECK(cp_htp_write(&s, CP_HTP_REG8038_OFFSET, 0x0000c000u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_REG8038_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x0000c000u);
    CHECK(cp_htp_write(&s, CP_HTP_REG8038_OFFSET, 0x0001c000u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_REG8038_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x0001c000u);
    CHECK(cp_htp_write(&s, CP_HTP_REG8038_OFFSET, 1u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_REG8038_OFFSET, 0x00020000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_REG8038_OFFSET, 0x80000000u) == CP_HTP_ERR_ACCESS);

    value = 0xfeedfaceu;
    CHECK(cp_htp_read(&s, CP_HTP_REG8030_OFFSET - 4u, &value) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_REG8038_OFFSET + 4u, &value) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_REG8030_OFFSET + 1u, &value) == CP_HTP_ERR_ACCESS);
    CHECK(value == 0xfeedfaceu);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(s.reg8030 == 0u && s.reg8034 == 0u && s.frcrtg2 == 0u);
}

static void test_r67_groups(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_VPH_PNL_SEL_WINDOW_BASE == 0xf54101b8u);
    CHECK(CP_HTP_VPH_PNL_PERIOD_WINDOW_BASE == 0xf54109a0u);
    CHECK(CP_HTP_DMYVBB1_SEL_WINDOW_BASE == 0xf5410170u);
    CHECK(CP_HTP_DMYVBB1_PERIOD_WINDOW_BASE == 0xf5410910u);
    CHECK(CP_HTP_FCS_SEL_WINDOW_BASE == 0xf5410240u);
    CHECK(CP_HTP_FCS_PERIOD_WINDOW_BASE == 0xf5410a80u);
    CHECK(CP_HTP_FCS_5000_WINDOW_BASE == 0xf5405000u);
    /* r67b: the fresh r67 pair wrote FINV_0/ASYNC_0 as 0 and ASYNC_1 as 0x3020 for
     * these groups, so shared bits 8/21/28 stay closed (#589 wrapper args are 0). */
    CHECK(CP_HTP_MTG_SYN_FINV_0_MASK == 0x10000000u);
    CHECK(CP_HTP_MTG_SYN_ASYNC_0_MASK == 0x01000000u);
    CHECK(CP_HTP_MTG_SYN_ASYNC_1_MASK == 0x00103020u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);

    /* VPH_PNL, fresh raw #610-634: OFST is read first, SEL second; SEL=1,
     * OFST=0x3f48 twice, 0x818=0, FINV_0 0->0, PERIOD 0xdbf23, ASYNC_0 0->0,
     * WINDOW=1, PERIOD bit31, then the caller reads OFST and SEL again. */
    CHECK(cp_htp_read(&s, CP_HTP_VPH_PNL_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_VPH_PNL_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_VPH_PNL_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_VPH_PNL_SEL_OFFSET, 1u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_VPH_PNL_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_VPH_PNL_OFST_OFFSET, 0x3f48u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_VPH_PNL_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x3f48u);
    CHECK(cp_htp_write(&s, CP_HTP_VPH_PNL_OFST_OFFSET, 0x3f48u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_VPH_PNL_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x3f48u);
    CHECK(cp_htp_read(&s, CP_HTP_REG818_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_REG818_OFFSET, 0u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_FINV_0_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_FINV_0_OFFSET, 0u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_VPH_PNL_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_VPH_PNL_PERIOD_OFFSET, 0x000dbf23u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_ASYNC_0_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ASYNC_0_OFFSET, 0u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_VPH_PNL_WINDOW_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_VPH_PNL_WINDOW_OFFSET, 1u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_VPH_PNL_WINDOW_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 1u);
    CHECK(cp_htp_read(&s, CP_HTP_VPH_PNL_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x000dbf23u);
    CHECK(cp_htp_write(&s, CP_HTP_VPH_PNL_PERIOD_OFFSET, 0x800dbf23u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_VPH_PNL_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x800dbf23u);
    CHECK(cp_htp_read(&s, CP_HTP_VPH_PNL_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x3f48u);
    CHECK(cp_htp_read(&s, CP_HTP_VPH_PNL_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 1u);

    /* The fresh pair reached DMYVBB1 with ASYNC_1=0x3020, the r63b bits 5/12/13. */
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ASYNC_1_OFFSET, 0x3020u) == CP_HTP_OK);

    /* DMYVBB1, fresh raw #635-660: SEL=1, OFST=0x3f48 twice, FINV_1 0->0,
     * PERIOD 0xdbf23, ASYNC_1 0x3020->0x3020 (no new bit), WINDOW=1, HSMODE=3,
     * HSPERIOD=0x36fc8, HSMODE=3 again, PERIOD bit31. */
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB1_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB1_SEL_OFFSET, 1u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB1_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB1_OFST_OFFSET, 0x3f48u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB1_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x3f48u);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB1_OFST_OFFSET, 0x3f48u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB1_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x3f48u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_FINV_1_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_FINV_1_OFFSET, 0u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB1_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB1_PERIOD_OFFSET, 0x000dbf23u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_ASYNC_1_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x3020u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ASYNC_1_OFFSET, 0x3020u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB1_WINDOW_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB1_WINDOW_OFFSET, 1u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB1_WINDOW_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 1u);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB1_HSMODE_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB1_HSMODE_OFFSET, 3u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB1_HSPERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB1_HSPERIOD_OFFSET, 0x36fc8u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB1_HSMODE_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 3u);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB1_HSMODE_OFFSET, 3u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB1_HSMODE_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 3u);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB1_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x000dbf23u);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB1_PERIOD_OFFSET, 0x800dbf23u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB1_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x800dbf23u);

    /* FCS, fresh raw #661-681: SEL=1, OFST=0x5460 twice, FINV_1 0->0, PERIOD 0xdbf23,
     * ASYNC_1 0x3020->0x3020 (no new bit), WINDOW=1, PERIOD bit31, 0x5000=3. */
    CHECK(cp_htp_read(&s, CP_HTP_FCS_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_FCS_SEL_OFFSET, 1u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_FCS_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_FCS_OFST_OFFSET, 0x5460u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_FCS_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x5460u);
    CHECK(cp_htp_write(&s, CP_HTP_FCS_OFST_OFFSET, 0x5460u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_FCS_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x5460u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_FINV_1_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_FINV_1_OFFSET, 0u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_FCS_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_FCS_PERIOD_OFFSET, 0x000dbf23u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_ASYNC_1_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x3020u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ASYNC_1_OFFSET, 0x3020u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_FCS_WINDOW_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_FCS_WINDOW_OFFSET, 1u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_FCS_WINDOW_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 1u);
    CHECK(cp_htp_read(&s, CP_HTP_FCS_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x000dbf23u);
    CHECK(cp_htp_write(&s, CP_HTP_FCS_PERIOD_OFFSET, 0x800dbf23u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_FCS_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x800dbf23u);
    CHECK(cp_htp_write(&s, CP_HTP_FCS_5000_OFFSET, 3u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_FCS_5000_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 3u);

    /* Illegal values: field masks, and the unproven shared bits 8/21/28. */
    CHECK(cp_htp_write(&s, CP_HTP_VPH_PNL_SEL_OFFSET, 0x10u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_VPH_PNL_SEL_OFFSET, 0x40000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_VPH_PNL_OFST_OFFSET, 0x00400000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_VPH_PNL_OFST_OFFSET, 0x40000000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_VPH_PNL_PERIOD_OFFSET, 0x04000000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_VPH_PNL_WINDOW_OFFSET, 0x04000000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_REG818_OFFSET, 2u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_REG818_OFFSET, 0x10u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_FINV_0_OFFSET, 0x00000200u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ASYNC_0_OFFSET, 0x00000200u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_FINV_0_OFFSET, 0x00000100u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ASYNC_0_OFFSET, 0x00000100u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ASYNC_1_OFFSET, 0x00200000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ASYNC_1_OFFSET, 0x10000000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ASYNC_1_OFFSET, 0x10303020u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB1_SEL_OFFSET, 0x10u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB1_SEL_OFFSET, 0x40000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB1_OFST_OFFSET, 0x04000000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB1_OFST_OFFSET, 0x40000000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB1_PERIOD_OFFSET, 0x04000000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB1_WINDOW_OFFSET, 0x04000000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB1_HSMODE_OFFSET, 0x40u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB1_HSMODE_OFFSET, 0x400000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB1_HSPERIOD_OFFSET, 0x04000000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB1_HSPERIOD_OFFSET, 0x80000000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_FINV_1_OFFSET, 0x00200000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ASYNC_1_OFFSET, 0x00400000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_FCS_SEL_OFFSET, 0x10u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_FCS_SEL_OFFSET, 0x40000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_FCS_OFST_OFFSET, 0x04000000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_FCS_OFST_OFFSET, 0x40000000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_FCS_PERIOD_OFFSET, 0x04000000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_FCS_WINDOW_OFFSET, 0x04000000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_FCS_5000_OFFSET, 0u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_FCS_5000_OFFSET, 0x80000000u) == CP_HTP_ERR_ACCESS);

    /* No rejected write changed the replayed configuration. */
    CHECK(cp_htp_read(&s, CP_HTP_VPH_PNL_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 1u);
    CHECK(cp_htp_read(&s, CP_HTP_VPH_PNL_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x3f48u);
    CHECK(cp_htp_read(&s, CP_HTP_VPH_PNL_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x800dbf23u);
    CHECK(cp_htp_read(&s, CP_HTP_VPH_PNL_WINDOW_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 1u);
    CHECK(cp_htp_read(&s, CP_HTP_REG818_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_FINV_0_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_ASYNC_0_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB1_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 1u);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB1_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x3f48u);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB1_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x800dbf23u);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB1_WINDOW_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 1u);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB1_HSMODE_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 3u);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB1_HSPERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x36fc8u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_ASYNC_1_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x3020u);
    CHECK(cp_htp_read(&s, CP_HTP_FCS_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 1u);
    CHECK(cp_htp_read(&s, CP_HTP_FCS_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x5460u);
    CHECK(cp_htp_read(&s, CP_HTP_FCS_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x800dbf23u);
    CHECK(cp_htp_read(&s, CP_HTP_FCS_WINDOW_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 1u);
    CHECK(cp_htp_read(&s, CP_HTP_FCS_5000_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 3u);

    /* The narrowed shared masks still accept their earlier proven bits and zero. */
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ASYNC_1_OFFSET, 0x00103020u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_ASYNC_1_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x00103020u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ASYNC_1_OFFSET, 0u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_ASYNC_1_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_FINV_0_OFFSET, 0u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_FINV_0_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ASYNC_0_OFFSET, 0u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_ASYNC_0_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    value = 0xfeedfaceu;
    CHECK(cp_htp_read(&s, CP_HTP_VPH_PNL_SEL_OFFSET - 4u, &value) == CP_HTP_ERR_ACCESS);
    /* r68: DMYVBB1_SEL + 8 is DMYVBB2_SEL and DMYVBB1_PERIOD + 0x10 is DMYVBB2_PERIOD. */
    CHECK(cp_htp_read(&s, CP_HTP_VPH_PNL_PERIOD_OFFSET - 4u, &value) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_FCS_SEL_OFFSET - 4u, &value) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_FCS_5000_OFFSET + 4u, &value) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_VPH_PNL_SEL_OFFSET + 1u, &value) == CP_HTP_ERR_ACCESS);
    CHECK(value == 0xfeedfaceu);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    for (unsigned i = 0; i < 26u; i++) {
        CHECK(s.r67[i] == 0u);
    }
}

static void test_r68_groups(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    /* QDEV_MAX_MMIO is 32: no 33rd HTP region exists, so the adjacent r67 windows 25..28
     * are extended to cover the new words (same index, same base, old words unchanged). */
    CHECK(CP_HTP_VPH_PNL_SEL_WINDOW_SIZE == 0x10u);
    CHECK(CP_HTP_VPH_PNL_PERIOD_WINDOW_SIZE == 0x10u);
    CHECK(CP_HTP_DMYVBB1_SEL_WINDOW_SIZE == 0x10u);
    CHECK(CP_HTP_DMYVBB1_PERIOD_WINDOW_SIZE == 0x20u);
    CHECK(CP_HTP_VPH_LINE_SEL_OFFSET - CP_HTP_VPH_PNL_SEL_OFFSET == 8u);
    CHECK(CP_HTP_VPH_LINE_PERIOD_OFFSET - CP_HTP_VPH_PNL_PERIOD_OFFSET == 8u);
    CHECK(CP_HTP_DMYVBB2_SEL_OFFSET - CP_HTP_DMYVBB1_SEL_OFFSET == 8u);
    CHECK(CP_HTP_DMYVBB2_PERIOD_OFFSET - CP_HTP_DMYVBB1_PERIOD_OFFSET == 0x10u);
    /* #595: the five shared source words are 0, so the narrow masks stay unchanged. */
    CHECK(CP_HTP_REG818_MASK == 0x00000001u);
    CHECK(CP_HTP_MTG_SYN_FINV_0_MASK == 0x10000000u);
    CHECK(CP_HTP_MTG_SYN_ASYNC_0_MASK == 0x01000000u);
    CHECK(CP_HTP_MTG_SYN_FINV_1_MASK == 0x00100000u);
    CHECK(CP_HTP_MTG_SYN_ASYNC_1_MASK == 0x00103020u);

    /* Generic field masks (boundary values); no claim about original CP values. */
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_VPH_LINE_SEL_OFFSET, 0xfu) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_VPH_LINE_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0xfu);
    CHECK(cp_htp_write(&s, CP_HTP_VPH_LINE_SEL_OFFSET, 0x10u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_VPH_LINE_OFST_OFFSET, 0x003fffffu) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_VPH_LINE_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x003fffffu);
    CHECK(cp_htp_write(&s, CP_HTP_VPH_LINE_OFST_OFFSET, 0x803fffffu) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_VPH_LINE_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x803fffffu);
    CHECK(cp_htp_write(&s, CP_HTP_VPH_LINE_OFST_OFFSET, 0x00400000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_VPH_LINE_OFST_OFFSET, 0x40000000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_VPH_LINE_PERIOD_OFFSET, 0x03ffffffu) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_VPH_LINE_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x03ffffffu);
    CHECK(cp_htp_write(&s, CP_HTP_VPH_LINE_PERIOD_OFFSET, 0x83ffffffu) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_VPH_LINE_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x83ffffffu);
    CHECK(cp_htp_write(&s, CP_HTP_VPH_LINE_PERIOD_OFFSET, 0x04000000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_VPH_LINE_PERIOD_OFFSET, 0x40000000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_VPH_LINE_WINDOW_OFFSET, 0x03ffffffu) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_VPH_LINE_WINDOW_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x03ffffffu);
    CHECK(cp_htp_write(&s, CP_HTP_VPH_LINE_WINDOW_OFFSET, 0x04000000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_VPH_LINE_WINDOW_OFFSET, 0x80000000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB2_SEL_OFFSET, 0xfu) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB2_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0xfu);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB2_SEL_OFFSET, 0x10u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB2_OFST_OFFSET, 0x03ffffffu) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB2_OFST_OFFSET, 0x83ffffffu) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB2_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x83ffffffu);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB2_OFST_OFFSET, 0x04000000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB2_OFST_OFFSET, 0x40000000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB2_PERIOD_OFFSET, 0x03ffffffu) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB2_PERIOD_OFFSET, 0x83ffffffu) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB2_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x83ffffffu);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB2_PERIOD_OFFSET, 0x04000000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB2_PERIOD_OFFSET, 0x40000000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB2_WINDOW_OFFSET, 0x03ffffffu) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB2_WINDOW_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x03ffffffu);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB2_WINDOW_OFFSET, 0x04000000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB2_WINDOW_OFFSET, 0x80000000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB2_HSMODE_OFFSET, 0x003f003fu) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB2_HSMODE_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x003f003fu);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB2_HSMODE_OFFSET, 0x40u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB2_HSMODE_OFFSET, 0x400000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB2_HSMODE_OFFSET, 0x80000000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB2_HSPERIOD_OFFSET, 0x03ffffffu) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB2_HSPERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x03ffffffu);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB2_HSPERIOD_OFFSET, 0x04000000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB2_HSPERIOD_OFFSET, 0x80000000u) == CP_HTP_ERR_ACCESS);
    /* Shared words: zero-only on this path (plus the r63b ASYNC_1 bits); non-zero rejected. */
    CHECK(cp_htp_write(&s, CP_HTP_REG818_OFFSET, 0u) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_REG818_OFFSET, 0x10u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_FINV_0_OFFSET, 0u) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_FINV_0_OFFSET, 0x200u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ASYNC_0_OFFSET, 0u) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ASYNC_0_OFFSET, 0x200u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_FINV_1_OFFSET, 0u) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_FINV_1_OFFSET, 0x400000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ASYNC_1_OFFSET, 0x3020u) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ASYNC_1_OFFSET, 0x400000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ASYNC_1_OFFSET, 0x403020u) == CP_HTP_ERR_ACCESS);
    /* Neighbours and unaligned words of the new windows stay rejected. */
    value = 0xfeedfaceu;
    CHECK(cp_htp_read(&s, CP_HTP_VPH_LINE_SEL_OFFSET + 8u, &value) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_VPH_LINE_PERIOD_OFFSET + 8u, &value) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_VPH_LINE_SEL_OFFSET + 1u, &value) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB2_HSMODE_OFFSET + 1u, &value) == CP_HTP_ERR_ACCESS);
    CHECK(value == 0xfeedfaceu);

    /* Candidate A: VPH_LINE mode 0 from the static tables (0x10f4bdc + 0x0c*mode entry 0
     * ={1,0,0}; 0x10f4c54 + 0x14*mode entry 0 ={0,0,0xdbf23,0,1}); OFST=(0+300)*54.
     * This is a candidate, not a fresh-pair actual. */
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ASYNC_1_OFFSET, 0x3020u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_VPH_LINE_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_VPH_LINE_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_VPH_LINE_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_VPH_LINE_SEL_OFFSET, 1u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_VPH_LINE_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_VPH_LINE_OFST_OFFSET, 0x3f48u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_VPH_LINE_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x3f48u);
    CHECK(cp_htp_write(&s, CP_HTP_VPH_LINE_OFST_OFFSET, 0x3f48u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_VPH_LINE_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x3f48u);
    CHECK(cp_htp_read(&s, CP_HTP_REG818_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_REG818_OFFSET, 0u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_FINV_0_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_FINV_0_OFFSET, 0u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_VPH_LINE_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_VPH_LINE_PERIOD_OFFSET, 0x000dbf23u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_ASYNC_0_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ASYNC_0_OFFSET, 0u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_VPH_LINE_WINDOW_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_VPH_LINE_WINDOW_OFFSET, 1u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_VPH_LINE_WINDOW_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 1u);
    CHECK(cp_htp_read(&s, CP_HTP_VPH_LINE_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x000dbf23u);
    CHECK(cp_htp_write(&s, CP_HTP_VPH_LINE_PERIOD_OFFSET, 0x800dbf23u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_VPH_LINE_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x800dbf23u);

    /* Candidate B: DMYVBB2, key table 0x10f4fa4 entry 0. The r4=3 dispatch runs the
     * b997ec getter on VPH_LINE first; then b98dc0 {1,0,0}, b9ce1a {0,0xdbf23,0,1},
     * b9cebe {0,0xdbf23,0} and b9cdba. */
    CHECK(cp_htp_read(&s, CP_HTP_VPH_LINE_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x3f48u);
    CHECK(cp_htp_read(&s, CP_HTP_VPH_LINE_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 1u);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB2_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB2_SEL_OFFSET, 1u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB2_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB2_OFST_OFFSET, 0x3f48u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB2_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x3f48u);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB2_OFST_OFFSET, 0x3f48u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB2_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x3f48u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_FINV_1_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_FINV_1_OFFSET, 0u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB2_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB2_PERIOD_OFFSET, 0x000dbf23u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_ASYNC_1_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x3020u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ASYNC_1_OFFSET, 0x3020u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB2_WINDOW_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB2_WINDOW_OFFSET, 1u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB2_WINDOW_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 1u);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB2_HSMODE_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB2_HSMODE_OFFSET, 0u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB2_HSPERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB2_HSPERIOD_OFFSET, 0x000dbf23u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB2_HSMODE_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB2_HSMODE_OFFSET, 0u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB2_HSMODE_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB2_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x000dbf23u);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB2_PERIOD_OFFSET, 0x800dbf23u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB2_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x800dbf23u);

    /* Candidate C: DMYVBB2, key table entry 1 (0x10f48bc={1,0,0}, 0x10f4934={0,0xdbf23,0,1},
     * 0x10f49d4={1,0x6df91,0}). The runtime key is not known statically. */
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB2_PERIOD_OFFSET, 0u) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB2_WINDOW_OFFSET, 0u) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB2_HSPERIOD_OFFSET, 0u) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB2_HSMODE_OFFSET, 0u) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB2_OFST_OFFSET, 0u) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB2_SEL_OFFSET, 0u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_VPH_LINE_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x3f48u);
    CHECK(cp_htp_read(&s, CP_HTP_VPH_LINE_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 1u);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB2_SEL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB2_SEL_OFFSET, 1u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB2_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB2_OFST_OFFSET, 0x3f48u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB2_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x3f48u);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB2_OFST_OFFSET, 0x3f48u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB2_OFST_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x3f48u);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_FINV_1_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_FINV_1_OFFSET, 0u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB2_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB2_PERIOD_OFFSET, 0x000dbf23u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_MTG_SYN_ASYNC_1_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x3020u);
    CHECK(cp_htp_write(&s, CP_HTP_MTG_SYN_ASYNC_1_OFFSET, 0x3020u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB2_WINDOW_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB2_WINDOW_OFFSET, 1u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB2_WINDOW_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 1u);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB2_HSMODE_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB2_HSMODE_OFFSET, 1u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB2_HSPERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB2_HSPERIOD_OFFSET, 0x6df91u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB2_HSMODE_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 1u);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB2_HSMODE_OFFSET, 1u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB2_HSMODE_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 1u);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB2_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x000dbf23u);
    CHECK(cp_htp_write(&s, CP_HTP_DMYVBB2_PERIOD_OFFSET, 0x800dbf23u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB2_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x800dbf23u);
    CHECK(cp_htp_read(&s, CP_HTP_DMYVBB2_HSPERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x6df91u);
    CHECK(cp_htp_read(&s, CP_HTP_VPH_LINE_PERIOD_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x800dbf23u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    for (unsigned i = 0; i < 26u; i++) {
        CHECK(s.r67[i] == 0u);
    }
}

static void test_r69_vfc(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_VFC_WINDOW_BASE == 0xf5411400u);
    CHECK(CP_HTP_VFC_WINDOW_SIZE == 0xcu);
    CHECK(CP_HTP_VFC_CONTROL_MASK == 0x03ff0701u);
    CHECK(CP_HTP_VFC_EN_MASK == 0x0000028du);
    CHECK(CP_HTP_VFC_RESET_MASK == 0x000003ffu);
    CHECK(CP_HTP_STROBE0000_OFFSET == 0xfa40u);
    CHECK(CP_HTP_STROBE0000_MASK == 0x1u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    /* Generic field masks; no claim about original CP values. */
    CHECK(cp_htp_write(&s, CP_HTP_VFC_CONTROL_OFFSET, 0x03ff0701u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_VFC_CONTROL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x03ff0701u);
    CHECK(cp_htp_write(&s, CP_HTP_VFC_CONTROL_OFFSET, 0x2u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_VFC_CONTROL_OFFSET, 0x800u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_VFC_CONTROL_OFFSET, 0x8000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_VFC_CONTROL_OFFSET, 0x04000000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_VFC_CONTROL_OFFSET, 0x80000000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_VFC_EN_OFFSET, 0x28du) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_VFC_EN_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x28du);
    CHECK(cp_htp_write(&s, CP_HTP_VFC_EN_OFFSET, 0x2u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_VFC_EN_OFFSET, 0x100u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_VFC_EN_OFFSET, 0x400u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_VFC_EN_OFFSET, 0x1000u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, CP_HTP_VFC_RESET_OFFSET, 0x3ffu) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_VFC_RESET_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x3ffu);
    CHECK(cp_htp_write(&s, CP_HTP_VFC_RESET_OFFSET, 0x400u) == CP_HTP_ERR_ACCESS);
    value = 0xfeedfaceu;
    CHECK(cp_htp_read(&s, CP_HTP_VFC_CONTROL_OFFSET - 4u, &value) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_VFC_RESET_OFFSET + 4u, &value) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, CP_HTP_VFC_CONTROL_OFFSET + 1u, &value) == CP_HTP_ERR_ACCESS);
    CHECK(value == 0xfeedfaceu);
    /* Candidate replay from the original code (#583, idx0 path), not a fresh actual:
     * ba0948 [10:8]<-0, ba08c0 bit0<-0, ba09fa [25:16] cleared, ba0b1c 0x3ff,
     * ba0a3a OR 0x001/0x200/0x080/0x004/0x008, then the b9b0cc/b9b0e0 strobes on MTG_SEL. */
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_STROBE0000_OFFSET, 0x2u) == CP_HTP_ERR_ACCESS);
#define R69(off, exp) do { \
        CHECK(cp_htp_read(&s, (off), &value) == CP_HTP_OK); \
        CHECK(value == (exp)); \
    } while (0)
#define W69(off, val) CHECK(cp_htp_write(&s, (off), (val)) == CP_HTP_OK)
    R69(CP_HTP_VFC_CONTROL_OFFSET, 0u); W69(CP_HTP_VFC_CONTROL_OFFSET, 0u); R69(CP_HTP_VFC_CONTROL_OFFSET, 0u);
    R69(CP_HTP_VFC_CONTROL_OFFSET, 0u); W69(CP_HTP_VFC_CONTROL_OFFSET, 0u); R69(CP_HTP_VFC_CONTROL_OFFSET, 0u);
    R69(CP_HTP_VFC_CONTROL_OFFSET, 0u); W69(CP_HTP_VFC_CONTROL_OFFSET, 0u); R69(CP_HTP_VFC_CONTROL_OFFSET, 0u);
    W69(CP_HTP_VFC_RESET_OFFSET, 0x3ffu); R69(CP_HTP_VFC_RESET_OFFSET, 0x3ffu);
    R69(CP_HTP_VFC_EN_OFFSET, 0x0u); W69(CP_HTP_VFC_EN_OFFSET, 0x1u); R69(CP_HTP_VFC_EN_OFFSET, 0x1u);
    R69(CP_HTP_VFC_EN_OFFSET, 0x1u); W69(CP_HTP_VFC_EN_OFFSET, 0x201u); R69(CP_HTP_VFC_EN_OFFSET, 0x201u);
    R69(CP_HTP_VFC_EN_OFFSET, 0x201u); W69(CP_HTP_VFC_EN_OFFSET, 0x281u); R69(CP_HTP_VFC_EN_OFFSET, 0x281u);
    R69(CP_HTP_VFC_EN_OFFSET, 0x281u); W69(CP_HTP_VFC_EN_OFFSET, 0x285u); R69(CP_HTP_VFC_EN_OFFSET, 0x285u);
    R69(CP_HTP_VFC_EN_OFFSET, 0x285u); W69(CP_HTP_VFC_EN_OFFSET, 0x28du); R69(CP_HTP_VFC_EN_OFFSET, 0x28du);
    R69(CP_HTP_STROBE0000_OFFSET, 0u); W69(CP_HTP_STROBE0000_OFFSET, 1u); R69(CP_HTP_STROBE0000_OFFSET, 1u);
    R69(CP_HTP_STROBE0000_OFFSET, 1u); W69(CP_HTP_STROBE0000_OFFSET, 0u); R69(CP_HTP_STROBE0000_OFFSET, 0u);
#undef R69
#undef W69
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(s.vfc[0] == 0u && s.vfc[1] == 0u && s.vfc[2] == 0u && s.strobe0000 == 0u);
}

static void test_r79_selector102_words(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    /* r79: opaque 32-bit words of the HTP selector-102 group (#662/#663); names/effects UNKNOWN. */
    CHECK(CP_HTP_WORD_0610_ADDRESS == 0xf5400610u);
    CHECK(CP_HTP_WORD_0610_OFFSET == 0x50u);
    CHECK(CP_HTP_WORD_0610_WINDOW_SIZE == 0x4u);
    CHECK(CP_HTP_WORD_0E10_ADDRESS == 0xf5400e10u);
    CHECK(CP_HTP_WORD_0E10_OFFSET == 0x850u);
    CHECK(CP_HTP_WORD_0E10_WINDOW_SIZE == 0x4u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_WORD_0610_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_WORD_0E10_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    /* Opaque storage: every bit writable and readable, no mask, no read-modify-write, no fixed read-back. */
#define R79WORD(off) do { \
        CHECK(cp_htp_write(&s, (off), 1u) == CP_HTP_OK); \
        CHECK(cp_htp_read(&s, (off), &value) == CP_HTP_OK); \
        CHECK(value == 1u); \
        CHECK(cp_htp_write(&s, (off), 0xffffffffu) == CP_HTP_OK); \
        CHECK(cp_htp_read(&s, (off), &value) == CP_HTP_OK); \
        CHECK(value == 0xffffffffu); \
        CHECK(cp_htp_write(&s, (off), 0xa5a55a5au) == CP_HTP_OK); \
        CHECK(cp_htp_read(&s, (off), &value) == CP_HTP_OK); \
        CHECK(value == 0xa5a55a5au); \
        CHECK(cp_htp_write(&s, (off), 0x80000000u) == CP_HTP_OK); \
        CHECK(cp_htp_read(&s, (off), &value) == CP_HTP_OK); \
        CHECK(value == 0x80000000u); \
        CHECK(cp_htp_write(&s, (off), 0u) == CP_HTP_OK); \
        CHECK(cp_htp_read(&s, (off), &value) == CP_HTP_OK); \
        CHECK(value == 0u); \
    } while (0)
    R79WORD(CP_HTP_WORD_0610_OFFSET);
    R79WORD(CP_HTP_WORD_0E10_OFFSET);
#undef R79WORD
    /* The two words and the VFC words are independent storages. */
    CHECK(cp_htp_write(&s, CP_HTP_WORD_0E10_OFFSET, 0x12345678u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_WORD_0610_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_VFC_CONTROL_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_WORD_0E10_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x12345678u);
    /* Neighbour words stay rejected by the core (the 4-byte windows reject them structurally as well). */
#define R79REJECT(off) do { \
        CHECK(cp_htp_read(&s, (off), &value) == CP_HTP_ERR_ACCESS); \
        CHECK(cp_htp_write(&s, (off), 0u) == CP_HTP_ERR_ACCESS); \
    } while (0)
    R79REJECT(0x4cu);
    R79REJECT(0x54u);
    R79REJECT(0x84cu);
    R79REJECT(0x854u);
#undef R79REJECT
    CHECK(cp_htp_read(&s, CP_HTP_WORD_0E10_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x12345678u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(s.word_0610 == 0u && s.word_0e10 == 0u);
}

static void test_r80_selector103_104_words(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_WORD_0620_ADDRESS == 0xf5400620u);
    CHECK(CP_HTP_WORD_0620_OFFSET == 0x60u);
    CHECK(CP_HTP_WORD_0620_WINDOW_SIZE == 0x4u);
    CHECK(CP_HTP_WORD_0630_ADDRESS == 0xf5400630u);
    CHECK(CP_HTP_WORD_0630_OFFSET == 0x70u);
    CHECK(CP_HTP_WORD_0630_WINDOW_SIZE == 0x4u);
    CHECK(CP_HTP_WORD_0E20_ADDRESS == 0xf5400e20u);
    CHECK(CP_HTP_WORD_0E20_OFFSET == 0x860u);
    CHECK(CP_HTP_WORD_0E20_WINDOW_SIZE == 0x4u);
    CHECK(CP_HTP_WORD_0E30_ADDRESS == 0xf5400e30u);
    CHECK(CP_HTP_WORD_0E30_OFFSET == 0x870u);
    CHECK(CP_HTP_WORD_0E30_WINDOW_SIZE == 0x4u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    /* All four are opaque full-width words. No actual selector-104 value is inferred. */
#define R80WORD(off) do { \
        CHECK(cp_htp_read(&s, (off), &value) == CP_HTP_OK); \
        CHECK(value == 0u); \
        CHECK(cp_htp_write(&s, (off), 1u) == CP_HTP_OK); \
        CHECK(cp_htp_read(&s, (off), &value) == CP_HTP_OK); \
        CHECK(value == 1u); \
        CHECK(cp_htp_write(&s, (off), 0xffffffffu) == CP_HTP_OK); \
        CHECK(cp_htp_read(&s, (off), &value) == CP_HTP_OK); \
        CHECK(value == 0xffffffffu); \
        CHECK(cp_htp_write(&s, (off), 0xa5a55a5au) == CP_HTP_OK); \
        CHECK(cp_htp_read(&s, (off), &value) == CP_HTP_OK); \
        CHECK(value == 0xa5a55a5au); \
        CHECK(cp_htp_write(&s, (off), 0x80000000u) == CP_HTP_OK); \
        CHECK(cp_htp_read(&s, (off), &value) == CP_HTP_OK); \
        CHECK(value == 0x80000000u); \
        CHECK(cp_htp_write(&s, (off), 0u) == CP_HTP_OK); \
        CHECK(cp_htp_read(&s, (off), &value) == CP_HTP_OK); \
        CHECK(value == 0u); \
    } while (0)
    R80WORD(CP_HTP_WORD_0620_OFFSET);
    R80WORD(CP_HTP_WORD_0630_OFFSET);
    R80WORD(CP_HTP_WORD_0E20_OFFSET);
    R80WORD(CP_HTP_WORD_0E30_OFFSET);
#undef R80WORD
    CHECK(cp_htp_write(&s, CP_HTP_WORD_0E20_OFFSET, 0x12345678u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_WORD_0620_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_WORD_0E30_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_WORD_0630_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_WORD_0E10_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_WORD_0E20_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x12345678u);
#define R80REJECT(off) do { \
        CHECK(cp_htp_read(&s, (off), &value) == CP_HTP_ERR_ACCESS); \
        CHECK(cp_htp_write(&s, (off), 0u) == CP_HTP_ERR_ACCESS); \
    } while (0)
    R80REJECT(0x5cu);
    R80REJECT(0x64u);
    R80REJECT(0x6cu);
    R80REJECT(0x74u);
    R80REJECT(0x85cu);
    R80REJECT(0x864u);
    R80REJECT(0x86cu);
    R80REJECT(0x874u);
#undef R80REJECT
    CHECK(cp_htp_read(&s, CP_HTP_WORD_0E20_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x12345678u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(s.word_0620 == 0u && s.word_0630 == 0u && s.word_0e20 == 0u && s.word_0e30 == 0u);
}

static void test_r104_selector118_words(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_WORD_04F4_ADDRESS == 0xf54004f4u);
    CHECK(CP_HTP_WORD_04F4_WINDOW_SIZE == 0x4u);
    CHECK(CP_HTP_WORD_0CF4_ADDRESS == 0xf5400cf4u);
    CHECK(CP_HTP_WORD_0CF4_OFFSET == 0x734u);
    CHECK(CP_HTP_WORD_0CF4_WINDOW_SIZE == 0x4u);
    /* Signed geometry: 0xf54004f4 - CP_HTP_WINDOW_BASE is -0xcc (below the base); the unsigned form is never a key. */
    CHECK((int64_t)CP_HTP_WORD_04F4_ADDRESS - (int64_t)CP_HTP_WINDOW_BASE == -0xcc);
    CHECK((int64_t)CP_HTP_WORD_0CF4_ADDRESS - (int64_t)CP_HTP_WINDOW_BASE == 0x734);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    /* Opaque full-width words, addressed exactly as the companion device dispatches them. */
#define R104WORD(addr) do { \
        CHECK(cp_htp_read(&s, (addr), &value) == CP_HTP_OK); \
        CHECK(value == 0u); \
        CHECK(cp_htp_write(&s, (addr), 1u) == CP_HTP_OK); \
        CHECK(cp_htp_read(&s, (addr), &value) == CP_HTP_OK); \
        CHECK(value == 1u); \
        CHECK(cp_htp_write(&s, (addr), 4u) == CP_HTP_OK); \
        CHECK(cp_htp_read(&s, (addr), &value) == CP_HTP_OK); \
        CHECK(value == 4u); \
        CHECK(cp_htp_write(&s, (addr), 16u) == CP_HTP_OK); \
        CHECK(cp_htp_read(&s, (addr), &value) == CP_HTP_OK); \
        CHECK(value == 16u); \
        CHECK(cp_htp_write(&s, (addr), 0xffffffffu) == CP_HTP_OK); \
        CHECK(cp_htp_read(&s, (addr), &value) == CP_HTP_OK); \
        CHECK(value == 0xffffffffu); \
        CHECK(cp_htp_write(&s, (addr), 0xa5a55a5au) == CP_HTP_OK); \
        CHECK(cp_htp_read(&s, (addr), &value) == CP_HTP_OK); \
        CHECK(value == 0xa5a55a5au); \
        CHECK(cp_htp_write(&s, (addr), 0x80000000u) == CP_HTP_OK); \
        CHECK(cp_htp_read(&s, (addr), &value) == CP_HTP_OK); \
        CHECK(value == 0x80000000u); \
        CHECK(cp_htp_write(&s, (addr), 0u) == CP_HTP_OK); \
        CHECK(cp_htp_read(&s, (addr), &value) == CP_HTP_OK); \
        CHECK(value == 0u); \
    } while (0)
    R104WORD(CP_HTP_WORD_04F4_ADDRESS);
    CHECK(CP_HTP_WORD_04F8_ADDRESS == 0xf54004f8u && CP_HTP_WORD_04F8_WINDOW_SIZE == 4u);
    CHECK(CP_HTP_WORD_04F0_ADDRESS == 0xf54004f0u && CP_HTP_WORD_04F0_WINDOW_SIZE == 4u);
    CHECK(CP_HTP_WORD_0CF0_ADDRESS == 0xf5400cf0u && CP_HTP_WORD_0CF0_WINDOW_SIZE == 4u);
    CHECK(CP_HTP_WORD_0CF0_OFFSET == 0x730u);
    R104WORD(CP_HTP_WORD_0CF4_OFFSET);
    R104WORD(CP_HTP_WORD_04F8_ADDRESS);
    R104WORD(CP_HTP_WORD_0CF0_OFFSET);
    R104WORD(CP_HTP_WORD_04F0_ADDRESS);
#undef R104WORD
    /* The two words are independent of each other and of the selector-102..104 words. */
    CHECK(cp_htp_write(&s, CP_HTP_WORD_04F4_ADDRESS, 0x12345678u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_WORD_0CF4_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_WORD_0CF4_OFFSET, 0x87654321u) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_WORD_04F8_ADDRESS, 0x003c0014u) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_WORD_0CF0_OFFSET, 0x80000001u) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, CP_HTP_WORD_04F0_ADDRESS, 0x40000004u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_WORD_04F4_ADDRESS, &value) == CP_HTP_OK);
    CHECK(value == 0x12345678u);
    CHECK(cp_htp_read(&s, CP_HTP_WORD_0610_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_WORD_0E10_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_WORD_0620_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_WORD_0630_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_WORD_0E20_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_WORD_0E30_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0u);
#define R104REJECT(off) do { \
        CHECK(cp_htp_read(&s, (off), &value) == CP_HTP_ERR_ACCESS); \
        CHECK(cp_htp_write(&s, (off), 0u) == CP_HTP_ERR_ACCESS); \
    } while (0)
    /* Low words never dispatch by wrapped offsets; high words never dispatch by address. */
    R104REJECT(0xffffff30u);
    R104REJECT(0xffffff34u);
    R104REJECT(0xffffff38u);
    R104REJECT(0x72cu);
    R104REJECT(0x738u);
    R104REJECT(0xf54004ecu);
    R104REJECT(0xf54004fcu);
    R104REJECT(0xf5400544u);
    R104REJECT(0x784u);
    R104REJECT(0x731u);
    R104REJECT(0xf54004f2u);
    R104REJECT(0xf54004f9u);
    R104REJECT((uint32_t)(CP_HTP_WORD_0CF4_ADDRESS - 4u));
    R104REJECT((uint32_t)(CP_HTP_WORD_0CF4_ADDRESS + 4u));
#undef R104REJECT
    CHECK(cp_htp_read(&s, CP_HTP_WORD_04F4_ADDRESS, &value) == CP_HTP_OK);
    CHECK(value == 0x12345678u);
    CHECK(cp_htp_read(&s, CP_HTP_WORD_0CF4_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x87654321u);
    CHECK(cp_htp_read(&s, CP_HTP_WORD_04F8_ADDRESS, &value) == CP_HTP_OK && value == 0x003c0014u);
    CHECK(cp_htp_read(&s, CP_HTP_WORD_0CF0_OFFSET, &value) == CP_HTP_OK && value == 0x80000001u);
    CHECK(cp_htp_read(&s, CP_HTP_WORD_04F0_ADDRESS, &value) == CP_HTP_OK && value == 0x40000004u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(s.word_04f4 == 0u && s.word_0cf4 == 0u);
    CHECK(s.word_04f8 == 0u && s.word_0cf0 == 0u && s.word_04f0 == 0u);
}

static void test_r107_selector1_words(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_WORD_0600_ADDRESS == 0xf5400600u);
    CHECK(CP_HTP_WORD_0600_OFFSET == 0x40u);
    CHECK(CP_HTP_WORD_0600_WINDOW_SIZE == 0x4u);
    CHECK(CP_HTP_WORD_0E00_ADDRESS == 0xf5400e00u);
    CHECK(CP_HTP_WORD_0E00_OFFSET == 0x840u);
    CHECK(CP_HTP_WORD_0E00_WINDOW_SIZE == 0x4u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
#define R107WORD(off) do { \
        CHECK(cp_htp_read(&s, (off), &value) == CP_HTP_OK); \
        CHECK(value == 0u); \
        CHECK(cp_htp_write(&s, (off), 1u) == CP_HTP_OK); \
        CHECK(cp_htp_read(&s, (off), &value) == CP_HTP_OK); \
        CHECK(value == 1u); \
        CHECK(cp_htp_write(&s, (off), 0x10u) == CP_HTP_OK); \
        CHECK(cp_htp_read(&s, (off), &value) == CP_HTP_OK); \
        CHECK(value == 0x10u); \
        CHECK(cp_htp_write(&s, (off), 0x100u) == CP_HTP_OK); \
        CHECK(cp_htp_read(&s, (off), &value) == CP_HTP_OK); \
        CHECK(value == 0x100u); \
        CHECK(cp_htp_write(&s, (off), 0x400u) == CP_HTP_OK); \
        CHECK(cp_htp_read(&s, (off), &value) == CP_HTP_OK); \
        CHECK(value == 0x400u); \
        CHECK(cp_htp_write(&s, (off), 0x1000u) == CP_HTP_OK); \
        CHECK(cp_htp_read(&s, (off), &value) == CP_HTP_OK); \
        CHECK(value == 0x1000u); \
    } while (0)
    R107WORD(CP_HTP_WORD_0600_OFFSET);
    R107WORD(CP_HTP_WORD_0E00_OFFSET);
#undef R107WORD
    CHECK(cp_htp_write(&s, CP_HTP_WORD_0600_OFFSET, 0x12345678u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_WORD_0E00_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x1000u);
    CHECK(cp_htp_write(&s, CP_HTP_WORD_0E00_OFFSET, 0x87654321u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_WORD_0600_OFFSET, &value) == CP_HTP_OK);
    CHECK(value == 0x12345678u);
#define R107REJECT(off) do { \
        CHECK(cp_htp_read(&s, (off), &value) == CP_HTP_ERR_ACCESS); \
        CHECK(cp_htp_write(&s, (off), 0u) == CP_HTP_ERR_ACCESS); \
    } while (0)
    R107REJECT(0x3cu);
    R107REJECT(0x44u);
    R107REJECT(0x83cu);
    R107REJECT(0x844u);
#undef R107REJECT
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(s.word_0600 == 0u && s.word_0e00 == 0u);
}

static void test_r130_selector19_words(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_WORD_08D0_ADDRESS == 0xf54008d0u);
    CHECK(CP_HTP_WORD_08D0_OFFSET == 0x310u);
    CHECK(CP_HTP_WORD_08D0_WINDOW_SIZE == 0x4u);
    CHECK(CP_HTP_WORD_00D0_ADDRESS == 0xf54000d0u);
    CHECK(CP_HTP_WORD_00D0_WINDOW_SIZE == 0x4u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_WORD_08D0_OFFSET, &value) == CP_HTP_OK && value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_WORD_00D0_ADDRESS, &value) == CP_HTP_OK && value == 0u);
#define R130WORD(off) do { \
        CHECK(cp_htp_write(&s, (off), 1u) == CP_HTP_OK); \
        CHECK(cp_htp_read(&s, (off), &value) == CP_HTP_OK && value == 1u); \
        CHECK(cp_htp_write(&s, (off), 4u) == CP_HTP_OK); \
        CHECK(cp_htp_read(&s, (off), &value) == CP_HTP_OK && value == 4u); \
        CHECK(cp_htp_write(&s, (off), UINT32_MAX) == CP_HTP_OK); \
        CHECK(cp_htp_read(&s, (off), &value) == CP_HTP_OK && value == UINT32_MAX); \
        CHECK(cp_htp_write(&s, (off), 0u) == CP_HTP_OK); \
        CHECK(cp_htp_read(&s, (off), &value) == CP_HTP_OK && value == 0u); \
    } while (0)
    R130WORD(CP_HTP_WORD_08D0_OFFSET);
    R130WORD(CP_HTP_WORD_00D0_ADDRESS);
#undef R130WORD
    CHECK(cp_htp_write(&s, CP_HTP_WORD_08D0_OFFSET, 0x12345678u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_WORD_00D0_ADDRESS, &value) == CP_HTP_OK && value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_WORD_00D0_ADDRESS, 0x9abcdef0u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_WORD_08D0_OFFSET, &value) == CP_HTP_OK && value == 0x12345678u);
    CHECK(cp_htp_read(&s, CP_HTP_WORD_00D0_ADDRESS, &value) == CP_HTP_OK && value == 0x9abcdef0u);
#define R130REJECT(off) do { \
        CHECK(cp_htp_read(&s, (off), &value) == CP_HTP_ERR_ACCESS); \
        CHECK(cp_htp_write(&s, (off), 0u) == CP_HTP_ERR_ACCESS); \
    } while (0)
    R130REJECT(0x30cu);
    R130REJECT(0x314u);
    R130REJECT(0xf54008ccu);
    R130REJECT(0xf54008d4u);
    R130REJECT(0xf54000ccu);
    R130REJECT(0xf54000d4u);
    R130REJECT(0xf54008d0u);
    /* r134 maps core key 0xd0 (0xf5400690, TBH selector 151); replaced by unmapped 0x1000. */
    R130REJECT(0x1000u);
#undef R130REJECT
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(s.word_08d0 == 0u && s.word_00d0 == 0u);
}

static void test_r131_selector93_words(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_WORD_0810_ADDRESS == 0xf5400810u);
    CHECK(CP_HTP_WORD_0810_OFFSET == 0x250u);
    CHECK(CP_HTP_WORD_0810_WINDOW_SIZE == 0x4u);
    CHECK(CP_HTP_WORD_0010_ADDRESS == 0xf5400010u);
    CHECK(CP_HTP_WORD_0010_WINDOW_SIZE == 0x4u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_WORD_0810_OFFSET, &value) == CP_HTP_OK && value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_WORD_0010_ADDRESS, &value) == CP_HTP_OK && value == 0u);
#define R131WORD(off) do { \
        CHECK(cp_htp_write(&s, (off), 1u) == CP_HTP_OK); \
        CHECK(cp_htp_read(&s, (off), &value) == CP_HTP_OK && value == 1u); \
        CHECK(cp_htp_write(&s, (off), 0x10u) == CP_HTP_OK); \
        CHECK(cp_htp_read(&s, (off), &value) == CP_HTP_OK && value == 0x10u); \
        CHECK(cp_htp_write(&s, (off), 0x100u) == CP_HTP_OK); \
        CHECK(cp_htp_read(&s, (off), &value) == CP_HTP_OK && value == 0x100u); \
        CHECK(cp_htp_write(&s, (off), 0x400u) == CP_HTP_OK); \
        CHECK(cp_htp_read(&s, (off), &value) == CP_HTP_OK && value == 0x400u); \
        CHECK(cp_htp_write(&s, (off), UINT32_MAX) == CP_HTP_OK); \
        CHECK(cp_htp_read(&s, (off), &value) == CP_HTP_OK && value == UINT32_MAX); \
        CHECK(cp_htp_write(&s, (off), 0u) == CP_HTP_OK); \
        CHECK(cp_htp_read(&s, (off), &value) == CP_HTP_OK && value == 0u); \
    } while (0)
    R131WORD(CP_HTP_WORD_0810_OFFSET);
    R131WORD(CP_HTP_WORD_0010_ADDRESS);
#undef R131WORD
    CHECK(cp_htp_write(&s, CP_HTP_WORD_0810_OFFSET, 0x12345678u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_WORD_0010_ADDRESS, &value) == CP_HTP_OK && value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_WORD_0010_ADDRESS, 0x9abcdef0u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_WORD_0810_OFFSET, &value) == CP_HTP_OK && value == 0x12345678u);
    CHECK(cp_htp_read(&s, CP_HTP_WORD_0010_ADDRESS, &value) == CP_HTP_OK && value == 0x9abcdef0u);
#define R131REJECT(off) do { \
        CHECK(cp_htp_read(&s, (off), &value) == CP_HTP_ERR_ACCESS); \
        CHECK(cp_htp_write(&s, (off), 0u) == CP_HTP_ERR_ACCESS); \
    } while (0)
    R131REJECT(0x24cu);
    R131REJECT(0x254u);
    R131REJECT(0xf540080cu);
    R131REJECT(0xf5400814u);
    R131REJECT(0xf540000cu);
    R131REJECT(0xf5400014u);
    R131REJECT(0xf5400810u);
    R131REJECT(0x1010u);
#undef R131REJECT
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(s.word_0810 == 0u && s.word_0010 == 0u);
}

static void test_r132_selector21_words(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_WORD_0840_ADDRESS == 0xf5400840u);
    CHECK(CP_HTP_WORD_0840_OFFSET == 0x280u);
    CHECK(CP_HTP_WORD_0840_WINDOW_SIZE == 0x4u);
    CHECK(CP_HTP_WORD_0040_ADDRESS == 0xf5400040u);
    CHECK(CP_HTP_WORD_0040_WINDOW_SIZE == 0x4u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_WORD_0840_OFFSET, &value) == CP_HTP_OK && value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_WORD_0040_ADDRESS, &value) == CP_HTP_OK && value == 0u);
#define R132WORD(off) do { \
        CHECK(cp_htp_write(&s, (off), 1u) == CP_HTP_OK); \
        CHECK(cp_htp_read(&s, (off), &value) == CP_HTP_OK && value == 1u); \
        CHECK(cp_htp_write(&s, (off), 4u) == CP_HTP_OK); \
        CHECK(cp_htp_read(&s, (off), &value) == CP_HTP_OK && value == 4u); \
        CHECK(cp_htp_write(&s, (off), 0x10u) == CP_HTP_OK); \
        CHECK(cp_htp_read(&s, (off), &value) == CP_HTP_OK && value == 0x10u); \
        CHECK(cp_htp_write(&s, (off), UINT32_MAX) == CP_HTP_OK); \
        CHECK(cp_htp_read(&s, (off), &value) == CP_HTP_OK && value == UINT32_MAX); \
        CHECK(cp_htp_write(&s, (off), 0u) == CP_HTP_OK); \
        CHECK(cp_htp_read(&s, (off), &value) == CP_HTP_OK && value == 0u); \
    } while (0)
    R132WORD(CP_HTP_WORD_0840_OFFSET);
    R132WORD(CP_HTP_WORD_0040_ADDRESS);
#undef R132WORD
    CHECK(cp_htp_write(&s, CP_HTP_WORD_0840_OFFSET, 0x12345678u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_WORD_0040_ADDRESS, &value) == CP_HTP_OK && value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_WORD_0040_ADDRESS, 0x9abcdef0u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_WORD_0840_OFFSET, &value) == CP_HTP_OK && value == 0x12345678u);
    CHECK(cp_htp_read(&s, CP_HTP_WORD_0040_ADDRESS, &value) == CP_HTP_OK && value == 0x9abcdef0u);
#define R132REJECT(off) do { \
        CHECK(cp_htp_read(&s, (off), &value) == CP_HTP_ERR_ACCESS); \
        CHECK(cp_htp_write(&s, (off), 0u) == CP_HTP_ERR_ACCESS); \
    } while (0)
    R132REJECT(0x27cu);
    R132REJECT(0x284u);
    R132REJECT(0xf540083cu);
    R132REJECT(0xf5400844u);
    R132REJECT(0xf540003cu);
    R132REJECT(0xf5400044u);
    R132REJECT(0xf5400840u);
    R132REJECT(0x1280u);
#undef R132REJECT
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(s.word_0840 == 0u && s.word_0040 == 0u);
}

static void test_r133_selector22_words(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_WORD_0850_ADDRESS == 0xf5400850u);
    CHECK(CP_HTP_WORD_0850_OFFSET == 0x290u);
    CHECK(CP_HTP_WORD_0850_WINDOW_SIZE == 0x4u);
    CHECK(CP_HTP_WORD_0050_ADDRESS == 0xf5400050u);
    CHECK(CP_HTP_WORD_0050_WINDOW_SIZE == 0x4u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_WORD_0850_OFFSET, &value) == CP_HTP_OK && value == 0u);
    CHECK(cp_htp_read(&s, CP_HTP_WORD_0050_ADDRESS, &value) == CP_HTP_OK && value == 0u);
#define R133WORD(off) do { \
        CHECK(cp_htp_write(&s, (off), 1u) == CP_HTP_OK); \
        CHECK(cp_htp_read(&s, (off), &value) == CP_HTP_OK && value == 1u); \
        CHECK(cp_htp_write(&s, (off), 4u) == CP_HTP_OK); \
        CHECK(cp_htp_read(&s, (off), &value) == CP_HTP_OK && value == 4u); \
        CHECK(cp_htp_write(&s, (off), 0x10u) == CP_HTP_OK); \
        CHECK(cp_htp_read(&s, (off), &value) == CP_HTP_OK && value == 0x10u); \
        CHECK(cp_htp_write(&s, (off), UINT32_MAX) == CP_HTP_OK); \
        CHECK(cp_htp_read(&s, (off), &value) == CP_HTP_OK && value == UINT32_MAX); \
        CHECK(cp_htp_write(&s, (off), 0u) == CP_HTP_OK); \
        CHECK(cp_htp_read(&s, (off), &value) == CP_HTP_OK && value == 0u); \
    } while (0)
    R133WORD(CP_HTP_WORD_0850_OFFSET);
    R133WORD(CP_HTP_WORD_0050_ADDRESS);
#undef R133WORD
    CHECK(cp_htp_write(&s, CP_HTP_WORD_0850_OFFSET, 0x12345678u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_WORD_0050_ADDRESS, &value) == CP_HTP_OK && value == 0u);
    CHECK(cp_htp_write(&s, CP_HTP_WORD_0050_ADDRESS, 0x9abcdef0u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, CP_HTP_WORD_0850_OFFSET, &value) == CP_HTP_OK && value == 0x12345678u);
    CHECK(cp_htp_read(&s, CP_HTP_WORD_0050_ADDRESS, &value) == CP_HTP_OK && value == 0x9abcdef0u);
#define R133REJECT(off) do { \
        CHECK(cp_htp_read(&s, (off), &value) == CP_HTP_ERR_ACCESS); \
        CHECK(cp_htp_write(&s, (off), 0u) == CP_HTP_ERR_ACCESS); \
    } while (0)
    R133REJECT(0x28cu);
    R133REJECT(0x294u);
    R133REJECT(0xf540084cu);
    R133REJECT(0xf5400854u);
    R133REJECT(0xf540004cu);
    R133REJECT(0xf5400054u);
    R133REJECT(0xf5400850u);
    R133REJECT(0x1290u);
#undef R133REJECT
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(s.word_0850 == 0u && s.word_0050 == 0u);
}

static void test_r136_bfi_words(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_R136_WORD_COUNT == 70u && CP_HTP_R136_BANK_COUNT == 3u && CP_HTP_R136_BANK_SLOTS == 31u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_r136_index(0xf5410aa4u) < 0 && cp_htp_r136_index(0xf5410bc0u) < 0);
    CHECK(cp_htp_r136_words[0].key == CP_HTP_R136_BASE_ADDRESS && cp_htp_r136_index(CP_HTP_R136_BASE_ADDRESS) == 0);
    for (unsigned i = 0; i < CP_HTP_R136_WORD_COUNT; i++) {
        uint32_t key = cp_htp_r136_words[i].key;
        CHECK(key == CP_HTP_R136_BASE_ADDRESS + 4u * i);
        CHECK(cp_htp_r136_index(key) == (int)i);
        CHECK(cp_htp_read(&s, key, &value) == CP_HTP_OK && value == 0u);
        CHECK(cp_htp_write(&s, key, 0x100u + i) == CP_HTP_OK);
        CHECK(cp_htp_read(&s, key, &value) == CP_HTP_OK && value == 0x100u + i);
    }
    /* the second TBH table performs BFI read-modify-write: the model keeps the other bits intact */
    CHECK(cp_htp_write(&s, 0xf5410aa8u, 0x0u) == CP_HTP_OK);
    CHECK(cp_htp_write(&s, 0xf5410aa8u, 0x3fu) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, 0xf5410aa8u, &value) == CP_HTP_OK && value == 0x3fu);
    CHECK(cp_htp_write(&s, 0xf5410aa8u, 0x30000u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, 0xf5410aa8u, &value) == CP_HTP_OK && value == 0x30000u);
    /* words just outside the region stay rejected */
    CHECK(cp_htp_read(&s, 0xf5410aa4u, &value) == CP_HTP_ERR_ACCESS);
    /* 0xf5410bc0 belongs to the r128 JPEG_IEC window; its host-side read semantics are
     * covered by the r128 tests, so only the region boundary index is asserted here. */
    CHECK(cp_htp_r136_index(0xf5410bc0u) < 0);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    for (unsigned i = 0; i < CP_HTP_R136_WORD_COUNT; i++) {
        CHECK(s.r136[i] == 0u);
    }
}

static void test_r138_descriptor_words(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_R138_WORD_COUNT == 4u && CP_HTP_R138_BANK_COUNT == 1u && CP_HTP_R138_BANK_SLOTS == 4u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_r138_index(0xf3410ffcu) < 0 && cp_htp_r138_index(0xf3411004u) < 0);
    CHECK(cp_htp_r138_index(0xf341100cu) < 0 && cp_htp_r138_index(0xf3411014u) < 0);
    CHECK(cp_htp_r138_index(0xf341101cu) < 0 && cp_htp_r138_index(0xf3411480u) < 0);
    for (unsigned i = 0; i < CP_HTP_R138_WORD_COUNT; i++) {
        uint32_t key = cp_htp_r138_words[i].key;
        CHECK(key == CP_HTP_R138_BASE_ADDRESS + 8u * i);
        CHECK(cp_htp_r138_index(key) == (int)i);
        if (i) {
            CHECK(cp_htp_r138_words[i - 1u].key < key);
        }
        CHECK(cp_htp_read(&s, key, &value) == CP_HTP_OK && value == 0u);
        CHECK(cp_htp_write(&s, key, 0x500000u + i) == CP_HTP_OK);
        CHECK(cp_htp_read(&s, key, &value) == CP_HTP_OK && value == 0x500000u + i);
    }
    /* CP-side nibble RMW at the observed fault word preserves all other bits. */
    CHECK(cp_htp_write(&s, 0xf3411008u, 0x00a00000u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, 0xf3411008u, &value) == CP_HTP_OK && value == 0x00a00000u);
    CHECK(cp_htp_read(&s, 0xf3411004u, &value) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, 0xf3411014u, 1u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, 0xf3411480u, &value) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    for (unsigned i = 0; i < CP_HTP_R138_WORD_COUNT; i++) {
        CHECK(s.r138[i] == 0u);
    }
}

static void test_r142_descriptor_words(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_R142_WORD_COUNT == 4u && CP_HTP_R142_BANK_COUNT == 1u && CP_HTP_R142_BANK_SLOTS == 4u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_r142_index(0xf3510ffcu) < 0 && cp_htp_r142_index(0xf3511004u) < 0);
    CHECK(cp_htp_r142_index(0xf351100cu) < 0 && cp_htp_r142_index(0xf3511014u) < 0);
    CHECK(cp_htp_r142_index(0xf351101cu) < 0 && cp_htp_r142_index(0xf3511480u) < 0);
    for (unsigned i = 0; i < CP_HTP_R142_WORD_COUNT; i++) {
        uint32_t key = cp_htp_r142_words[i].key;
        CHECK(key == CP_HTP_R142_BASE_ADDRESS + 8u * i);
        CHECK(cp_htp_r142_index(key) == (int)i);
        if (i) {
            CHECK(cp_htp_r142_words[i - 1u].key < key);
        }
        CHECK(cp_htp_read(&s, key, &value) == CP_HTP_OK && value == 0u);
        CHECK(cp_htp_write(&s, key, 0x500000u + i) == CP_HTP_OK);
        CHECK(cp_htp_read(&s, key, &value) == CP_HTP_OK && value == 0x500000u + i);
    }
    /* CP-side nibble RMW at the observed fault word preserves all other bits. */
    CHECK(cp_htp_write(&s, 0xf3511008u, 0x00a00000u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, 0xf3511008u, &value) == CP_HTP_OK && value == 0x00a00000u);
    CHECK(cp_htp_read(&s, 0xf3511004u, &value) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, 0xf3511014u, 1u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, 0xf3511480u, &value) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    for (unsigned i = 0; i < CP_HTP_R142_WORD_COUNT; i++) {
        CHECK(s.r142[i] == 0u);
    }
}

static void test_r144_descriptor_words(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_R144_WORD_COUNT == 4u && CP_HTP_R144_BANK_COUNT == 1u && CP_HTP_R144_BANK_SLOTS == 4u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_r144_index(0xf3c10ffcu) < 0 && cp_htp_r144_index(0xf3c11004u) < 0);
    CHECK(cp_htp_r144_index(0xf3c1100cu) < 0 && cp_htp_r144_index(0xf3c11014u) < 0);
    CHECK(cp_htp_r144_index(0xf3c1101cu) < 0 && cp_htp_r144_index(0xf3c11480u) < 0);
    for (unsigned i = 0; i < CP_HTP_R144_WORD_COUNT; i++) {
        uint32_t key = cp_htp_r144_words[i].key;
        CHECK(key == CP_HTP_R144_BASE_ADDRESS + 8u * i);
        CHECK(cp_htp_r144_index(key) == (int)i);
        if (i) {
            CHECK(cp_htp_r144_words[i - 1u].key < key);
        }
        CHECK(cp_htp_read(&s, key, &value) == CP_HTP_OK && value == 0u);
        CHECK(cp_htp_write(&s, key, 0x500000u + i) == CP_HTP_OK);
        CHECK(cp_htp_read(&s, key, &value) == CP_HTP_OK && value == 0x500000u + i);
    }
    /* CP-side nibble RMW at the observed fault word preserves all other bits. */
    CHECK(cp_htp_write(&s, 0xf3c11008u, 0x00a00000u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, 0xf3c11008u, &value) == CP_HTP_OK && value == 0x00a00000u);
    CHECK(cp_htp_read(&s, 0xf3c11004u, &value) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, 0xf3c11014u, 1u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, 0xf3c11480u, &value) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    for (unsigned i = 0; i < CP_HTP_R144_WORD_COUNT; i++) {
        CHECK(s.r144[i] == 0u);
    }
}

static void test_r145_descriptor_words(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_R145_WORD_COUNT == 4u && CP_HTP_R145_BANK_COUNT == 1u && CP_HTP_R145_BANK_SLOTS == 4u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_r145_index(0xf3821ffcu) < 0 && cp_htp_r145_index(0xf3822004u) < 0);
    CHECK(cp_htp_r145_index(0xf382200cu) < 0 && cp_htp_r145_index(0xf3822014u) < 0);
    CHECK(cp_htp_r145_index(0xf382201cu) < 0 && cp_htp_r145_index(0xf3822400u) < 0);
    for (unsigned i = 0; i < CP_HTP_R145_WORD_COUNT; i++) {
        uint32_t key = cp_htp_r145_words[i].key;
        CHECK(key == CP_HTP_R145_BASE_ADDRESS + 8u * i);
        CHECK(cp_htp_r145_index(key) == (int)i);
        if (i) {
            CHECK(cp_htp_r145_words[i - 1u].key < key);
        }
        CHECK(cp_htp_read(&s, key, &value) == CP_HTP_OK && value == 0u);
        CHECK(cp_htp_write(&s, key, 0x500000u + i) == CP_HTP_OK);
        CHECK(cp_htp_read(&s, key, &value) == CP_HTP_OK && value == 0x500000u + i);
    }
    /* CP-side nibble RMW at the observed fault word preserves all other bits. */
    CHECK(cp_htp_write(&s, 0xf3822008u, 0x00a00000u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, 0xf3822008u, &value) == CP_HTP_OK && value == 0x00a00000u);
    CHECK(cp_htp_read(&s, 0xf3822004u, &value) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, 0xf3822014u, 1u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, 0xf3822400u, &value) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    for (unsigned i = 0; i < CP_HTP_R145_WORD_COUNT; i++) {
        CHECK(s.r145[i] == 0u);
    }
}

static void test_r149_descriptor_words(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_R149_WORD_COUNT == 4u && CP_HTP_R149_BANK_COUNT == 1u && CP_HTP_R149_BANK_SLOTS == 4u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_r149_index(0xf3921ffcu) < 0 && cp_htp_r149_index(0xf3922004u) < 0);
    CHECK(cp_htp_r149_index(0xf392200cu) < 0 && cp_htp_r149_index(0xf3922014u) < 0);
    CHECK(cp_htp_r149_index(0xf392201cu) < 0);
    for (uint32_t addr = 0xf3922200u; addr <= 0xf3922400u; addr += 0x80u) {
        CHECK(cp_htp_r149_index(addr) < 0);
    }
    for (unsigned i = 0; i < CP_HTP_R149_WORD_COUNT; i++) {
        uint32_t key = cp_htp_r149_words[i].key;
        CHECK(key == CP_HTP_R149_BASE_ADDRESS + 8u * i);
        CHECK(cp_htp_r149_index(key) == (int)i);
        if (i) {
            CHECK(cp_htp_r149_words[i - 1u].key < key);
        }
        CHECK(cp_htp_read(&s, key, &value) == CP_HTP_OK && value == 0u);
        CHECK(cp_htp_write(&s, key, 0x500000u + i) == CP_HTP_OK);
        CHECK(cp_htp_read(&s, key, &value) == CP_HTP_OK && value == 0x500000u + i);
    }
    /* CP-side nibble RMW at the observed fault word preserves all other bits. */
    CHECK(cp_htp_write(&s, 0xf3922008u, 0x00a00000u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, 0xf3922008u, &value) == CP_HTP_OK && value == 0x00a00000u);
    CHECK(cp_htp_read(&s, 0xf3922004u, &value) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, 0xf3922014u, 1u) == CP_HTP_ERR_ACCESS);
    for (uint32_t addr = 0xf3922200u; addr <= 0xf3922400u; addr += 0x80u) {
        CHECK(cp_htp_read(&s, addr, &value) == CP_HTP_ERR_ACCESS);
    }
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    for (unsigned i = 0; i < CP_HTP_R149_WORD_COUNT; i++) {
        CHECK(s.r149[i] == 0u);
    }
}

static void test_r151_descriptor_words(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_R151_WORD_COUNT == 4u && CP_HTP_R151_BANK_COUNT == 1u && CP_HTP_R151_BANK_SLOTS == 4u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_r151_index(0xf3c21ffcu) < 0 && cp_htp_r151_index(0xf3c22004u) < 0);
    CHECK(cp_htp_r151_index(0xf3c2200cu) < 0 && cp_htp_r151_index(0xf3c22014u) < 0);
    CHECK(cp_htp_r151_index(0xf3c2201cu) < 0);
    for (uint32_t addr = 0xf3c22200u; addr <= 0xf3c22400u; addr += 0x200u) {
        CHECK(cp_htp_r151_index(addr) < 0);
    }
    for (unsigned i = 0; i < CP_HTP_R151_WORD_COUNT; i++) {
        uint32_t key = cp_htp_r151_words[i].key;
        CHECK(key == CP_HTP_R151_BASE_ADDRESS + 8u * i);
        CHECK(cp_htp_r151_index(key) == (int)i);
        if (i) {
            CHECK(cp_htp_r151_words[i - 1u].key < key);
        }
        CHECK(cp_htp_read(&s, key, &value) == CP_HTP_OK && value == 0u);
        CHECK(cp_htp_write(&s, key, 0x500000u + i) == CP_HTP_OK);
        CHECK(cp_htp_read(&s, key, &value) == CP_HTP_OK && value == 0x500000u + i);
    }
    /* CP-side nibble RMW at the observed fault word preserves all other bits. */
    CHECK(cp_htp_write(&s, 0xf3c22008u, 0x00a00000u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, 0xf3c22008u, &value) == CP_HTP_OK && value == 0x00a00000u);
    CHECK(cp_htp_read(&s, 0xf3c22004u, &value) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, 0xf3c22014u, 1u) == CP_HTP_ERR_ACCESS);
    for (uint32_t addr = 0xf3c22200u; addr <= 0xf3c22400u; addr += 0x200u) {
        CHECK(cp_htp_read(&s, addr, &value) == CP_HTP_ERR_ACCESS);
    }
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    for (unsigned i = 0; i < CP_HTP_R151_WORD_COUNT; i++) {
        CHECK(s.r151[i] == 0u);
    }
}

static void test_r152_descriptor_words(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_R152_WORD_COUNT == 4u && CP_HTP_R152_BANK_COUNT == 1u && CP_HTP_R152_BANK_SLOTS == 4u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_r152_index(0xf3831ffcu) < 0 && cp_htp_r152_index(0xf3832004u) < 0);
    CHECK(cp_htp_r152_index(0xf383200cu) < 0 && cp_htp_r152_index(0xf3832014u) < 0);
    CHECK(cp_htp_r152_index(0xf383201cu) < 0);
    for (uint32_t addr = 0xf3832200u; addr <= 0xf3832480u; addr += 0x80u) {
        CHECK(cp_htp_r152_index(addr) < 0);
    }
    for (unsigned i = 0; i < CP_HTP_R152_WORD_COUNT; i++) {
        uint32_t key = cp_htp_r152_words[i].key;
        CHECK(key == CP_HTP_R152_BASE_ADDRESS + 8u * i);
        CHECK(cp_htp_r152_index(key) == (int)i);
        if (i) {
            CHECK(cp_htp_r152_words[i - 1u].key < key);
        }
        CHECK(cp_htp_read(&s, key, &value) == CP_HTP_OK && value == 0u);
        CHECK(cp_htp_write(&s, key, 0x500000u + i) == CP_HTP_OK);
        CHECK(cp_htp_read(&s, key, &value) == CP_HTP_OK && value == 0x500000u + i);
    }
    /* CP-side nibble RMW at the observed fault word preserves all other bits. */
    CHECK(cp_htp_write(&s, 0xf3832008u, 0x00a00000u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, 0xf3832008u, &value) == CP_HTP_OK && value == 0x00a00000u);
    CHECK(cp_htp_read(&s, 0xf3832004u, &value) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, 0xf3832014u, 1u) == CP_HTP_ERR_ACCESS);
    for (uint32_t addr = 0xf3832200u; addr <= 0xf3832480u; addr += 0x80u) {
        CHECK(cp_htp_read(&s, addr, &value) == CP_HTP_ERR_ACCESS);
    }
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    for (unsigned i = 0; i < CP_HTP_R152_WORD_COUNT; i++) {
        CHECK(s.r152[i] == 0u);
    }
}

static void test_r154_descriptor_words(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_R154_WORD_COUNT == 4u && CP_HTP_R154_BANK_COUNT == 1u && CP_HTP_R154_BANK_SLOTS == 4u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_r154_index(0xf3931ffcu) < 0 && cp_htp_r154_index(0xf3932004u) < 0);
    CHECK(cp_htp_r154_index(0xf393200cu) < 0 && cp_htp_r154_index(0xf3932014u) < 0);
    CHECK(cp_htp_r154_index(0xf393201cu) < 0);
    for (uint32_t addr = 0xf3932200u; addr <= 0xf3932480u; addr += 0x80u) {
        CHECK(cp_htp_r154_index(addr) < 0);
    }
    for (unsigned i = 0; i < CP_HTP_R154_WORD_COUNT; i++) {
        uint32_t key = cp_htp_r154_words[i].key;
        CHECK(key == CP_HTP_R154_BASE_ADDRESS + 8u * i);
        CHECK(cp_htp_r154_index(key) == (int)i);
        if (i) {
            CHECK(cp_htp_r154_words[i - 1u].key < key);
        }
        CHECK(cp_htp_read(&s, key, &value) == CP_HTP_OK && value == 0u);
        CHECK(cp_htp_write(&s, key, 0x500000u + i) == CP_HTP_OK);
        CHECK(cp_htp_read(&s, key, &value) == CP_HTP_OK && value == 0x500000u + i);
    }
    /* CP-side nibble RMW at the observed fault word preserves all other bits. */
    CHECK(cp_htp_write(&s, 0xf3932008u, 0x00a00000u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, 0xf3932008u, &value) == CP_HTP_OK && value == 0x00a00000u);
    CHECK(cp_htp_read(&s, 0xf3932004u, &value) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, 0xf3932014u, 1u) == CP_HTP_ERR_ACCESS);
    for (uint32_t addr = 0xf3932200u; addr <= 0xf3932480u; addr += 0x80u) {
        CHECK(cp_htp_read(&s, addr, &value) == CP_HTP_ERR_ACCESS);
    }
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    for (unsigned i = 0; i < CP_HTP_R154_WORD_COUNT; i++) {
        CHECK(s.r154[i] == 0u);
    }
}

static void test_r156_descriptor_words(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_R156_WORD_COUNT == 4u && CP_HTP_R156_BANK_COUNT == 1u && CP_HTP_R156_BANK_SLOTS == 4u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_r156_index(0xf3c31ffcu) < 0 && cp_htp_r156_index(0xf3c32004u) < 0);
    CHECK(cp_htp_r156_index(0xf3c3200cu) < 0 && cp_htp_r156_index(0xf3c32014u) < 0);
    CHECK(cp_htp_r156_index(0xf3c3201cu) < 0);
    for (uint32_t addr = 0xf3c32200u; addr <= 0xf3c32480u; addr += 0x80u) {
        CHECK(cp_htp_r156_index(addr) < 0);
    }
    for (unsigned i = 0; i < CP_HTP_R156_WORD_COUNT; i++) {
        uint32_t key = cp_htp_r156_words[i].key;
        CHECK(key == CP_HTP_R156_BASE_ADDRESS + 8u * i);
        CHECK(cp_htp_r156_index(key) == (int)i);
        if (i) {
            CHECK(cp_htp_r156_words[i - 1u].key < key);
        }
        CHECK(cp_htp_read(&s, key, &value) == CP_HTP_OK && value == 0u);
        CHECK(cp_htp_write(&s, key, 0x500000u + i) == CP_HTP_OK);
        CHECK(cp_htp_read(&s, key, &value) == CP_HTP_OK && value == 0x500000u + i);
    }
    /* CP-side nibble RMW at the observed fault word preserves all other bits. */
    CHECK(cp_htp_write(&s, 0xf3c32008u, 0x00a00000u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, 0xf3c32008u, &value) == CP_HTP_OK && value == 0x00a00000u);
    CHECK(cp_htp_read(&s, 0xf3c32004u, &value) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, 0xf3c32014u, 1u) == CP_HTP_ERR_ACCESS);
    for (uint32_t addr = 0xf3c32200u; addr <= 0xf3c32480u; addr += 0x80u) {
        CHECK(cp_htp_read(&s, addr, &value) == CP_HTP_ERR_ACCESS);
    }
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    for (unsigned i = 0; i < CP_HTP_R156_WORD_COUNT; i++) {
        CHECK(s.r156[i] == 0u);
    }
}

static void test_r160_descriptor_words(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_R160_WORD_COUNT == 4u && CP_HTP_R160_BANK_COUNT == 1u && CP_HTP_R160_BANK_SLOTS == 4u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_r160_index(0xf3581ffcu) < 0 && cp_htp_r160_index(0xf3582004u) < 0);
    CHECK(cp_htp_r160_index(0xf358200cu) < 0 && cp_htp_r160_index(0xf3582014u) < 0);
    CHECK(cp_htp_r160_index(0xf358201cu) < 0);
    for (uint32_t addr = 0xf3582200u; addr <= 0xf3582480u; addr += 0x80u) {
        CHECK(cp_htp_r160_index(addr) < 0);
    }
    for (unsigned i = 0; i < CP_HTP_R160_WORD_COUNT; i++) {
        uint32_t key = cp_htp_r160_words[i].key;
        CHECK(key == CP_HTP_R160_BASE_ADDRESS + 8u * i);
        CHECK(cp_htp_r160_index(key) == (int)i);
        if (i) {
            CHECK(cp_htp_r160_words[i - 1u].key < key);
        }
        CHECK(cp_htp_read(&s, key, &value) == CP_HTP_OK && value == 0u);
        CHECK(cp_htp_write(&s, key, 0x500000u + i) == CP_HTP_OK);
        CHECK(cp_htp_read(&s, key, &value) == CP_HTP_OK && value == 0x500000u + i);
    }
    /* CP-side nibble RMW at the observed fault word preserves all other bits. */
    CHECK(cp_htp_write(&s, 0xf3582008u, 0x00a00000u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, 0xf3582008u, &value) == CP_HTP_OK && value == 0x00a00000u);
    CHECK(cp_htp_read(&s, 0xf3582004u, &value) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, 0xf3582014u, 1u) == CP_HTP_ERR_ACCESS);
    for (uint32_t addr = 0xf3582200u; addr <= 0xf3582480u; addr += 0x80u) {
        CHECK(cp_htp_read(&s, addr, &value) == CP_HTP_ERR_ACCESS);
    }
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    for (unsigned i = 0; i < CP_HTP_R160_WORD_COUNT; i++) {
        CHECK(s.r160[i] == 0u);
    }
}

static void test_r158_descriptor_words(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_R158_WORD_COUNT == 4u && CP_HTP_R158_BANK_COUNT == 1u && CP_HTP_R158_BANK_SLOTS == 4u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_r158_index(0xf357fffcu) < 0 && cp_htp_r158_index(0xf3580004u) < 0);
    CHECK(cp_htp_r158_index(0xf358000cu) < 0 && cp_htp_r158_index(0xf3580014u) < 0);
    CHECK(cp_htp_r158_index(0xf358001cu) < 0);
    for (uint32_t addr = 0xf3580200u; addr <= 0xf3580480u; addr += 0x80u) {
        CHECK(cp_htp_r158_index(addr) < 0);
    }
    for (unsigned i = 0; i < CP_HTP_R158_WORD_COUNT; i++) {
        uint32_t key = cp_htp_r158_words[i].key;
        CHECK(key == CP_HTP_R158_BASE_ADDRESS + 8u * i);
        CHECK(cp_htp_r158_index(key) == (int)i);
        if (i) {
            CHECK(cp_htp_r158_words[i - 1u].key < key);
        }
        CHECK(cp_htp_read(&s, key, &value) == CP_HTP_OK && value == 0u);
        CHECK(cp_htp_write(&s, key, 0x500000u + i) == CP_HTP_OK);
        CHECK(cp_htp_read(&s, key, &value) == CP_HTP_OK && value == 0x500000u + i);
    }
    /* CP-side nibble RMW at the observed fault word preserves all other bits. */
    CHECK(cp_htp_write(&s, 0xf3580008u, 0x00a00000u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, 0xf3580008u, &value) == CP_HTP_OK && value == 0x00a00000u);
    CHECK(cp_htp_read(&s, 0xf3580004u, &value) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, 0xf3580014u, 1u) == CP_HTP_ERR_ACCESS);
    for (uint32_t addr = 0xf3580200u; addr <= 0xf3580480u; addr += 0x80u) {
        CHECK(cp_htp_read(&s, addr, &value) == CP_HTP_ERR_ACCESS);
    }
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    for (unsigned i = 0; i < CP_HTP_R158_WORD_COUNT; i++) {
        CHECK(s.r158[i] == 0u);
    }
}

static void test_r157_packed_words(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_R157_WORD_COUNT == 3u && CP_HTP_R157_BANK_COUNT == 1u && CP_HTP_R157_BANK_SLOTS == 3u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_r157_index(0xf540803cu) < 0 && cp_htp_r157_index(0xf5408041u) < 0);
    CHECK(cp_htp_r157_index(0xf5408045u) < 0 && cp_htp_r157_index(0xf5408049u) < 0);
    CHECK(cp_htp_r157_index(0xf540804cu) < 0 && cp_htp_r157_index(0xf5408050u) < 0);
    for (unsigned i = 0; i < CP_HTP_R157_WORD_COUNT; i++) {
        uint32_t key = cp_htp_r157_words[i].key;
        CHECK(key == CP_HTP_R157_BASE_ADDRESS + 4u * i);
        CHECK(cp_htp_r157_index(key) == (int)i);
        if (i) {
            CHECK(cp_htp_r157_words[i - 1u].key < key);
        }
        CHECK(cp_htp_read(&s, key, &value) == CP_HTP_OK && value == 0u);
        CHECK(cp_htp_write(&s, key, 0x500000u + i) == CP_HTP_OK);
        CHECK(cp_htp_read(&s, key, &value) == CP_HTP_OK && value == 0x500000u + i);
    }
    CHECK(cp_htp_write(&s, 0xf5408040u, 7u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, 0xf5408040u, &value) == CP_HTP_OK && value == 7u);
    CHECK(cp_htp_write(&s, 0xf5408044u, 7u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, 0xf5408044u, &value) == CP_HTP_OK && value == 7u);
    CHECK(cp_htp_write(&s, 0xf5408048u, 7u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, 0xf5408048u, &value) == CP_HTP_OK && value == 7u);
    CHECK(cp_htp_read(&s, 0xf5408041u, &value) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, 0xf540804cu, 1u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, 0xf5408050u, 1u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    for (unsigned i = 0; i < CP_HTP_R157_WORD_COUNT; i++) {
        CHECK(s.r157[i] == 0u);
    }
}

static void test_r161_thumb_rmw_words(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_R161_WORD_COUNT == 2u && CP_HTP_R161_BANK_COUNT == 1u && CP_HTP_R161_BANK_SLOTS == 2u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_r161_index(0xf347fffcu) < 0 && cp_htp_r161_index(0xf3480001u) < 0);
    CHECK(cp_htp_r161_index(0xf3480005u) < 0 && cp_htp_r161_index(0xf3480009u) < 0);
    CHECK(cp_htp_r161_index(0xf348000cu) < 0 && cp_htp_r161_index(0xf3480014u) < 0);
    for (unsigned i = 0; i < CP_HTP_R161_WORD_COUNT; i++) {
        uint32_t key = cp_htp_r161_words[i].key;
        CHECK(key == CP_HTP_R161_BASE_ADDRESS + 0x10u * i);
        CHECK(cp_htp_r161_index(key) == (int)i);
        if (i) {
            CHECK(cp_htp_r161_words[i - 1u].key < key);
        }
        CHECK(cp_htp_read(&s, key, &value) == CP_HTP_OK && value == 0u);
        CHECK(cp_htp_write(&s, key, 0x500000u + i) == CP_HTP_OK);
        CHECK(cp_htp_read(&s, key, &value) == CP_HTP_OK && value == 0x500000u + i);
    }
    CHECK(cp_htp_write(&s, 0xf3480000u, 1u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, 0xf3480000u, &value) == CP_HTP_OK && value == 1u);
    CHECK(cp_htp_write(&s, 0xf3480010u, 1u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, 0xf3480010u, &value) == CP_HTP_OK && value == 1u);
    CHECK(cp_htp_read(&s, 0xf3480001u, &value) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, 0xf348000cu, 1u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, 0xf3480014u, 1u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    for (unsigned i = 0; i < CP_HTP_R161_WORD_COUNT; i++) {
        CHECK(s.r161[i] == 0u);
    }
}

static void test_r163_thumb_config_words(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_R163_WORD_COUNT == 2u && CP_HTP_R163_BANK_COUNT == 1u && CP_HTP_R163_BANK_SLOTS == 2u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_r163_index(0xf3480034u) < 0 && cp_htp_r163_index(0xf3480001u) < 0);
    CHECK(cp_htp_r163_index(0xf3480005u) < 0 && cp_htp_r163_index(0xf3480009u) < 0);
    CHECK(cp_htp_r163_index(0xf348006cu) < 0 && cp_htp_r163_index(0xf3480074u) < 0);
    for (unsigned i = 0; i < CP_HTP_R163_WORD_COUNT; i++) {
        uint32_t key = cp_htp_r163_words[i].key;
        CHECK(key == (i == 0u ? 0xf3480038u : 0xf3480070u));
        CHECK(cp_htp_r163_index(key) == (int)i);
        if (i) {
            CHECK(cp_htp_r163_words[i - 1u].key < key);
        }
        CHECK(cp_htp_read(&s, key, &value) == CP_HTP_OK && value == 0u);
        CHECK(cp_htp_write(&s, key, 0x500000u + i) == CP_HTP_OK);
        CHECK(cp_htp_read(&s, key, &value) == CP_HTP_OK && value == 0x500000u + i);
    }
    CHECK(cp_htp_write(&s, 0xf3480038u, 0x10u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, 0xf3480038u, &value) == CP_HTP_OK && value == 0x10u);
    CHECK(cp_htp_write(&s, 0xf3480070u, 0u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, 0xf3480070u, &value) == CP_HTP_OK && value == 0u);
    CHECK(cp_htp_read(&s, 0xf3480001u, &value) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, 0xf348006cu, 1u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, 0xf3480074u, 1u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    for (unsigned i = 0; i < CP_HTP_R163_WORD_COUNT; i++) {
        CHECK(s.r163[i] == 0u);
    }
}

static void test_r164_thumb_config_words(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_R164_WORD_COUNT == 2u && CP_HTP_R164_BANK_COUNT == 1u && CP_HTP_R164_BANK_SLOTS == 2u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_r164_index(0xf3481000u) < 0 && cp_htp_r164_index(0xf3481008u) < 0);
    CHECK(cp_htp_r164_index(0xf3481010u) < 0 && cp_htp_r164_index(0xf348105cu) < 0);
    CHECK(cp_htp_r164_index(0xf3481064u) < 0 && cp_htp_r164_index(0xf3481068u) < 0);
    for (unsigned i = 0; i < CP_HTP_R164_WORD_COUNT; i++) {
        uint32_t key = cp_htp_r164_words[i].key;
        CHECK(key == (i == 0u ? 0xf3481004u : 0xf3481060u));
        CHECK(cp_htp_r164_index(key) == (int)i);
        if (i) {
            CHECK(cp_htp_r164_words[i - 1u].key < key);
        }
        CHECK(cp_htp_read(&s, key, &value) == CP_HTP_OK && value == 0u);
        CHECK(cp_htp_write(&s, key, 0x500000u + i) == CP_HTP_OK);
        CHECK(cp_htp_read(&s, key, &value) == CP_HTP_OK && value == 0x500000u + i);
    }
    CHECK(cp_htp_write(&s, 0xf3481004u, 1u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, 0xf3481004u, &value) == CP_HTP_OK && value == 1u);
    CHECK(cp_htp_write(&s, 0xf3481060u, 0x80000u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, 0xf3481060u, &value) == CP_HTP_OK && value == 0x80000u);
    CHECK(cp_htp_read(&s, 0xf3481008u, &value) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, 0xf348105cu, 1u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, 0xf3481064u, 1u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    for (unsigned i = 0; i < CP_HTP_R164_WORD_COUNT; i++) {
        CHECK(s.r164[i] == 0u);
    }
}

static void test_r165_thumb_rmw_read_words(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_R165_WORD_COUNT == 2u && CP_HTP_R165_BANK_COUNT == 1u && CP_HTP_R165_BANK_SLOTS == 2u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_r165_index(0xf3481034u) < 0 && cp_htp_r165_index(0xf3481090u) < 0);
    CHECK(cp_htp_r165_index(0xf348104cu) < 0);
    CHECK(cp_htp_r165_index(0xf3481058u) < 0 && cp_htp_r165_index(0xf348105cu) < 0);
    for (unsigned i = 0; i < CP_HTP_R165_WORD_COUNT; i++) {
        uint32_t key = cp_htp_r165_words[i].key;
        CHECK(key == (i == 0u ? 0xf3481040u : 0xf3481044u));
        CHECK(cp_htp_r165_index(key) == (int)i);
        if (i) {
            CHECK(cp_htp_r165_words[i - 1u].key < key);
        }
        CHECK(cp_htp_read(&s, key, &value) == CP_HTP_OK && value == 0u);
        CHECK(cp_htp_write(&s, key, 0x500000u + i) == CP_HTP_OK);
        CHECK(cp_htp_read(&s, key, &value) == CP_HTP_OK && value == 0x500000u + i);
    }
    CHECK(cp_htp_write(&s, 0xf3481040u, 7u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, 0xf3481040u, &value) == CP_HTP_OK && value == 7u);
    CHECK(cp_htp_write(&s, 0xf3481044u, 0xa5a5a5a5u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, 0xf3481044u, &value) == CP_HTP_OK && value == 0xa5a5a5a5u);
    CHECK(cp_htp_read(&s, 0xf3481034u, &value) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, 0xf348104cu, 1u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, 0xf3481058u, 1u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    for (unsigned i = 0; i < CP_HTP_R165_WORD_COUNT; i++) {
        CHECK(s.r165[i] == 0u);
    }
}

static void test_r168_thumb_store_words(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_R168_WORD_COUNT == 2u && CP_HTP_R168_BANK_COUNT == 1u && CP_HTP_R168_BANK_SLOTS == 2u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_r168_index(0xf3481034u) < 0 && cp_htp_r168_index(0xf3481090u) < 0);
    CHECK(cp_htp_r168_index(0xf3481090u) < 0 && cp_htp_r168_index(0xf348104cu) < 0);
    CHECK(cp_htp_r168_index(0xf3481058u) < 0 && cp_htp_r168_index(0xf348105cu) < 0);
    for (unsigned i = 0; i < CP_HTP_R168_WORD_COUNT; i++) {
        uint32_t key = cp_htp_r168_words[i].key;
        CHECK(key == (i == 0u ? 0xf3481050u : 0xf3481054u));
        CHECK(cp_htp_r168_index(key) == (int)i);
        if (i) {
            CHECK(cp_htp_r168_words[i - 1u].key < key);
        }
        CHECK(cp_htp_read(&s, key, &value) == CP_HTP_OK && value == 0u);
        CHECK(cp_htp_write(&s, key, 0x500000u + i) == CP_HTP_OK);
        CHECK(cp_htp_read(&s, key, &value) == CP_HTP_OK && value == 0x500000u + i);
    }
    CHECK(cp_htp_write(&s, 0xf3481050u, 0x3ffe3ffeu) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, 0xf3481050u, &value) == CP_HTP_OK && value == 0x3ffe3ffeu);
    CHECK(cp_htp_write(&s, 0xf3481054u, 0x3ffe3ffeu) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, 0xf3481054u, &value) == CP_HTP_OK && value == 0x3ffe3ffeu);
    CHECK(cp_htp_read(&s, 0xf3481034u, &value) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, 0xf348104cu, 1u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, 0xf3481058u, 1u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    for (unsigned i = 0; i < CP_HTP_R168_WORD_COUNT; i++) {
        CHECK(s.r168[i] == 0u);
    }
}

static void test_r166_thumb_bfi_rmw_word(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_R166_WORD_COUNT == 1u && CP_HTP_R166_BANK_COUNT == 1u && CP_HTP_R166_BANK_SLOTS == 1u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_r166_index(0xf3481090u) < 0 && cp_htp_r166_index(0xf348104cu) < 0);
    CHECK(cp_htp_r166_index(0xf3481034u) < 0);
    CHECK(cp_htp_r166_index(0xf3481058u) < 0 && cp_htp_r166_index(0xf348105cu) < 0);
    for (unsigned i = 0; i < CP_HTP_R166_WORD_COUNT; i++) {
        uint32_t key = cp_htp_r166_words[i].key;
        CHECK(key == 0xf3481048u);
        CHECK(cp_htp_r166_index(key) == (int)i);
        if (i) {
            CHECK(cp_htp_r166_words[i - 1u].key < key);
        }
        CHECK(cp_htp_read(&s, key, &value) == CP_HTP_OK && value == 0u);
        CHECK(cp_htp_write(&s, key, 0x500000u + i) == CP_HTP_OK);
        CHECK(cp_htp_read(&s, key, &value) == CP_HTP_OK && value == 0x500000u + i);
    }
    CHECK(cp_htp_read(&s, 0xf348104cu, &value) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, 0xf348104cu, 1u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, 0xf3481034u, 1u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    for (unsigned i = 0; i < CP_HTP_R166_WORD_COUNT; i++) {
        CHECK(s.r166[i] == 0u);
    }
}

static void test_r169_thumb_bic_rmw_word(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_R169_WORD_COUNT == 1u && CP_HTP_R169_BANK_COUNT == 1u && CP_HTP_R169_BANK_SLOTS == 1u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_r169_index(0xf3481090u) < 0 && cp_htp_r169_index(0xf348104cu) < 0);
    CHECK(cp_htp_r169_index(0xf3481034u) < 0);
    CHECK(cp_htp_r169_index(0xf3481058u) < 0 && cp_htp_r169_index(0xf348105cu) < 0);
    for (unsigned i = 0; i < CP_HTP_R169_WORD_COUNT; i++) {
        uint32_t key = cp_htp_r169_words[i].key;
        CHECK(key == 0xf348103cu);
        CHECK(cp_htp_r169_index(key) == (int)i);
        if (i) {
            CHECK(cp_htp_r169_words[i - 1u].key < key);
        }
        CHECK(cp_htp_read(&s, key, &value) == CP_HTP_OK && value == 0u);
        CHECK(cp_htp_write(&s, key, 0x500000u + i) == CP_HTP_OK);
        CHECK(cp_htp_read(&s, key, &value) == CP_HTP_OK && value == 0x500000u + i);
    }
    CHECK(cp_htp_write(&s, 0xf348103cu, 0xa5f3ffffu) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, 0xf348103cu, &value) == CP_HTP_OK && value == 0xa5f3ffffu);
    CHECK(cp_htp_write(&s, 0xf348103cu, 0xa5f3ffffu & ~0x30000u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, 0xf348103cu, &value) == CP_HTP_OK && value == (0xa5f3ffffu & ~0x30000u));
    CHECK(cp_htp_read(&s, 0xf348104cu, &value) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, 0xf348104cu, 1u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, 0xf3481034u, 1u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    for (unsigned i = 0; i < CP_HTP_R169_WORD_COUNT; i++) {
        CHECK(s.r169[i] == 0u);
    }
}

static void test_r170_thumb_bic_rmw_word(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_R170_WORD_COUNT == 1u && CP_HTP_R170_BANK_COUNT == 1u && CP_HTP_R170_BANK_SLOTS == 1u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_r170_index(0xf3481090u) < 0 && cp_htp_r170_index(0xf348104cu) < 0);
    CHECK(cp_htp_r170_index(0xf3481034u) < 0);
    CHECK(cp_htp_r170_index(0xf3481058u) < 0 && cp_htp_r170_index(0xf348105cu) < 0);
    for (unsigned i = 0; i < CP_HTP_R170_WORD_COUNT; i++) {
        uint32_t key = cp_htp_r170_words[i].key;
        CHECK(key == 0xf3481038u);
        CHECK(cp_htp_r170_index(key) == (int)i);
        if (i) {
            CHECK(cp_htp_r170_words[i - 1u].key < key);
        }
        CHECK(cp_htp_read(&s, key, &value) == CP_HTP_OK && value == 0u);
        CHECK(cp_htp_write(&s, key, 0x500000u + i) == CP_HTP_OK);
        CHECK(cp_htp_read(&s, key, &value) == CP_HTP_OK && value == 0x500000u + i);
    }
    CHECK(cp_htp_write(&s, 0xf3481038u, 0xa5f3ffffu) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, 0xf3481038u, &value) == CP_HTP_OK && value == 0xa5f3ffffu);
    CHECK(cp_htp_write(&s, 0xf3481038u, 0xa5f3ffffu & ~0x10000u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, 0xf3481038u, &value) == CP_HTP_OK && value == (0xa5f3ffffu & ~0x10000u));
    CHECK(cp_htp_read(&s, 0xf348104cu, &value) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, 0xf348104cu, 1u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, 0xf3481034u, 1u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    for (unsigned i = 0; i < CP_HTP_R170_WORD_COUNT; i++) {
        CHECK(s.r170[i] == 0u);
    }
}

static void test_r171_thumb_orr_rmw_word(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_R171_WORD_COUNT == 1u && CP_HTP_R171_BANK_COUNT == 1u && CP_HTP_R171_BANK_SLOTS == 1u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_r171_index(0xf3481090u) < 0 && cp_htp_r171_index(0xf348104cu) < 0);
    CHECK(cp_htp_r171_index(0xf3481034u) < 0);
    CHECK(cp_htp_r171_index(0xf3481058u) < 0 && cp_htp_r171_index(0xf348105cu) < 0);
    for (unsigned i = 0; i < CP_HTP_R171_WORD_COUNT; i++) {
        uint32_t key = cp_htp_r171_words[i].key;
        CHECK(key == 0xf348108cu);
        CHECK(cp_htp_r171_index(key) == (int)i);
        if (i) {
            CHECK(cp_htp_r171_words[i - 1u].key < key);
        }
        CHECK(cp_htp_read(&s, key, &value) == CP_HTP_OK && value == 0u);
        CHECK(cp_htp_write(&s, key, 0x500000u + i) == CP_HTP_OK);
        CHECK(cp_htp_read(&s, key, &value) == CP_HTP_OK && value == 0x500000u + i);
    }
    CHECK(cp_htp_write(&s, 0xf348108cu, 0xa5f3ffffu) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, 0xf348108cu, &value) == CP_HTP_OK && value == 0xa5f3ffffu);
    CHECK(cp_htp_write(&s, 0xf348108cu, 0xa5f3ffffu | 0x1000000u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, 0xf348108cu, &value) == CP_HTP_OK && value == (0xa5f3ffffu | 0x1000000u));
    CHECK(cp_htp_read(&s, 0xf348104cu, &value) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, 0xf348104cu, 1u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, 0xf3481034u, 1u) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    for (unsigned i = 0; i < CP_HTP_R171_WORD_COUNT; i++) {
        CHECK(s.r171[i] == 0u);
    }
}

static void test_r134_tbh_words(void)
{
    struct cp_htp s;
    uint32_t value = 0xfeedfaceu;

    CHECK(CP_HTP_R134_WORD_COUNT == 190u && CP_HTP_R134_WINDOW_COUNT == 188u);
    CHECK(CP_HTP_R134_BANK_COUNT == 7u && CP_HTP_R134_BANK_SLOTS == 31u);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    CHECK(cp_htp_r134_index(0x7fffffffu) < 0 && cp_htp_r134_index(0xf5400abcu) < 0);
    CHECK(cp_htp_r134_words[0].key == 0u && cp_htp_r134_index(0u) == 0);
    for (unsigned i = 0; i < CP_HTP_R134_WORD_COUNT; i++) {
        uint32_t key = cp_htp_r134_words[i].key;
        CHECK(cp_htp_r134_index(key) == (int)i);
        if (i) {
            CHECK(cp_htp_r134_words[i - 1u].key < key);
        }
        CHECK(cp_htp_read(&s, key, &value) == CP_HTP_OK && value == 0u);
        CHECK(cp_htp_write(&s, key, 0x100u + i) == CP_HTP_OK);
        CHECK(cp_htp_read(&s, key, &value) == CP_HTP_OK && value == 0x100u + i);
    }
    for (unsigned i = 0; i < CP_HTP_R134_WORD_COUNT; i++) {
        CHECK(cp_htp_read(&s, cp_htp_r134_words[i].key, &value) == CP_HTP_OK && value == 0x100u + i);
    }
    /* windowed index table: strictly increasing, in range, excludes exactly the two core-only words */
    CHECK(cp_htp_r134_windowed[0] == 1u);
    for (unsigned i = 0; i < CP_HTP_R134_WINDOW_COUNT; i++) {
        CHECK(cp_htp_r134_windowed[i] < CP_HTP_R134_WORD_COUNT);
        if (i) {
            CHECK(cp_htp_r134_windowed[i - 1u] < cp_htp_r134_windowed[i]);
        }
        CHECK(cp_htp_r134_windowed[i] != 0u && cp_htp_r134_windowed[i] != 98u);
    }
    /* the two core-only words are keys 0 (main window) and 0x800 (DD4 window); r135 moved 0x800 to index 98 */
    CHECK(cp_htp_r134_words[98].key == 0x800u && cp_htp_r134_index(0x800u) == 98);
    /* r135 additions: core key 0x30 (0xf54005f0) at index 1, absolute 0xf5400120/0xf5400130 at 128/129 */
    CHECK(cp_htp_r134_words[1].key == 0x30u && cp_htp_r134_windowed[0] == 1u);
    CHECK(cp_htp_r134_words[128].key == 0xf5400120u && cp_htp_r134_index(0xf5400120u) == 128);
    CHECK(cp_htp_r134_words[129].key == 0xf5400130u && cp_htp_r134_index(0xf5400130u) == 129);
    CHECK(cp_htp_write(&s, 0x30u, 0x10u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, 0x30u, &value) == CP_HTP_OK && value == 0x10u);
    CHECK(cp_htp_write(&s, 0xf5400120u, 0x1u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, 0xf5400120u, &value) == CP_HTP_OK && value == 0x1u);
    CHECK(cp_htp_read(&s, 0xf5400124u, &value) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, 0xf5400134u, &value) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_write(&s, 0u, 0x5555u) == CP_HTP_OK);
    CHECK(cp_htp_read(&s, 0u, &value) == CP_HTP_OK && value == 0x5555u);
    CHECK(cp_htp_read(&s, 0xf54005c0u, &value) == CP_HTP_ERR_ACCESS && value == 0x5555u);
    /* neighbours of table words stay rejected */
    CHECK(cp_htp_read(&s, 0x1u, &value) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_read(&s, 0x81u, &value) == CP_HTP_ERR_ACCESS);
    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    for (unsigned i = 0; i < CP_HTP_R134_WORD_COUNT; i++) {
        CHECK(s.r134[i] == 0u);
    }
}

static void test_selector_rows(void)
{
    struct cp_htp s, before;
    uint32_t value;

    CHECK(cp_htp_init(&s) == CP_HTP_OK);
    for (unsigned i = 0; i <= 5; i++) {
        uint32_t lo = 0xf54004f0u + 16u * i, hi = 0x730u + 16u * i;
        uint32_t keys[] = {lo, lo + 4, lo + 8, hi, hi + 4};
        for (unsigned j = 0; j < 5; j++) {
            uint32_t key = keys[j];
            /* r134 maps selector-row-5 word 0xf5400540 (absolute key) and core key 0x780 (0xf5400d40); TBH selector 142. */
            if (i <= CP_HTP_SELECTOR_COUNT || (i == 5u && (key == 0xf5400540u || key == 0x780u))) {
                CHECK(cp_htp_read(&s, key, &value) == CP_HTP_OK && value == 0);
                CHECK(cp_htp_write(&s, key, UINT32_MAX) == CP_HTP_OK);
                CHECK(cp_htp_read(&s, key, &value) == CP_HTP_OK && value == UINT32_MAX);
                CHECK(cp_htp_write(&s, key, 0x80000000u + i * 5 + j) == CP_HTP_OK);
            } else {
                CHECK(cp_htp_read(&s, key, &value) == CP_HTP_ERR_ACCESS);
                CHECK(cp_htp_write(&s, key, 1) == CP_HTP_ERR_ACCESS);
            }
        }
        uint32_t bad[] = {lo + 12, hi + 8, hi + 12, lo + 1, lo + 6, hi + 3,
                          lo - CP_HTP_WINDOW_BASE, lo + 4 - CP_HTP_WINDOW_BASE,
                          lo + 8 - CP_HTP_WINDOW_BASE, hi + CP_HTP_WINDOW_BASE,
                          hi + 4 + CP_HTP_WINDOW_BASE};
        memcpy(&before, &s, sizeof(s));
        value = 0xfeedfaceu;
        for (unsigned j = 0; j < sizeof(bad) / sizeof(bad[0]); j++) {
            CHECK(cp_htp_read(&s, bad[j], &value) == CP_HTP_ERR_ACCESS && value == 0xfeedfaceu);
            CHECK(cp_htp_write(&s, bad[j], 1) == CP_HTP_ERR_ACCESS);
            CHECK(memcmp(&s, &before, sizeof(s)) == 0);
        }
    }
    for (unsigned i = 0; i <= CP_HTP_SELECTOR_COUNT; i++) {
        uint32_t lo = 0xf54004f0u + 16u * i, hi = 0x730u + 16u * i;
        uint32_t keys[] = {lo, lo + 4, lo + 8, hi, hi + 4};
        for (unsigned j = 0; j < 5; j++) {
            CHECK(cp_htp_read(&s, keys[j], &value) == CP_HTP_OK && value == 0x80000000u + i * 5 + j);
        }
    }
}

int main(void)
{
    test_original_write_read_sequence();
    test_frcrtg2_rmw();
    test_reg803x_r66();
    test_mtg_sel_rmw();
    test_mtg_sel_periods();
    test_mtg_ref_det_rmw();
    test_mtg_cdc_recv_sel_rmw();
    test_mtg_syn_recv_period_rmw();
    test_mtg_syn_finv_async_rmw();
    test_mtg_cdc_abb_sel_rmw();
    test_mtg_cdc_aud_sel_rmw();
    test_mtg_cdc_aud_ofst_rmw();
    test_mtg_syn_aud_group_rmw();
    test_mtg_cdc_dmyvbb3_group_rmw();
    test_mtg_syn_abb_period_rmw();
    test_mtg_cdc_dmyvbb0_sel_rmw();
    test_mtg_cdc_reglt1_sel_rmw();
    test_mtg_syn_reglt1_period_rmw();
    test_unknown_boundaries_and_reset();
    test_mtg_groups_r63();
    test_mtg_special_r64();
    test_bit_table_r65();
    test_mtg_jpeg_iec_r128();
    test_r67_groups();
    test_r68_groups();
    test_r69_vfc();
    test_r79_selector102_words();
    test_r80_selector103_104_words();
    test_r104_selector118_words();
    test_r107_selector1_words();
    test_r130_selector19_words();
    test_r131_selector93_words();
    test_r132_selector21_words();
    test_r133_selector22_words();
    test_r134_tbh_words();
    test_r136_bfi_words();
    test_r138_descriptor_words();
    test_r142_descriptor_words();
    test_r144_descriptor_words();
    test_r145_descriptor_words();
    test_r149_descriptor_words();
    test_r151_descriptor_words();
    test_r152_descriptor_words();
    test_r154_descriptor_words();
    test_r156_descriptor_words();
    test_r160_descriptor_words();
    test_r158_descriptor_words();
    test_r157_packed_words();
    test_r161_thumb_rmw_words();
    test_r163_thumb_config_words();
    test_r164_thumb_config_words();
    test_r165_thumb_rmw_read_words();
    test_r168_thumb_store_words();
    test_r166_thumb_bfi_rmw_word();
    test_r169_thumb_bic_rmw_word();
    test_r170_thumb_bic_rmw_word();
    test_r171_thumb_orr_rmw_word();
    test_selector_rows();
    if (failures) {
        fprintf(stderr, "HTP core: %u/%u CHECKS FAILED\n", failures, checks);
        return 1;
    }
    printf("HTP core: ALL %u CHECKS PASSED\n", checks);
    return 0;
}
