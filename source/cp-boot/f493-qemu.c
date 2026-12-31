/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Independent F493 configuration device; not part of HTP or SCU. */
#include "qemu/osdep.h"
#include "qemu/module.h"
#include "hw/core/sysbus.h"
#include "migration/vmstate.h"
#include "f493.h"

#define TYPE_CP_F493_CONFIG "a7c2-cp-f493-config"
OBJECT_DECLARE_SIMPLE_TYPE(CpF493ConfigState, CP_F493_CONFIG)
typedef struct CpF493ConfigWindow {
    CpF493ConfigState *dev;
    unsigned word;
} CpF493ConfigWindow;
struct CpF493ConfigState {
    SysBusDevice parent_obj;
    MemoryRegion regs[F493_CONFIG_WORD_COUNT];
    CpF493ConfigWindow windows[F493_CONFIG_WORD_COUNT];
    struct f493_config state;
    unsigned logged;
};

static void observe(CpF493ConfigState *s, unsigned word, const char *op, uint64_t value, int result)
{
    static const char *const names[] = { "ec", "e4", "e8", "bank0_100", "bank0_f8", "bank1_100", "bank1_f8", "bank2_100", "bank2_f8", "bch7_high_14c", "bch7_low_148",
        "bank2_a3_select", "bank2_input20_config", "bank0_a3_select", "bank0_input21_config", "bank1_058", "bank1_0d8", "bank0_054" };
    _Static_assert(ARRAY_SIZE(names) == F493_CONFIG_WORD_COUNT, "Missing F493 log label");
    if (s->logged++ < F493_CONFIG_LOG_CAP) {
        fprintf(stderr, "CP_F493_CONFIG profile=virtual-cp-f493-config-v1"
                " word=%s op=%s offset=0x0 value=0x%" PRIx64 " result=%d"
                " physical_reset_known=0 side_effects=0 physical_compatible=0\n",
                names[word], op, value, result);
    }
}

/* Reject intact requests starting up to seven bytes before a write-only word. */
#define A_PREFIX 7u
static bool a_config_word(unsigned word)
{
    return word >= F493_CONFIG_WORD_BANK2_A3_SELECT && word <= F493_CONFIG_WORD_BANK0_054;
}

static bool f493_config_accepts(void *opaque, hwaddr offset, unsigned size,
                                bool is_write, MemTxAttrs attrs)
{
    CpF493ConfigWindow *window = opaque;
    if (a_config_word(window->word)) {
        return is_write && offset == A_PREFIX && size == 4;
    }
    return offset == 0 && size == 4;
}

static MemTxResult f493_config_mmio_read(void *opaque, hwaddr offset, uint64_t *value,
                                         unsigned size, MemTxAttrs attrs)
{
    CpF493ConfigWindow *window = opaque;
    uint32_t data = 0;
    int rc = F493_CONFIG_ERR_ACCESS;

    if (f493_config_accepts(opaque, offset, size, false, attrs)) {
        rc = f493_config_read_word(&window->dev->state, window->word, offset, &data);
    }
    observe(window->dev, window->word, "read", data, rc);
    if (rc != F493_CONFIG_OK) {
        return MEMTX_ERROR;
    }
    *value = data;
    return MEMTX_OK;
}

static MemTxResult f493_config_mmio_write(void *opaque, hwaddr offset, uint64_t value,
                                          unsigned size, MemTxAttrs attrs)
{
    CpF493ConfigWindow *window = opaque;
    int rc = F493_CONFIG_ERR_ACCESS;

    if (f493_config_accepts(opaque, offset, size, true, attrs)) {
        rc = f493_config_write_word(&window->dev->state, window->word, 0, value);
    }
    observe(window->dev, window->word, "write", value, rc);
    return rc == F493_CONFIG_OK ? MEMTX_OK : MEMTX_ERROR;
}

static const MemoryRegionOps f493_config_ops = {
    .read_with_attrs = f493_config_mmio_read,
    .write_with_attrs = f493_config_mmio_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = { .min_access_size = 4, .max_access_size = 4, .unaligned = false, .accepts = f493_config_accepts },
    .impl = { .min_access_size = 4, .max_access_size = 4, .unaligned = false },
};

