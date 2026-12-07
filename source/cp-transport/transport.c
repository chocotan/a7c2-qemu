/* SPDX-License-Identifier: GPL-2.0-only */
/* Discard unimplemented asynchronous CP traffic; no CP execution or business replies. */
typedef unsigned int u32;
typedef unsigned char u8;
typedef unsigned long u64;
extern int osal_reg_public(long);
extern int osal_free_msg(u32, void *);
extern u32 osal_get_msg_src(void *);
extern int printk(const char *, ...);
extern unsigned long _raw_spin_lock_irqsave(u32 *);
extern void _raw_spin_unlock_irqrestore(u32 *, unsigned long);

#ifndef RETAIN_LIMIT
#define RETAIN_LIMIT 256u
#endif
static u32 lock_word, retained_count, inflight_count, faulted;
static u64 accepted, released;
/* Volatile keeps the production ownership and diagnostic records observable. */
static volatile struct { u32 destination, bytes; void *message; long release_error; } retained[RETAIN_LIMIT];
static volatile struct {
    u64 sequence, digest;
    u32 destination, source, bytes, command;
    u8 prefix[64];
} history[16];
static struct {
    int (*async)(u32, void *);
    int (*sync)(u32, void *);
} sender_handle;

static int receive(u32 id, void *message) {
    if (!message) return -1024;
    if (!(id & 0x70000000U)) return -1020; /* This slot owns only remote asynchronous sends. */
    const u8 *body = message;
    u32 bytes = ((const u32 *)message)[-2];
    if (bytes > 4096) return -1024;
    u32 source = osal_get_msg_src(message);
    unsigned long flags = _raw_spin_lock_irqsave(&lock_word);
    if (faulted || retained_count + inflight_count == RETAIN_LIMIT || accepted == ~(u64)0) {
        _raw_spin_unlock_irqrestore(&lock_word, flags);
        return -1020; /* Rejected before ownership transfer; original sender owns it. */
    }
    u32 lease = 0;
    while (retained[lease].message) ++lease;
    retained[lease].destination = id;
    retained[lease].bytes = bytes;
    retained[lease].message = message;
    retained[lease].release_error = 0;
    ++inflight_count; /* Capacity includes a possible failed release of every accepted send. */
    u64 sequence = ++accepted, digest = 14695981039346656037UL;
    u32 command = 0;
    for (u32 i = 0; i < bytes; ++i) {
        digest = (digest ^ body[i]) * 1099511628211UL;
        if (i < 4) command |= (u32)body[i] << (8 * i);
    }
    u32 slot = (u32)(sequence - 1) & 15;
    history[slot].sequence = sequence;
    history[slot].digest = digest;
    history[slot].destination = id;
    history[slot].source = source;
    history[slot].bytes = bytes;
    history[slot].command = command;
    for (u32 i = 0; i < 64; ++i) history[slot].prefix[i] = i < bytes ? body[i] : 0;
    _raw_spin_unlock_irqrestore(&lock_word, flags);
    /* Sender success used to discard this envelope without releasing it. Never touch pointees. */
    long rc = osal_free_msg(id, message);
    flags = _raw_spin_lock_irqsave(&lock_word);
    --inflight_count;
    if (rc) {
        faulted = 1;
        ++retained_count;
        retained[lease].release_error = rc;
    } else {
        retained[lease].message = 0;
        ++released;
    }
    _raw_spin_unlock_irqrestore(&lock_word, flags);
    if (rc) {
        printk("\0013VIRTUAL_CP_RELEASE_FAILED id=%#x message=%p rc=%ld faulted=1 no_retry=1\n", id, message, rc);
        return 0; /* Already accepted; never induce a second free by the original sender. */
    }
    if (sequence <= 16 || !(sequence & (sequence - 1)))
        printk("\0016VIRTUAL_CP_SKIPPED id=%#x source=%#x bytes=%u command=%#x sequence=%lu released=1 CP_business_complete=0\n",
               id, source, bytes, command, sequence);
    return 0;
}
static int reject_sync(u32 id, void *message) {
    static u64 rejected;
    if (!message) return -1024;
    unsigned long flags = _raw_spin_lock_irqsave(&lock_word);
    if (rejected != ~(u64)0) ++rejected;
    u64 count = rejected;
    _raw_spin_unlock_irqrestore(&lock_word, flags);
    if (count <= 16 || !(count & (count - 1)))
        printk("\0016VIRTUAL_CP_SYNC_UNAVAILABLE id=%#x count=%lu caller_owns=1 CP_business_complete=0\n", id, count);
    return -1020; /* The synchronous caller still owns the unchanged request and output. */
}
int __attribute__((section(".init.text"))) init_module(void) {
    sender_handle.async = receive;
    sender_handle.sync = reject_sync;
    long rc = osal_reg_public((long)&sender_handle);
    printk("\0016VIRTUAL_CP_TRANSPORT_REGISTER rc=%ld discard_unimplemented_async=1 sync_unavailable=1 original_CP_executed=0\n", rc);
    return (int)rc;
}
