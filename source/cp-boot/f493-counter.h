/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef A7C2_CP_F493_COUNTER_H
#define A7C2_CP_F493_COUNTER_H

/* r105: three exact 4-byte read-only windows; nothing else is mapped. */
#define CP_F493_COUNTER_BANKS 3u
#define CP_F493_COUNTER_WINDOW_SIZE 0x4u
#define CP_F493_COUNTER_BANK0_ADDRESS 0xf48300e0u
#define CP_F493_COUNTER_BANK1_ADDRESS 0xf48400e0u
#define CP_F493_COUNTER_BANK2_ADDRESS 0xf48500e0u
/* r105 qtest: initial 3 reads + clock_step 1000ns 3 reads + third 3 reads + 3 write rejects
 * + 3 subword write rejects + 1 unaligned write reject + 3 subword read rejects
 * + 1 unaligned read reject + 2 final reads = 22 transactions. */
#define CP_F493_COUNTER_LOG_CAP 64u

#endif
