/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Independent ADC bank0 CLKCTL configuration latches (two independent 4KiB pages at 0xf1040000 and 0xf1041000, aligned halfword only). */
#include "qemu/osdep.h"
#include "qemu/module.h"
#include "hw/core/sysbus.h"
#include "migration/vmstate.h"
#include "adc-clkctl.h"

#define TYPE_CP_ADC_CLKCTL "a7c2-cp-adc-clkctl"
OBJECT_DECLARE_SIMPLE_TYPE(CpAdcClkctlState, CP_ADC_CLKCTL)
struct CpAdcClkctlState {
    SysBusDevice parent_obj;
    MemoryRegion regs;
    MemoryRegion regs_bank1;
    struct adc_clkctl state;
    struct adc_clkctl state_bank1;
    unsigned logged;
};

static void observe(CpAdcClkctlState *s, unsigned bank, unsigned word, const char *op, hwaddr offset, uint64_t value, int result)
{
    /* Bounded log: the r103 two-page qtest is 513 transactions = 254 per page plus 5 isolation accesses. */
    if (s->logged++ < ADC_CLKCTL_LOG_CAP) {
        fprintf(stderr, "CP_ADC_CLKCTL profile=virtual-cp-adc-clkctl-v1 bank=%u word=%s op=%s offset=0x%" HWADDR_PRIx
                " value=0x%" PRIx64 " result=%d physical_reset_known=0 side_effects=0 physical_compatible=0\n",
                bank, word == ADC_CLKCTL_WORD_00 ? "00" : word == ADC_CLKCTL_WORD_04 ? "04" : word == ADC_CLKCTL_WORD_08 ? "08" : word == ADC_CLKCTL_WORD_0C ? "0c" : word == ADC_CLKCTL_WORD_44 ? "44" : word == ADC_CLKCTL_WORD_48 ? "48" : word == ADC_CLKCTL_WORD_50 ? "50" : "4c", op, offset, value, result);
    }
}

static bool adc_clkctl_accepts(void *opaque, hwaddr offset, unsigned size,
                               bool is_write, MemTxAttrs attrs)
{
    (void)opaque;
    (void)is_write;
    (void)attrs;
    /* valid.max_access_size = 4 below presents a whole 32-bit access here and rejects it. */
    return size == 2 && (offset == ADC_CLKCTL_PAGE_OFFSET_00 || offset == ADC_CLKCTL_PAGE_OFFSET_04 ||
                         offset == ADC_CLKCTL_PAGE_OFFSET_08 || offset == ADC_CLKCTL_PAGE_OFFSET_0C ||
                         offset == ADC_CLKCTL_PAGE_OFFSET_44 || offset == ADC_CLKCTL_PAGE_OFFSET_48 ||
                         offset == ADC_CLKCTL_PAGE_OFFSET_4C || offset == ADC_CLKCTL_PAGE_OFFSET_50);
}

static MemTxResult adc_clkctl_mmio_read_common(CpAdcClkctlState *s, unsigned bank, hwaddr offset,
                                               uint64_t *value, unsigned size, MemTxAttrs attrs)
{
    struct adc_clkctl *core = bank ? &s->state_bank1 : &s->state;
    unsigned word = offset == ADC_CLKCTL_PAGE_OFFSET_4C ? ADC_CLKCTL_WORD_4C :
                    offset == ADC_CLKCTL_PAGE_OFFSET_48 ? ADC_CLKCTL_WORD_48 :
                    offset == ADC_CLKCTL_PAGE_OFFSET_44 ? ADC_CLKCTL_WORD_44 :
                    offset == ADC_CLKCTL_PAGE_OFFSET_50 ? ADC_CLKCTL_WORD_50 :
                    offset == ADC_CLKCTL_PAGE_OFFSET_00 ? ADC_CLKCTL_WORD_00 :
                    offset == ADC_CLKCTL_PAGE_OFFSET_04 ? ADC_CLKCTL_WORD_04 :
                    offset == ADC_CLKCTL_PAGE_OFFSET_08 ? ADC_CLKCTL_WORD_08 : ADC_CLKCTL_WORD_0C;
    uint16_t data = 0;
    int rc = ADC_CLKCTL_ERR_ACCESS;

    if (adc_clkctl_accepts(s, offset, size, false, attrs)) {
        rc = adc_clkctl_read_word(core, word, 0, &data);
    }
    observe(s, bank, word, "read", offset, data, rc);
    if (rc != ADC_CLKCTL_OK) {
        return MEMTX_ERROR;
    }
    *value = data;
    return MEMTX_OK;
}

static MemTxResult adc_clkctl_mmio_write_common(CpAdcClkctlState *s, unsigned bank, hwaddr offset,
                                                uint64_t value, unsigned size, MemTxAttrs attrs)
{
    struct adc_clkctl *core = bank ? &s->state_bank1 : &s->state;
    unsigned word = offset == ADC_CLKCTL_PAGE_OFFSET_4C ? ADC_CLKCTL_WORD_4C :
                    offset == ADC_CLKCTL_PAGE_OFFSET_48 ? ADC_CLKCTL_WORD_48 :
                    offset == ADC_CLKCTL_PAGE_OFFSET_44 ? ADC_CLKCTL_WORD_44 :
                    offset == ADC_CLKCTL_PAGE_OFFSET_50 ? ADC_CLKCTL_WORD_50 :
                    offset == ADC_CLKCTL_PAGE_OFFSET_00 ? ADC_CLKCTL_WORD_00 :
                    offset == ADC_CLKCTL_PAGE_OFFSET_04 ? ADC_CLKCTL_WORD_04 :
                    offset == ADC_CLKCTL_PAGE_OFFSET_08 ? ADC_CLKCTL_WORD_08 : ADC_CLKCTL_WORD_0C;
    int rc = ADC_CLKCTL_ERR_ACCESS;

    if (adc_clkctl_accepts(s, offset, size, true, attrs)) {
        rc = adc_clkctl_write_word(core, word, 0, (uint16_t)value);
    }
    observe(s, bank, word, "write", offset, value, rc);
    return rc == ADC_CLKCTL_OK ? MEMTX_OK : MEMTX_ERROR;
}

