/* SPDX-License-Identifier: GPL-2.0-or-later
 * r122: F493 bank control/status windows as an explicit last-written-intent
 * test shim.  The firmware accessors 7a7278/7a72a8/7a72ca/7a7298/7a72f6/7a7308
 * use per-bank offsets +0x04/+0x08/+0x0c/+0x10/+0xf4/+0xfc on bases
 * 0xf4830000/0xf4840000/0xf4850000.  Reads return the last written intent
 * (reset 0) as a test shim only; physical reset/read response, pending
 * producers and IRQ delivery remain unknown.  No IRQ, clock, timer or DmmCfg
 * side effect is generated.
 */
#include "qemu/osdep.h"
#include "qemu/module.h"
#include "hw/core/sysbus.h"

#define TYPE_A7C2_CP_F493_BANKCTL "a7c2-cp-f493-bankctl"
OBJECT_DECLARE_SIMPLE_TYPE(A7c2CpF493BankctlState, A7C2_CP_F493_BANKCTL)

#define BANKCTL_BANKS 3u
#define BANKCTL_WORDS 6u
#define BANKCTL_WINDOW_SIZE 4u
#define BANKCTL_LOG_CAP 512u

static const uint32_t bankctl_offsets[BANKCTL_WORDS] = {
    0x04u, 0x08u, 0x0cu, 0x10u, 0xf4u, 0xfcu
};

typedef struct A7c2CpF493BankctlWindow {
    A7c2CpF493BankctlState *dev;
    unsigned bank;
    unsigned word;
} A7c2CpF493BankctlWindow;

struct A7c2CpF493BankctlState {
    SysBusDevice parent_obj;
    MemoryRegion regs[BANKCTL_BANKS * BANKCTL_WORDS];
    A7c2CpF493BankctlWindow windows[BANKCTL_BANKS * BANKCTL_WORDS];
    uint32_t last_intent[BANKCTL_BANKS][BANKCTL_WORDS];
    unsigned logged;
};

static void bankctl_log(A7c2CpF493BankctlState *s, unsigned bank,
                        unsigned word, const char *operation, uint64_t value,
                        MemTxResult result)
{
    if (s->logged++ < BANKCTL_LOG_CAP) {
        fprintf(stderr, "CP_F493_BANKCTL profile=virtual-cp-f493-bankctl-intent-v1"
                " bank=%u offset=0x%x op=%s value=0x%" PRIx64 " result=%u"
                " readback_model=last-written-intent-test-shim"
                " read_response_known=0 physical_reset_known=0"
                " irq_generated=0 physical_compatible=0\n",
                bank, bankctl_offsets[word], operation, value,
                (unsigned)result);
    }
}

static bool bankctl_accepts(void *opaque, hwaddr offset, unsigned size,
                            bool is_write, MemTxAttrs attrs)
{
    A7c2CpF493BankctlWindow *w = opaque;
    bool valid = offset == 0 && size == BANKCTL_WINDOW_SIZE;
    if (!valid) {
        bankctl_log(w->dev, w->bank, w->word, "reject-shape", 0, MEMTX_ERROR);
    }
    return valid;
}

static MemTxResult bankctl_read(void *opaque, hwaddr offset, uint64_t *data,
                                unsigned size, MemTxAttrs attrs)
{
    A7c2CpF493BankctlWindow *w = opaque;
    *data = w->dev->last_intent[w->bank][w->word];
    bankctl_log(w->dev, w->bank, w->word, "read-intent", *data, MEMTX_OK);
    return MEMTX_OK;
}

static MemTxResult bankctl_write(void *opaque, hwaddr offset, uint64_t value,
                                 unsigned size, MemTxAttrs attrs)
{
    A7c2CpF493BankctlWindow *w = opaque;
    w->dev->last_intent[w->bank][w->word] = (uint32_t)value;
    bankctl_log(w->dev, w->bank, w->word, "write-intent", value, MEMTX_OK);
    return MEMTX_OK;
}

static const MemoryRegionOps bankctl_ops = {
    .read_with_attrs = bankctl_read,
    .write_with_attrs = bankctl_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = {
        .min_access_size = 1,
        .max_access_size = 8,
        .unaligned = true,
        .accepts = bankctl_accepts,
    },
    .impl = {
        .min_access_size = 1,
        .max_access_size = 8,
        .unaligned = true,
    },
};

static void bankctl_reset(DeviceState *dev)
{
    A7c2CpF493BankctlState *s = A7C2_CP_F493_BANKCTL(dev);
    memset(s->last_intent, 0, sizeof(s->last_intent));
    s->logged = 0;
}

static void bankctl_init(Object *object)
{
    A7c2CpF493BankctlState *s = A7C2_CP_F493_BANKCTL(object);
    for (unsigned bank = 0; bank < BANKCTL_BANKS; bank++) {
        for (unsigned word = 0; word < BANKCTL_WORDS; word++) {
            unsigned index = bank * BANKCTL_WORDS + word;
            A7c2CpF493BankctlWindow *w = &s->windows[index];
            w->dev = s;
            w->bank = bank;
            w->word = word;
            memory_region_init_io(&s->regs[index], object, &bankctl_ops, w,
                                  TYPE_A7C2_CP_F493_BANKCTL,
                                  BANKCTL_WINDOW_SIZE);
            sysbus_init_mmio(SYS_BUS_DEVICE(object), &s->regs[index]);
        }
    }
}

static void bankctl_class_init(ObjectClass *klass, const void *data)
{
    DeviceClass *dc = DEVICE_CLASS(klass);
    dc->desc = "r122 F493 bank control/status last-written-intent test shim; no IRQ";
    device_class_set_legacy_reset(dc, bankctl_reset);
}

static const TypeInfo bankctl_type = {
    .name = TYPE_A7C2_CP_F493_BANKCTL,
    .parent = TYPE_SYS_BUS_DEVICE,
    .instance_size = sizeof(A7c2CpF493BankctlState),
    .instance_init = bankctl_init,
    .class_init = bankctl_class_init,
};

static void bankctl_register_types(void)
{
    type_register_static(&bankctl_type);
}

type_init(bankctl_register_types)
