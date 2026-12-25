/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Independent SCU A state latches (port1 bit1 0xf1388990, port1 bit5 0xf13889c0); no B or side effects. */
#include "qemu/osdep.h"
#include "qemu/module.h"
#include "hw/core/sysbus.h"
#include "migration/vmstate.h"

#define TYPE_CP_SCU_STATE_A "a7c2-cp-scu-state-a"
OBJECT_DECLARE_SIMPLE_TYPE(CpScuStateA, CP_SCU_STATE_A)
#define CP_SCU_STATE_A_WORDS 2u
typedef struct CpScuStateAWindow {
    CpScuStateA *dev;
    unsigned word;
} CpScuStateAWindow;
struct CpScuStateA {
    SysBusDevice parent_obj;
    MemoryRegion regs[CP_SCU_STATE_A_WORDS];
    CpScuStateAWindow windows[CP_SCU_STATE_A_WORDS];
    uint32_t state[CP_SCU_STATE_A_WORDS];
    unsigned logged;
};

static void observe(CpScuStateA *s, unsigned word, const char *op, hwaddr offset, uint64_t value, int result)
{
    static const char *const names[] = { "bit1", "bit5" };
    /* Bounded log: the full host qtest is 40 transactions (bit1 23 + bit5 17). */
    if (s->logged++ < 64) {
        fprintf(stderr, "CP_SCU_STATE_A profile=virtual-cp-scu-state-a-v1 word=%s op=%s offset=0x%" HWADDR_PRIx
                " value=0x%" PRIx64 " result=%d physical_reset_known=0 side_effects=0 physical_compatible=0\n",
                names[word], op, offset, value, result);
    }
}

static MemTxResult scu_state_a_read(void *opaque, hwaddr offset, uint64_t *value,
                                    unsigned size, MemTxAttrs attrs)
{
    CpScuStateAWindow *window = opaque;
    CpScuStateA *s = window->dev;
    int rc = offset == 0 ? 0 : -1;
    uint32_t data = rc == 0 ? s->state[window->word] : 0;
    (void)size;
    (void)attrs;
    observe(s, window->word, "read", offset, data, rc);
    if (rc != 0) {
        return MEMTX_ERROR;
    }
    *value = data;
    return MEMTX_OK;
}

static MemTxResult scu_state_a_write(void *opaque, hwaddr offset, uint64_t value,
                                     unsigned size, MemTxAttrs attrs)
{
    CpScuStateAWindow *window = opaque;
    CpScuStateA *s = window->dev;
    int rc = offset == 0 ? 0 : -1;
    (void)size;
    (void)attrs;
    if (rc == 0) {
        s->state[window->word] = (uint32_t)value;
    }
    observe(s, window->word, "write", offset, value, rc);
    return rc == 0 ? MEMTX_OK : MEMTX_ERROR;
}

static const MemoryRegionOps scu_state_a_ops = {
    .read_with_attrs = scu_state_a_read,
    .write_with_attrs = scu_state_a_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = { .min_access_size = 4, .max_access_size = 4, .unaligned = false },
    .impl = { .min_access_size = 4, .max_access_size = 4, .unaligned = false },
};

static void scu_state_a_reset(DeviceState *dev)
{
    CpScuStateA *s = CP_SCU_STATE_A(dev);
    for (unsigned word = 0; word < CP_SCU_STATE_A_WORDS; word++) {
        s->state[word] = 0; /* Model reset only; the physical reset and real A values are UNKNOWN. */
    }
    s->logged = 0;
}

static void scu_state_a_realize(DeviceState *dev, Error **errp)
{
    CpScuStateA *s = CP_SCU_STATE_A(dev);
    (void)errp;
    scu_state_a_reset(dev);
    for (unsigned word = 0; word < CP_SCU_STATE_A_WORDS; word++) {
        s->windows[word].dev = s;
        s->windows[word].word = word;
        memory_region_init_io(&s->regs[word], OBJECT(dev), &scu_state_a_ops, &s->windows[word],
                              TYPE_CP_SCU_STATE_A, 4);
        sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs[word]);
    }
}

static const VMStateDescription scu_state_a_vmstate = {
    .name = TYPE_CP_SCU_STATE_A,
    .unmigratable = true,
};

static void scu_state_a_class_init(ObjectClass *klass, const void *data)
{
    DeviceClass *dc = DEVICE_CLASS(klass);
    (void)data;
    dc->realize = scu_state_a_realize;
    dc->vmsd = &scu_state_a_vmstate;
    device_class_set_legacy_reset(dc, scu_state_a_reset);
    dc->desc = "Opaque SCU A state latches at 0xf1388990/0xf13889c0 (model/qtest storage only)";
}

/* shortcut: migration is undefined; implement before restoring RAM snapshots. */
static const TypeInfo scu_state_a_type = {
    .name = TYPE_CP_SCU_STATE_A,
    .parent = TYPE_SYS_BUS_DEVICE,
    .instance_size = sizeof(CpScuStateA),
    .class_init = scu_state_a_class_init,
};

static void scu_state_a_register_types(void)
{
    type_register_static(&scu_state_a_type);
}
type_init(scu_state_a_register_types)