static MemTxResult adc_clkctl_mmio_read(void *opaque, hwaddr offset, uint64_t *value,
                                        unsigned size, MemTxAttrs attrs)
{
    return adc_clkctl_mmio_read_common(opaque, 0, offset, value, size, attrs);
}

static MemTxResult adc_clkctl_mmio_write(void *opaque, hwaddr offset, uint64_t value,
                                         unsigned size, MemTxAttrs attrs)
{
    return adc_clkctl_mmio_write_common(opaque, 0, offset, value, size, attrs);
}

static MemTxResult adc_clkctl_mmio_read_bank1(void *opaque, hwaddr offset, uint64_t *value,
                                              unsigned size, MemTxAttrs attrs)
{
    return adc_clkctl_mmio_read_common(opaque, 1, offset, value, size, attrs);
}

static MemTxResult adc_clkctl_mmio_write_bank1(void *opaque, hwaddr offset, uint64_t value,
                                               unsigned size, MemTxAttrs attrs)
{
    return adc_clkctl_mmio_write_common(opaque, 1, offset, value, size, attrs);
}

static const MemoryRegionOps adc_clkctl_ops = {
    .read_with_attrs = adc_clkctl_mmio_read,
    .write_with_attrs = adc_clkctl_mmio_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    /* valid.max_access_size = 4 lets a 32-bit access reach accepts unsplit and be rejected as a whole. */
    .valid = { .min_access_size = 2, .max_access_size = 4, .unaligned = false, .accepts = adc_clkctl_accepts },
    .impl = { .min_access_size = 2, .max_access_size = 4, .unaligned = false },
};

static const MemoryRegionOps adc_clkctl_ops_bank1 = {
    .read_with_attrs = adc_clkctl_mmio_read_bank1,
    .write_with_attrs = adc_clkctl_mmio_write_bank1,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = { .min_access_size = 2, .max_access_size = 4, .unaligned = false, .accepts = adc_clkctl_accepts },
    .impl = { .min_access_size = 2, .max_access_size = 4, .unaligned = false },
};

static void adc_clkctl_device_reset(DeviceState *dev)
{
    CpAdcClkctlState *s = CP_ADC_CLKCTL(dev);

    (void)adc_clkctl_init(&s->state);
    (void)adc_clkctl_init(&s->state_bank1);
    s->logged = 0;
}

static void adc_clkctl_realize(DeviceState *dev, Error **errp)
{
    CpAdcClkctlState *s = CP_ADC_CLKCTL(dev);

    (void)errp;
    adc_clkctl_device_reset(dev);
    /* A sub-page MMIO region is wrapped by QEMU's subpage mechanism, which re-dispatches a 32-bit access
     * as separate halfwords that each pass the accepts callback (observed in the r94/r95 qtests). Use a
     * full-page region so accesses reach the accepts callback unsplit; it accepts only 0x00/0x04/0x08/0x0c/0x44/0x48/0x4c/0x50 and size 2 on each page,
     * i.e. exactly the eight independent CLKCTL halfwords per bank; bank0 and bank1 state never shared. Every other offset in the page is rejected. */
    memory_region_init_io(&s->regs, OBJECT(dev), &adc_clkctl_ops, s,
                          TYPE_CP_ADC_CLKCTL, 0x1000);
    memory_region_init_io(&s->regs_bank1, OBJECT(dev), &adc_clkctl_ops_bank1, s,
                          TYPE_CP_ADC_CLKCTL "-bank1", 0x1000);
    /* Mapped at page bases 0xf1040000 and 0xf1041000; only the eight halfwords inside each page are accepted. */
    sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs);
    sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs_bank1);
}

static const VMStateDescription adc_clkctl_vmstate = {
    .name = TYPE_CP_ADC_CLKCTL,
    .unmigratable = true,
};

static void adc_clkctl_class_init(ObjectClass *klass, const void *data)
{
    DeviceClass *dc = DEVICE_CLASS(klass);
    (void)data;
    dc->realize = adc_clkctl_realize;
    dc->vmsd = &adc_clkctl_vmstate;
    device_class_set_legacy_reset(dc, adc_clkctl_device_reset);
    dc->desc = "Opaque ADC bank0 CLKCTL configuration latches on two independent pages 0xf1040000/0xf1041000 (model/qtest storage only)";
}

/* shortcut: migration is undefined; implement before restoring RAM snapshots. */
static const TypeInfo adc_clkctl_type = {
    .name = TYPE_CP_ADC_CLKCTL,
    .parent = TYPE_SYS_BUS_DEVICE,
    .instance_size = sizeof(CpAdcClkctlState),
    .class_init = adc_clkctl_class_init,
};

static void adc_clkctl_register_types(void)
{
    type_register_static(&adc_clkctl_type);
}
type_init(adc_clkctl_register_types)
