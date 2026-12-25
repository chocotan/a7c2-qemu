/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Independent ADC bank0 CLKCTL configuration latches (0xf104000c/0xf1040044/0xf1040048/0xf104004c, aligned halfword only). */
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
    struct adc_clkctl state;
    unsigned logged;
};

static void observe(CpAdcClkctlState *s, unsigned word, const char *op, hwaddr offset, uint64_t value, int result)
{
    /* Bounded log: the full host qtest is 136 transactions across the four words and all rejection probes. */
    if (s->logged++ < ADC_CLKCTL_LOG_CAP) {
        fprintf(stderr, "CP_ADC_CLKCTL profile=virtual-cp-adc-clkctl-v1 word=%s op=%s offset=0x%" HWADDR_PRIx
                " value=0x%" PRIx64 " result=%d physical_reset_known=0 side_effects=0 physical_compatible=0\n",
                word == ADC_CLKCTL_WORD_0C ? "0c" : word == ADC_CLKCTL_WORD_44 ? "44" : word == ADC_CLKCTL_WORD_48 ? "48" : "4c", op, offset, value, result);
    }
}

static bool adc_clkctl_accepts(void *opaque, hwaddr offset, unsigned size,
                               bool is_write, MemTxAttrs attrs)
{
    (void)opaque;
    (void)is_write;
    (void)attrs;
    /* valid.max_access_size = 4 below presents a whole 32-bit access here and rejects it. */
    return size == 2 && (offset == ADC_CLKCTL_PAGE_OFFSET_0C || offset == ADC_CLKCTL_PAGE_OFFSET_44 ||
                         offset == ADC_CLKCTL_PAGE_OFFSET_48 || offset == ADC_CLKCTL_PAGE_OFFSET_4C);
}

static MemTxResult adc_clkctl_mmio_read(void *opaque, hwaddr offset, uint64_t *value,
                                        unsigned size, MemTxAttrs attrs)
{
    CpAdcClkctlState *s = opaque;
    unsigned word = offset == ADC_CLKCTL_PAGE_OFFSET_4C ? ADC_CLKCTL_WORD_4C :
                    offset == ADC_CLKCTL_PAGE_OFFSET_48 ? ADC_CLKCTL_WORD_48 :
                    offset == ADC_CLKCTL_PAGE_OFFSET_44 ? ADC_CLKCTL_WORD_44 : ADC_CLKCTL_WORD_0C;
    uint16_t data = 0;
    int rc = ADC_CLKCTL_ERR_ACCESS;

    if (adc_clkctl_accepts(opaque, offset, size, false, attrs)) {
        rc = adc_clkctl_read_word(&s->state, word, 0, &data);
    }
    observe(s, word, "read", offset, data, rc);
    if (rc != ADC_CLKCTL_OK) {
        return MEMTX_ERROR;
    }
    *value = data;
    return MEMTX_OK;
}

static MemTxResult adc_clkctl_mmio_write(void *opaque, hwaddr offset, uint64_t value,
                                         unsigned size, MemTxAttrs attrs)
{
    CpAdcClkctlState *s = opaque;
    unsigned word = offset == ADC_CLKCTL_PAGE_OFFSET_4C ? ADC_CLKCTL_WORD_4C :
                    offset == ADC_CLKCTL_PAGE_OFFSET_48 ? ADC_CLKCTL_WORD_48 :
                    offset == ADC_CLKCTL_PAGE_OFFSET_44 ? ADC_CLKCTL_WORD_44 : ADC_CLKCTL_WORD_0C;
    int rc = ADC_CLKCTL_ERR_ACCESS;

    if (adc_clkctl_accepts(opaque, offset, size, true, attrs)) {
        rc = adc_clkctl_write_word(&s->state, word, 0, (uint16_t)value);
    }
    observe(s, word, "write", offset, value, rc);
    return rc == ADC_CLKCTL_OK ? MEMTX_OK : MEMTX_ERROR;
}

static const MemoryRegionOps adc_clkctl_ops = {
    .read_with_attrs = adc_clkctl_mmio_read,
    .write_with_attrs = adc_clkctl_mmio_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    /* valid.max_access_size = 4 lets a 32-bit access reach accepts unsplit and be rejected as a whole. */
    .valid = { .min_access_size = 2, .max_access_size = 4, .unaligned = false, .accepts = adc_clkctl_accepts },
    .impl = { .min_access_size = 2, .max_access_size = 4, .unaligned = false },
};

static void adc_clkctl_device_reset(DeviceState *dev)
{
    CpAdcClkctlState *s = CP_ADC_CLKCTL(dev);

    (void)adc_clkctl_init(&s->state);
    s->logged = 0;
}

static void adc_clkctl_realize(DeviceState *dev, Error **errp)
{
    CpAdcClkctlState *s = CP_ADC_CLKCTL(dev);

    (void)errp;
    adc_clkctl_device_reset(dev);
    /* A sub-page MMIO region is wrapped by QEMU's subpage mechanism, which re-dispatches a 32-bit access
     * as separate halfwords that each pass the accepts callback (observed in the r94/r95 qtests). Use a
     * full-page region so accesses reach the accepts callback unsplit; it accepts only 0x0c/0x44/0x48/0x4c and size 2,
     * i.e. exactly the four independent CLKCTL halfwords. Every other offset in the page is rejected. */
    memory_region_init_io(&s->regs, OBJECT(dev), &adc_clkctl_ops, s,
                          TYPE_CP_ADC_CLKCTL, 0x1000);
    /* Mapped at the page base 0xf1040000; only the four CLKCTL halfwords inside the page are accepted. */
    sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs);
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
    dc->desc = "Opaque ADC bank0 CLKCTL configuration latches at 0xf104000c/0xf1040044/0xf1040048/0xf104004c (model/qtest storage only)";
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
