/* SPDX-License-Identifier: GPL-2.0-only */
#include <assert.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define RETAIN_LIMIT 2u
#include "transport.c"

static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER, gate = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t condition = PTHREAD_COND_INITIALIZER;
static unsigned int frees, fail_free, block_free, free_entered, allow_free;
static int registration_rc;
unsigned long _raw_spin_lock_irqsave(u32 *lock) {
    assert(lock == &lock_word);assert(!pthread_mutex_lock(&mutex));return 7;
}
void _raw_spin_unlock_irqrestore(u32 *lock, unsigned long flags) {
    assert(lock == &lock_word && flags == 7);assert(!pthread_mutex_unlock(&mutex));
}
u32 osal_get_msg_src(void *message) { return ((u32 *)message)[-3]; }
int osal_reg_public(long slot) {
    assert(((int (**)(u32, void *))slot)[0] == receive);
    assert(((int (**)(u32, void *))slot)[1] == reject_sync);
    return registration_rc;
}
int printk(const char *format, ...) { (void)format;return 0; }
int osal_free_msg(u32 id, void *message) {
    assert(id == ((u32 *)message)[-4]);
    __atomic_add_fetch(&frees, 1, __ATOMIC_RELAXED);
    assert(!pthread_mutex_lock(&gate));
    if (block_free) {
        ++free_entered;assert(!pthread_cond_broadcast(&condition));
        while (!allow_free) assert(!pthread_cond_wait(&condition, &gate));
    }
    assert(!pthread_mutex_unlock(&gate));
    if (fail_free) return -5;
    free((u8 *)message - 16);return 0;
}
static void *message(u32 size, u32 id, u32 source, u32 opcode) {
    u32 *raw = calloc(1, 16 + size);assert(raw);
    raw[0] = id;raw[1] = source;raw[2] = size;
    if (size >= 4) raw[4] = opcode;
    return raw + 4;
}
static void *notice(void) {
    u32 *p = message(96, 0x92a208fcU, 0xa5a5a5a5U, 0);p[1] = 3;
    p[2] = 0xffffffffU;p[3] = 0xffffffffU;return p;
}
static void *worker(void *unused) {
    (void)unused;
    for (unsigned int i = 0; i < 1000; ++i) assert(!receive(0x92a208fcU, notice()));
    return NULL;
}
static void *failed_worker(void *unused) {
    (void)unused;assert(!receive(0x92a208fcU, notice()));return NULL;
}
int main(void) {
    assert(!init_module());registration_rc = -1018;assert(init_module() == -1018);
    assert(reject_sync(0x90000123U, NULL) == -1024);
    void *sync = message(4, 0x90000123U, 0, 0x11223344U);
    assert(reject_sync(0x90000123U, sync) == -1020 && !frees && !accepted);
    assert(*(u32 *)sync == 0x11223344U);free((u8 *)sync - 16);
    assert(receive(0x92a208fcU, NULL) == -1024);
    void *bad = message(4097, 0x92a208fcU, 0, 0);
    assert(receive(0x92a208fcU, bad) == -1024);free((u8 *)bad - 16);
    bad = message(4, 0x82a208fcU, 0, 0);
    assert(receive(0x82a208fcU, bad) == -1020);free((u8 *)bad - 16);
    assert(!receive(0x92a208fcU, notice()));
    assert(frees == 1 && accepted == 1 && released == 1);
    assert(history[0].prefix[8] == 255 && history[0].prefix[11] == 255);
    const u32 ids[] = {0x92b4086fU, 0x9092083fU, 0x90030001U, 0x92840747U};
    const u32 sizes[] = {1504, 44, 12, 4096};
    for (unsigned int i = 0; i < 4; ++i)
        assert(!receive(ids[i], message(sizes[i], ids[i], 0x80920021U, 0xdeadbeefU)));
    assert(!receive(0x90000123U, message(0, 0x90000123U, 0, 0)));
    assert(frees == 6 && released == 6 && !retained_count && !inflight_count);
    assert(history[5].bytes == 0 && history[5].prefix[0] == 0);
    pthread_t threads[2];
    for (unsigned int i = 0; i < 2; ++i) assert(!pthread_create(&threads[i], NULL, worker, NULL));
    for (unsigned int i = 0; i < 2; ++i) assert(!pthread_join(threads[i], NULL));
    assert(frees == 2006 && accepted == 2006 && released == accepted);
    for (unsigned int i = 0; i < 2; ++i) assert(!retained[i].message);
    fail_free = block_free = 1;
    for (unsigned int i = 0; i < 2; ++i) assert(!pthread_create(&threads[i], NULL, failed_worker, NULL));
    assert(!pthread_mutex_lock(&gate));
    while (free_entered != 2) assert(!pthread_cond_wait(&condition, &gate));
    assert(inflight_count == RETAIN_LIMIT && !retained_count);
    bad = message(4, 0x90000123U, 0, 0x55);
    assert(receive(0x90000123U, bad) == -1020);free((u8 *)bad - 16);
    allow_free = 1;assert(!pthread_cond_broadcast(&condition));assert(!pthread_mutex_unlock(&gate));
    for (unsigned int i = 0; i < 2; ++i) assert(!pthread_join(threads[i], NULL));
    assert(faulted && retained_count == 2 && !inflight_count && accepted == released + retained_count);
    for (unsigned int i = 0; i < 2; ++i) {
        assert(retained[i].message && retained[i].release_error == -5);
        free((u8 *)retained[i].message - 16); /* Fixture teardown after all actors exited. */
    }
    bad = notice();unsigned int before = frees;
    assert(receive(0x92a208fcU, bad) == -1020);free((u8 *)bad - 16);assert(frees == before);
    puts("CP_TRANSPORT_OWNERSHIP_PASS threads=2 released=2006 failures_retained=2 reserved_failure_slot=1 unknown_skipped=1");
}
