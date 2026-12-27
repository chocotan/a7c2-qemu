/* SPDX-License-Identifier: GPL-2.0-or-later */
#include <assert.h>
#include "f55a-word.h"

int main(void)
{
    uint32_t word = 0;
    uint64_t lane = 0;
    const uint64_t offsets[] = {0, 1, 2, 3, 4, UINT64_MAX, UINT64_C(1) << 32};
    assert(f55a_write(&word, 0, 4, 0xa55a00c3));
    for (unsigned i = 0; i < sizeof(offsets) / sizeof(offsets[0]); i++) {
        uint64_t off = offsets[i];
        for (unsigned size = 0; size <= 8; size++) {
            lane = 0x1234;
            bool read = off < 4 && size == 1;
            assert(f55a_read(word, off, size, &lane) == read);
            assert(lane == (read ? (uint8_t)(word >> (off * 8)) : 0x1234));
            if (off || size != 4) {
                assert(!f55a_write(&word, off, size, 0xdeadbeef));
                assert(word == 0xa55a00c3);
            }
        }
    }
    assert(f55a_write(&word, 0, 4, UINT32_MAX) && word == UINT32_MAX);
    assert(f55a_write(&word, 0, 4, 0) && word == 0);
    return 0;
}
