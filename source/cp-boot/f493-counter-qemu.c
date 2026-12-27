/* SPDX-License-Identifier: GPL-2.0-or-later */
/* r105 F493 bank +0xe0 counter experiment (see f493-e0-r105b.md).
 * Three exact read-only 4-byte windows at 0xf48300e0, 0xf48400e0 and 0xf48500e0.
 * The value is an EXPERIMENTAL virtual-time counter candidate, not a physical measurement:
 * (uint32_t)(qemu_clock_get_ns(QEMU_CLOCK_VIRTUAL) / 500), i.e. 2 ticks per microsecond.
 * The epoch is arbitrary; physical rate, reset value, phase and writability are UNKNOWN.
 * Zero is an ordinary counter value (initial and after uint32 wrap), never ready or status.
 * No IRQ, timer, pending, reset, clock or DmmCfg side effect; no guest write is accepted.
 */
#include "qemu/osdep.h"
#include "qemu/module.h"
#include "hw/core/sysbus.h"
#include "qemu/timer.h"
#include "migration/vmstate.h"
#include "f493-counter.h"

#define TYPE_CP_F493_COUNTER "a7c2-cp-f493-counter"
OBJECT_DECLARE_SIMPLE_TYPE(CpF493CounterState, CP_F493_COUNTER)
typedef struct CpF493CounterWindow {
    CpF493CounterState *dev;
    unsigned bank;
} CpF493CounterWindow;
struct CpF493CounterState {
    SysBusDevice parent_obj;
    MemoryRegion regs[CP_F493_COUNTER_BANKS];
    CpF493CounterWindow windows[CP_F493_COUNTER_BANKS];
    unsigned logged;
};

static void observe(CpF493CounterState *s, unsigned bank, const char *op,
                    hwaddr offset, uint64_t value, int result)
{
    if (s->logged++ < CP_F493_COUNTER_LOG_CAP) {
        fprintf(stderr, "CP_F493_COUNTER profile=virtual-cp-f493-counter-v1 bank=%u op=%s"
                " offset=0x%" HWADDR_PRIx " value=0x%" PRIx64 " result=%d"
                " experimental_epoch=1 physical_calibration=0 physical_reset_known=0"
                " free_running_hardware_proven=0 ready=0 irq=0 side_effects=0 physical_compatible=0\n",
                bank, op, offset, value, result);
    }
}

static bool f493_counter_accepts(void *opaque, hwaddr offset, unsigned size,
                                 bool is_write, MemTxAttrs attrs)
{
    CpF493CounterWindow *window = opaque;
    bool accepted = offset == 0 && size == 4 && !is_write;

    (void)attrs;
    if (!accepted) {
        /* A rejected access never reaches the read/write callbacks, so record the rejection here too. */
        observe(window->dev, window->bank, is_write ? "write" : "read", offset, 0, -1);
    }
    return accepted;
}

static MemTxResult f493_counter_read(void *opaque, hwaddr offset, uint64_t *value,
                                     unsigned size, MemTxAttrs attrs)
{
    CpF493CounterWindow *window = opaque;
    uint64_t data = 0;
    int rc = -1;

    if (f493_counter_accepts(opaque, offset, size, false, attrs)) {
        data = (uint32_t)(qemu_clock_get_ns(QEMU_CLOCK_VIRTUAL) / 500);
        rc = 0;
        *value = data;
    }
    observe(window->dev, window->bank, "read", offset, data, rc);
    return rc == 0 ? MEMTX_OK : MEMTX_ERROR;
}

static MemTxResult f493_counter_write(void *opaque, hwaddr offset, uint64_t value,
                                      unsigned size, MemTxAttrs attrs)
{
    CpF493CounterWindow *window = opaque;

    /* No guest write is ever accepted: this is a read-only counter candidate. */
    observe(window->dev, window->bank, "write", offset, value, -1);
    return MEMTX_ERROR;
}

static const MemoryRegionOps f493_counter_ops = {
    .read_with_attrs = f493_counter_read,
    .write_with_attrs = f493_counter_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = { .min_access_size = 4, .max_access_size = 4, .unaligned = false, .accepts = f493_counter_accepts },
    .impl = { .min_access_size = 4, .max_access_size = 4, .unaligned = false },
};

static void f493_counter_realize(DeviceState *dev, Error **errp)
{
    CpF493CounterState *s = CP_F493_COUNTER(dev);
    unsigned i;

    (void)errp;
    s->logged = 0;
    for (i = 0; i < CP_F493_COUNTER_BANKS; i++) {
        s->windows[i].dev = s;
        s->windows[i].bank = i;
        memory_region_init_io(&s->regs[i], OBJECT(dev), &f493_counter_ops, &s->windows[i],
                              TYPE_CP_F493_COUNTER, CP_F493_COUNTER_WINDOW_SIZE);
        sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs[i]);
    }
}

static const VMStateDescription f493_counter_vmstate = {
    .name = TYPE_CP_F493_COUNTER,
    .unmigratable = true,
};

static void f493_counter_class_init(ObjectClass *klass, const void *data)
{
    DeviceClass *dc = DEVICE_CLASS(klass);

    (void)data;
    dc->realize = f493_counter_realize;
    dc->vmsd = &f493_counter_vmstate;
    dc->desc = "Experimental read-only F493 bank+0xe0 virtual-time counter candidate";
}

/* shortcut: migration is undefined; implement it before restoring RAM snapshots. */
static const TypeInfo f493_counter_type = {
    .name = TYPE_CP_F493_COUNTER,
    .parent = TYPE_SYS_BUS_DEVICE,
    .instance_size = sizeof(CpF493CounterState),
    .class_init = f493_counter_class_init,
};

static void f493_counter_register_types(void)
{
    type_register_static(&f493_counter_type);
}
type_init(f493_counter_register_types)
