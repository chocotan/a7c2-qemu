/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "f493.h"

#include <stdio.h>

static unsigned checks;
static unsigned failures;
#define CHECK(cond) do { \
        checks++; \
        if (!(cond)) { \
            fprintf(stderr, "CHECK failed at line %d: %s\n", __LINE__, #cond); \
            failures++; \
        } \
    } while (0)

int main(void)
{
    struct f493_config s;
    uint32_t value = 0xfeedfaceu;

    CHECK(F493_CONFIG_EC_ADDRESS == 0xf49300ecu);
    CHECK(F493_CONFIG_WINDOW_SIZE == 0x4u);
    CHECK(f493_config_init(NULL) == F493_CONFIG_ERR_ACCESS);
    CHECK(f493_config_init(&s) == F493_CONFIG_OK);
    CHECK(s.ec_last_write == 0u);  /* model reset only; physical reset is unknown */
    CHECK(f493_config_read(&s, 0, &value) == F493_CONFIG_OK);
    CHECK(value == 0u);
    CHECK(f493_config_read(NULL, 0, &value) == F493_CONFIG_ERR_ACCESS);
    CHECK(f493_config_read(&s, 0, NULL) == F493_CONFIG_ERR_ACCESS);
    CHECK(f493_config_write(NULL, 0, 0) == F493_CONFIG_ERR_ACCESS);
    CHECK(f493_config_write(&s, 0, 0) == F493_CONFIG_OK);
    CHECK(f493_config_read(&s, 0, &value) == F493_CONFIG_OK && value == 0u);
    CHECK(f493_config_write(&s, 0, 1) == F493_CONFIG_OK);
    CHECK(f493_config_read(&s, 0, &value) == F493_CONFIG_OK && value == 1u);
    CHECK(f493_config_write(&s, 0, 0) == F493_CONFIG_OK);  /* 1 then 0, the 7a7262 candidate path */
    CHECK(f493_config_read(&s, 0, &value) == F493_CONFIG_OK && value == 0u);
    CHECK(f493_config_write(&s, 0, 0xffffffffu) == F493_CONFIG_OK);
    CHECK(f493_config_read(&s, 0, &value) == F493_CONFIG_OK && value == 0xffffffffu);
    CHECK(f493_config_write(&s, 0, 0xdeadbeefu) == F493_CONFIG_OK);
    CHECK(f493_config_read(&s, 0, &value) == F493_CONFIG_OK && value == 0xdeadbeefu);
    /* r82: e4=0 and the e8=0x17 candidate, then generic full-width storage and independence. */
    CHECK(f493_config_read_word(&s, F493_CONFIG_WORD_E4, 0, &value) == F493_CONFIG_OK && value == 0u);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_E4, 0, 0) == F493_CONFIG_OK);
    CHECK(f493_config_read_word(&s, F493_CONFIG_WORD_E4, 0, &value) == F493_CONFIG_OK && value == 0u);
    CHECK(f493_config_read_word(&s, F493_CONFIG_WORD_E8, 0, &value) == F493_CONFIG_OK && value == 0u);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_E8, 0, 0x17) == F493_CONFIG_OK);
    CHECK(f493_config_read_word(&s, F493_CONFIG_WORD_E8, 0, &value) == F493_CONFIG_OK && value == 0x17u);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_E4, 0, 0xffffffffu) == F493_CONFIG_OK);
    CHECK(f493_config_read_word(&s, F493_CONFIG_WORD_E4, 0, &value) == F493_CONFIG_OK && value == 0xffffffffu);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_E8, 0, 0xdeadbeefu) == F493_CONFIG_OK);
    CHECK(f493_config_read_word(&s, F493_CONFIG_WORD_E8, 0, &value) == F493_CONFIG_OK && value == 0xdeadbeefu);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_E4, 0, 1) == F493_CONFIG_OK);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_E4, 0, 0) == F493_CONFIG_OK);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_E8, 0, 1) == F493_CONFIG_OK);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_E8, 0, 0) == F493_CONFIG_OK);
    CHECK(f493_config_read_word(&s, F493_CONFIG_WORD_E4, 0, &value) == F493_CONFIG_OK && value == 0u);
    CHECK(f493_config_read_word(&s, F493_CONFIG_WORD_E8, 0, &value) == F493_CONFIG_OK && value == 0u);
    CHECK(f493_config_read(&s, 0, &value) == F493_CONFIG_OK && value == 0xdeadbeefu);
    /* r83: bank0-only +0x100/+0xf8, with independent state and no bank1/bank2 mapping. */
    CHECK(f493_config_read_word(&s, F493_CONFIG_WORD_BANK0_100, 0, &value) == F493_CONFIG_OK && value == 0u);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_BANK0_100, 0, 0) == F493_CONFIG_OK);
    CHECK(f493_config_read_word(&s, F493_CONFIG_WORD_BANK0_100, 0, &value) == F493_CONFIG_OK && value == 0u);
    CHECK(f493_config_read_word(&s, F493_CONFIG_WORD_BANK0_F8, 0, &value) == F493_CONFIG_OK && value == 0u);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_BANK0_F8, 0, 0x3ff) == F493_CONFIG_OK);
    CHECK(f493_config_read_word(&s, F493_CONFIG_WORD_BANK0_F8, 0, &value) == F493_CONFIG_OK && value == 0x3ffu);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_BANK0_100, 0, 0xffffffffu) == F493_CONFIG_OK);
    CHECK(f493_config_read_word(&s, F493_CONFIG_WORD_BANK0_100, 0, &value) == F493_CONFIG_OK && value == 0xffffffffu);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_BANK0_F8, 0, 0xdeadbeefu) == F493_CONFIG_OK);
    CHECK(f493_config_read_word(&s, F493_CONFIG_WORD_BANK0_F8, 0, &value) == F493_CONFIG_OK && value == 0xdeadbeefu);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_BANK0_100, 0, 1) == F493_CONFIG_OK);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_BANK0_100, 0, 0) == F493_CONFIG_OK);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_BANK0_F8, 0, 1) == F493_CONFIG_OK);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_BANK0_F8, 0, 0) == F493_CONFIG_OK);
    CHECK(f493_config_read_word(&s, F493_CONFIG_WORD_BANK0_100, 0, &value) == F493_CONFIG_OK && value == 0u);
    CHECK(f493_config_read_word(&s, F493_CONFIG_WORD_BANK0_F8, 0, &value) == F493_CONFIG_OK && value == 0u);
    CHECK(f493_config_read(&s, 0, &value) == F493_CONFIG_OK && value == 0xdeadbeefu);
    /* r84: bank1 +0x100/+0xf8 are independent of bank0; bank2 remains unmapped. */
    CHECK(F493_CONFIG_BANK1_100_ADDRESS == 0xf4840100u);
    CHECK(F493_CONFIG_BANK1_F8_ADDRESS == 0xf48400f8u);
    CHECK(f493_config_read_word(&s, F493_CONFIG_WORD_BANK1_100, 0, &value) == F493_CONFIG_OK && value == 0u);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_BANK1_100, 0, 0) == F493_CONFIG_OK);
    CHECK(f493_config_read_word(&s, F493_CONFIG_WORD_BANK1_100, 0, &value) == F493_CONFIG_OK && value == 0u);
    CHECK(f493_config_read_word(&s, F493_CONFIG_WORD_BANK1_F8, 0, &value) == F493_CONFIG_OK && value == 0u);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_BANK1_F8, 0, 0x3ff) == F493_CONFIG_OK);
    CHECK(f493_config_read_word(&s, F493_CONFIG_WORD_BANK1_F8, 0, &value) == F493_CONFIG_OK && value == 0x3ffu);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_BANK1_100, 0, 0xffffffffu) == F493_CONFIG_OK);
    CHECK(f493_config_read_word(&s, F493_CONFIG_WORD_BANK1_100, 0, &value) == F493_CONFIG_OK && value == 0xffffffffu);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_BANK1_F8, 0, 0xdeadbeefu) == F493_CONFIG_OK);
    CHECK(f493_config_read_word(&s, F493_CONFIG_WORD_BANK1_F8, 0, &value) == F493_CONFIG_OK && value == 0xdeadbeefu);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_BANK1_100, 0, 0xaaaaaaaau) == F493_CONFIG_OK);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_BANK1_F8, 0, 0xbbbbbbbbu) == F493_CONFIG_OK);
    CHECK(f493_config_read_word(&s, F493_CONFIG_WORD_BANK0_100, 0, &value) == F493_CONFIG_OK && value == 0u);
    CHECK(f493_config_read_word(&s, F493_CONFIG_WORD_BANK0_F8, 0, &value) == F493_CONFIG_OK && value == 0u);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_BANK1_100, 0, 1) == F493_CONFIG_OK);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_BANK1_100, 0, 0) == F493_CONFIG_OK);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_BANK1_F8, 0, 1) == F493_CONFIG_OK);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_BANK1_F8, 0, 0) == F493_CONFIG_OK);
    CHECK(f493_config_read_word(&s, F493_CONFIG_WORD_BANK1_100, 0, &value) == F493_CONFIG_OK && value == 0u);
    CHECK(f493_config_read_word(&s, F493_CONFIG_WORD_BANK1_F8, 0, &value) == F493_CONFIG_OK && value == 0u);
    CHECK(f493_config_read(&s, 0, &value) == F493_CONFIG_OK && value == 0xdeadbeefu);
    /* r85: bank2 +0x100/+0xf8, with bank0/bank1 isolation; bank3 remains unmapped. */
    CHECK(F493_CONFIG_BANK2_100_ADDRESS == 0xf4850100u);
    CHECK(F493_CONFIG_BANK2_F8_ADDRESS == 0xf48500f8u);
    CHECK(f493_config_read_word(&s, F493_CONFIG_WORD_BANK2_100, 0, &value) == F493_CONFIG_OK && value == 0u);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_BANK2_100, 0, 0) == F493_CONFIG_OK);
    CHECK(f493_config_read_word(&s, F493_CONFIG_WORD_BANK2_100, 0, &value) == F493_CONFIG_OK && value == 0u);
    CHECK(f493_config_read_word(&s, F493_CONFIG_WORD_BANK2_F8, 0, &value) == F493_CONFIG_OK && value == 0u);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_BANK2_F8, 0, 0x3ff) == F493_CONFIG_OK);
    CHECK(f493_config_read_word(&s, F493_CONFIG_WORD_BANK2_F8, 0, &value) == F493_CONFIG_OK && value == 0x3ffu);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_BANK2_100, 0, 0xffffffffu) == F493_CONFIG_OK);
    CHECK(f493_config_read_word(&s, F493_CONFIG_WORD_BANK2_100, 0, &value) == F493_CONFIG_OK && value == 0xffffffffu);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_BANK2_F8, 0, 0xdeadbeefu) == F493_CONFIG_OK);
    CHECK(f493_config_read_word(&s, F493_CONFIG_WORD_BANK2_F8, 0, &value) == F493_CONFIG_OK && value == 0xdeadbeefu);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_BANK2_100, 0, 0xaaaaaaaau) == F493_CONFIG_OK);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_BANK2_F8, 0, 0xbbbbbbbbu) == F493_CONFIG_OK);
    CHECK(f493_config_read_word(&s, F493_CONFIG_WORD_BANK0_100, 0, &value) == F493_CONFIG_OK && value == 0u);
    CHECK(f493_config_read_word(&s, F493_CONFIG_WORD_BANK0_F8, 0, &value) == F493_CONFIG_OK && value == 0u);
    CHECK(f493_config_read_word(&s, F493_CONFIG_WORD_BANK1_100, 0, &value) == F493_CONFIG_OK && value == 0u);
    CHECK(f493_config_read_word(&s, F493_CONFIG_WORD_BANK1_F8, 0, &value) == F493_CONFIG_OK && value == 0u);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_BANK2_100, 0, 1) == F493_CONFIG_OK);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_BANK2_100, 0, 0) == F493_CONFIG_OK);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_BANK2_F8, 0, 1) == F493_CONFIG_OK);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_BANK2_F8, 0, 0) == F493_CONFIG_OK);
    CHECK(f493_config_read_word(&s, F493_CONFIG_WORD_BANK2_100, 0, &value) == F493_CONFIG_OK && value == 0u);
    CHECK(f493_config_read_word(&s, F493_CONFIG_WORD_BANK2_F8, 0, &value) == F493_CONFIG_OK && value == 0u);
    CHECK(f493_config_read(&s, 0, &value) == F493_CONFIG_OK && value == 0xdeadbeefu);
    CHECK(f493_config_read_word(&s, F493_CONFIG_WORD_COUNT, 0, &value) == F493_CONFIG_ERR_ACCESS);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_COUNT, 0, 1) == F493_CONFIG_ERR_ACCESS);
    /* Other neighbours and unaligned core offsets are rejected and preserve state. */
    for (uint32_t offset = 1; offset <= 8; offset++) {
        value = 0x11223344u;
        CHECK(f493_config_read(&s, offset, &value) == F493_CONFIG_ERR_ACCESS);
        CHECK(value == 0x11223344u);
        CHECK(f493_config_write(&s, offset, offset) == F493_CONFIG_ERR_ACCESS);
    }
    CHECK(f493_config_read(&s, 0, &value) == F493_CONFIG_OK && value == 0xdeadbeefu);
    /* r106: independent bank0 B-channel7 high/low opaque words. */
    CHECK(F493_CONFIG_BCH7_HIGH_ADDRESS == 0xf483014cu);
    CHECK(F493_CONFIG_BCH7_LOW_ADDRESS == 0xf4830148u);
    CHECK(F493_CONFIG_WORD_BCH7_HIGH == 9u && F493_CONFIG_WORD_BCH7_LOW == 10u);
    CHECK(f493_config_read_word(&s, F493_CONFIG_WORD_BCH7_HIGH, 0, &value) == F493_CONFIG_OK && value == 0u);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_BCH7_HIGH, 0, 0x12647a) == F493_CONFIG_OK);
    CHECK(f493_config_read_word(&s, F493_CONFIG_WORD_BCH7_HIGH, 0, &value) == F493_CONFIG_OK && value == 0x12647a);
    CHECK(f493_config_read_word(&s, F493_CONFIG_WORD_BCH7_LOW, 0, &value) == F493_CONFIG_OK && value == 0u);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_BCH7_LOW, 0, 0x10) == F493_CONFIG_OK);
    CHECK(f493_config_read_word(&s, F493_CONFIG_WORD_BCH7_LOW, 0, &value) == F493_CONFIG_OK && value == 0x10);
    CHECK(f493_config_read_word(&s, F493_CONFIG_WORD_BCH7_HIGH, 0, &value) == F493_CONFIG_OK && value == 0x12647a);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_BCH7_HIGH, 0, 0xdeadbeef) == F493_CONFIG_OK);
    CHECK(f493_config_read_word(&s, F493_CONFIG_WORD_BCH7_LOW, 0, &value) == F493_CONFIG_OK && value == 0x10);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_BCH7_LOW, 0, 0xaaaaaaaa) == F493_CONFIG_OK);
    CHECK(f493_config_read_word(&s, F493_CONFIG_WORD_BCH7_HIGH, 0, &value) == F493_CONFIG_OK && value == 0xdeadbeef);
    CHECK(f493_config_read_word(&s, F493_CONFIG_WORD_BCH7_LOW, 0, &value) == F493_CONFIG_OK && value == 0xaaaaaaaa);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_BCH7_HIGH, 0, 0) == F493_CONFIG_OK);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_BCH7_LOW, 0, 0) == F493_CONFIG_OK);
    CHECK(f493_config_read_word(&s, F493_CONFIG_WORD_BCH7_HIGH, 0, &value) == F493_CONFIG_OK && value == 0u);
    CHECK(f493_config_read_word(&s, F493_CONFIG_WORD_BCH7_LOW, 0, &value) == F493_CONFIG_OK && value == 0u);
    CHECK(f493_config_read_word(&s, F493_CONFIG_WORD_BCH7_HIGH, 1, &value) == F493_CONFIG_ERR_ACCESS);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_BCH7_LOW, 1, 0) == F493_CONFIG_ERR_ACCESS);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_BANK2_A3_SELECT, 0, 0x14) == F493_CONFIG_OK);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_BANK2_INPUT20_CONFIG, 0, 1) == F493_CONFIG_OK);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_BANK0_A3_SELECT, 0, 0x15) == F493_CONFIG_OK);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_BANK0_INPUT21_CONFIG, 0, 1) == F493_CONFIG_OK);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_BANK1_058, 0, 0x1e) == F493_CONFIG_OK);
    CHECK(s.bank1_058 == 0x1e);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_BANK1_058, 0, 0x6a140058) == F493_CONFIG_OK);
    CHECK(s.bank1_058 == 0x6a140058 && s.bank0_input21_config == 1);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_BANK1_0D8, 0, 1) == F493_CONFIG_OK);
    CHECK(s.bank1_0d8 == 1 && s.bank1_058 == 0x6a140058);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_BANK1_0D8, 0, 0x6a1500d8) == F493_CONFIG_OK);
    CHECK(s.bank1_0d8 == 0x6a1500d8 && s.bank1_058 == 0x6a140058 && s.bank0_input21_config == 1);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_BANK0_054, 0, 0x1d) == F493_CONFIG_OK);
    CHECK(s.bank0_054 == 0x1d && s.bank1_0d8 == 0x6a1500d8);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_BANK0_054, 0, 0x6a150054) == F493_CONFIG_OK);
    CHECK(s.bank0_054 == 0x6a150054 && s.bank1_0d8 == 0x6a1500d8 && s.bank1_058 == 0x6a140058);
    value = 0xabcdefu;
    for (unsigned i = F493_CONFIG_WORD_BANK2_A3_SELECT; i <= F493_CONFIG_WORD_BANK0_054; i++) {
        CHECK(f493_config_read_word(&s, i, 0, &value) == F493_CONFIG_ERR_ACCESS && value == 0xabcdefu);
        CHECK(f493_config_write_word(&s, i, 1, 0) == F493_CONFIG_ERR_ACCESS);
    }
    CHECK(s.bank2_a3_select == 0x14 && s.bank2_input20_config == 1);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_BANK2_A3_SELECT, 0, 0xdeadbeef) == F493_CONFIG_OK);
    CHECK(f493_config_write_word(&s, F493_CONFIG_WORD_BANK0_INPUT21_CONFIG, 0, 0x5aa55aa5) == F493_CONFIG_OK);
    CHECK(s.bank2_a3_select == 0xdeadbeef && s.bank2_input20_config == 1);
    CHECK(s.bank0_a3_select == 0x15 && s.bank0_input21_config == 0x5aa55aa5);
    CHECK(f493_config_init(&s) == F493_CONFIG_OK);
    CHECK(s.bank0_a3_select == 0 && s.bank0_input21_config == 0);
    CHECK(s.bank2_a3_select == 0 && s.bank2_input20_config == 0 && s.bank1_058 == 0 && s.bank1_0d8 == 0 && s.bank0_054 == 0);
    CHECK(s.ec_last_write == 0u && s.e4_last_write == 0u && s.e8_last_write == 0u &&
          s.bank0_100_last_write == 0u && s.bank0_f8_last_write == 0u &&
          s.bank1_100_last_write == 0u && s.bank1_f8_last_write == 0u &&
          s.bank2_100_last_write == 0u && s.bank2_f8_last_write == 0u &&
          s.bch7_high_last_write == 0u && s.bch7_low_last_write == 0u);
    if (failures) {
        fprintf(stderr, "F493 core: %u/%u CHECKS FAILED\n", failures, checks);
        return 1;
    }
    printf("F493 core: ALL %u CHECKS PASSED\n", checks);
    return 0;
}