static const MemoryRegionOps a_config_ops = {
    .write_with_attrs = f493_config_mmio_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = { .max_access_size = 8, .unaligned = true, .accepts = f493_config_accepts },
    .impl = { .min_access_size = 4, .max_access_size = 4, .unaligned = true },
};

#define BANK0_A3_SHARED_SIZE 0x13u
static bool bank0_a3_shared_accepts(void *opaque, hwaddr offset, unsigned size,
                                    bool is_write, MemTxAttrs attrs)
{
    return is_write && size == 4 && (offset == 0x7 || offset == 0xf);
}

static MemTxResult bank0_a3_shared_write(void *opaque, hwaddr offset, uint64_t value,
                                         unsigned size, MemTxAttrs attrs)
{
    CpF493ConfigState *s = opaque;
    unsigned word = offset == 0x7 ? F493_CONFIG_WORD_BANK0_A3_SELECT : F493_CONFIG_WORD_BANK0_054;
    int rc = f493_config_write_word(&s->state, word, 0, value);
    observe(s, word, "write", value, rc);
    return rc == F493_CONFIG_OK ? MEMTX_OK : MEMTX_ERROR;
}

static const MemoryRegionOps bank0_a3_shared_ops = {
    .write_with_attrs = bank0_a3_shared_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = { .max_access_size = 8, .unaligned = true, .accepts = bank0_a3_shared_accepts },
    .impl = { .min_access_size = 4, .max_access_size = 4, .unaligned = true },
};

static void f493_config_device_reset(DeviceState *dev)
{
    CpF493ConfigState *s = CP_F493_CONFIG(dev);

    (void)f493_config_init(&s->state);
    s->logged = 0;
}

static void f493_config_realize(DeviceState *dev, Error **errp)
{
    CpF493ConfigState *s = CP_F493_CONFIG(dev);

    (void)errp;
    f493_config_device_reset(dev);
    for (unsigned word = 0; word < F493_CONFIG_WORD_COUNT; word++) {
        if (word == F493_CONFIG_WORD_BANK0_A3_SELECT) {
            memory_region_init_io(&s->regs[word], OBJECT(dev), &bank0_a3_shared_ops, s,
                                  TYPE_CP_F493_CONFIG, BANK0_A3_SHARED_SIZE);
            sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs[word]);
            continue;
        }
        if (word == F493_CONFIG_WORD_BANK0_054) {
            continue;  // dispatched by the shared bank0 A3 region, not a second overlapping slot
        }
        CpF493ConfigWindow *window = &s->windows[word];
        bool write_only = a_config_word(word);
        window->dev = s;
        window->word = word;
        memory_region_init_io(&s->regs[word], OBJECT(dev), write_only ? &a_config_ops : &f493_config_ops,
                              window, TYPE_CP_F493_CONFIG, F493_CONFIG_WINDOW_SIZE + (write_only ? A_PREFIX : 0));
        sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs[word]);
    }
}

static const VMStateDescription f493_config_vmstate = {
    .name = TYPE_CP_F493_CONFIG,
    .unmigratable = true,
};

static void f493_config_class_init(ObjectClass *klass, const void *data)
{
    DeviceClass *dc = DEVICE_CLASS(klass);

    (void)data;
    dc->realize = f493_config_realize;
    dc->vmsd = &f493_config_vmstate;
    device_class_set_legacy_reset(dc, f493_config_device_reset);
    dc->desc = "Opaque F493 configuration words (bank0/bank1/bank2 storage only)";
}

/* shortcut: migration is undefined; implement it before restoring RAM snapshots. */
static const TypeInfo f493_config_type = {
    .name = TYPE_CP_F493_CONFIG,
    .parent = TYPE_SYS_BUS_DEVICE,
    .instance_size = sizeof(CpF493ConfigState),
    .class_init = f493_config_class_init,
};

static void f493_config_register_types(void)
{
    type_register_static(&f493_config_type);
}
type_init(f493_config_register_types)
