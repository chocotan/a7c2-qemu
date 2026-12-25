/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Independent GPIO1 word latches (FUNC 0xf101e030, DIR 0xf101e000); no GPIO18 state or side effects. */
#include "qemu/osdep.h"
#include "qemu/module.h"
#include "hw/core/sysbus.h"
#include "migration/vmstate.h"
#include "gpio1-func.h"

#define TYPE_CP_GPIO1_FUNC "a7c2-cp-gpio1-func"
OBJECT_DECLARE_SIMPLE_TYPE(CpGpio1FuncState, CP_GPIO1_FUNC)
typedef struct CpGpio1FuncWindow {
    CpGpio1FuncState *dev;
    unsigned word;
} CpGpio1FuncWindow;
struct CpGpio1FuncState {
    SysBusDevice parent_obj;
    MemoryRegion regs[CP_GPIO1_WORD_COUNT];
    CpGpio1FuncWindow windows[CP_GPIO1_WORD_COUNT];
    struct cp_gpio1_func state;
    unsigned logged;
};

static void observe(CpGpio1FuncState *s, unsigned word, const char *op, hwaddr offset,
                    uint64_t value, int result)
{
    static const char *const names[] = { "dir", "func", "inen" };
    /* Bounded log: the full gpio1 qtest is 53 transactions (dir 18 + func 21 + inen 14); 48 was the r88 cap. */
    if (s->logged++ < 64) {
        fprintf(stderr, "CP_GPIO1 profile=virtual-cp-gpio1-func-v1 word=%s op=%s offset=0x%" HWADDR_PRIx
                " value=0x%" PRIx64 " result=%d physical_reset_known=0 side_effects=0 physical_compatible=0\n",
                names[word], op, offset, value, result);
    }
}

static MemTxResult gpio1_func_read(void *opaque, hwaddr offset, uint64_t *value,
                                   unsigned size, MemTxAttrs attrs)
{
    CpGpio1FuncWindow *window = opaque;
    CpGpio1FuncState *s = window->dev;
    uint32_t data = 0;
    int rc = cp_gpio1_func_read_word(&s->state, window->word, offset, &data);
    (void)attrs;
    observe(s, window->word, "read", offset, data, rc);
    if (rc != 0) {
        return MEMTX_ERROR;
    }
    *value = data;
    return MEMTX_OK;
}

static MemTxResult gpio1_func_write(void *opaque, hwaddr offset, uint64_t value,
                                    unsigned size, MemTxAttrs attrs)
{
    CpGpio1FuncWindow *window = opaque;
    CpGpio1FuncState *s = window->dev;
    int rc = cp_gpio1_func_write_word(&s->state, window->word, offset, value);
    (void)attrs;
    observe(s, window->word, "write", offset, value, rc);
    return rc == 0 ? MEMTX_OK : MEMTX_ERROR;
}

static const MemoryRegionOps gpio1_func_ops = {
    .read_with_attrs = gpio1_func_read,
    .write_with_attrs = gpio1_func_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = { .min_access_size = 4, .max_access_size = 4, .unaligned = false },
    .impl = { .min_access_size = 4, .max_access_size = 4, .unaligned = false },
};

static void gpio1_func_reset(DeviceState *dev)
{
    CpGpio1FuncState *s = CP_GPIO1_FUNC(dev);
    if (cp_gpio1_func_init(&s->state, CP_GPIO1_FUNC_PROFILE) != 0) {
        abort();
    }
    s->logged = 0;
}

static void gpio1_func_realize(DeviceState *dev, Error **errp)
{
    CpGpio1FuncState *s = CP_GPIO1_FUNC(dev);
    (void)errp;
    gpio1_func_reset(dev);
    for (unsigned word = 0; word < CP_GPIO1_WORD_COUNT; word++) {
        s->windows[word].dev = s;
        s->windows[word].word = word;
        memory_region_init_io(&s->regs[word], OBJECT(dev), &gpio1_func_ops, &s->windows[word],
                              TYPE_CP_GPIO1_FUNC, 4);
        sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs[word]);
    }
}

static const VMStateDescription gpio1_func_vmstate = {
    .name = TYPE_CP_GPIO1_FUNC,
    .unmigratable = true,
};

static void gpio1_func_class_init(ObjectClass *klass, const void *data)
{
    DeviceClass *dc = DEVICE_CLASS(klass);
    (void)data;
    dc->realize = gpio1_func_realize;
    dc->vmsd = &gpio1_func_vmstate;
    device_class_set_legacy_reset(dc, gpio1_func_reset);
    dc->desc = "Opaque GPIO1 DIR/FUNC/INEN latches (model/qtest storage only)";
}

/* shortcut: migration is undefined; implement before restoring RAM snapshots. */
static const TypeInfo gpio1_func_type = {
    .name = TYPE_CP_GPIO1_FUNC,
    .parent = TYPE_SYS_BUS_DEVICE,
    .instance_size = sizeof(CpGpio1FuncState),
    .class_init = gpio1_func_class_init,
};

static void gpio1_func_register_types(void)
{
    type_register_static(&gpio1_func_type);
}
type_init(gpio1_func_register_types)
