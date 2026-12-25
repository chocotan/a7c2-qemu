/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Independent SRST_MISC CLR write-only candidate; all guest reads are rejected. */
#include "qemu/osdep.h"
#include "qemu/module.h"
#include "hw/core/sysbus.h"
#include "migration/vmstate.h"
#include "srst-misc-clr.h"

#define TYPE_CP_SRST_MISC_CLR "a7c2-cp-srst-misc-clr"
OBJECT_DECLARE_SIMPLE_TYPE(CpSrstMiscClrState, CP_SRST_MISC_CLR)
struct CpSrstMiscClrState {
    SysBusDevice parent_obj;
    MemoryRegion regs;
    struct srst_misc_clr state;
    unsigned logged;
};

static void observe(CpSrstMiscClrState *s, const char *op, hwaddr offset, uint64_t value, int result)
{
    if (s->logged++ < SRST_MISC_CLR_LOG_CAP) {
        fprintf(stderr, "CP_SRST_MISC_CLR profile=virtual-cp-srst-misc-clr-v1 op=%s offset=0x%" HWADDR_PRIx
                " value=0x%" PRIx64 " result=%d physical_reset_known=0 side_effects=0 physical_compatible=0\n",
                op, offset, value, result);
    }
}

static bool srst_misc_clr_accepts(void *opaque, hwaddr offset, unsigned size,
                                  bool is_write, MemTxAttrs attrs)
{
    (void)opaque;
    (void)is_write;
    (void)attrs;
    return offset == 0 && size == 4;
}

static MemTxResult srst_misc_clr_mmio_read(void *opaque, hwaddr offset, uint64_t *value,
                                           unsigned size, MemTxAttrs attrs)
{
    CpSrstMiscClrState *s = opaque;
    uint32_t data = 0;
    int rc = SRST_MISC_CLR_ERR_ACCESS;

    (void)value;
    if (srst_misc_clr_accepts(opaque, offset, size, false, attrs)) {
        rc = srst_misc_clr_read(&s->state, offset, &data);
    }
    observe(s, "read", offset, data, rc);
    return MEMTX_ERROR; /* There is deliberately no successful guest read-back path. */
}

static MemTxResult srst_misc_clr_mmio_write(void *opaque, hwaddr offset, uint64_t value,
                                            unsigned size, MemTxAttrs attrs)
{
    CpSrstMiscClrState *s = opaque;
    int rc = SRST_MISC_CLR_ERR_ACCESS;

    if (srst_misc_clr_accepts(opaque, offset, size, true, attrs)) {
        rc = srst_misc_clr_write(&s->state, offset, value);
    }
    observe(s, "write", offset, value, rc);
    return rc == SRST_MISC_CLR_OK ? MEMTX_OK : MEMTX_ERROR;
}

static const MemoryRegionOps srst_misc_clr_ops = {
    .read_with_attrs = srst_misc_clr_mmio_read,
    .write_with_attrs = srst_misc_clr_mmio_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = { .min_access_size = 4, .max_access_size = 4, .unaligned = false, .accepts = srst_misc_clr_accepts },
    .impl = { .min_access_size = 4, .max_access_size = 4, .unaligned = false },
};

static void srst_misc_clr_device_reset(DeviceState *dev)
{
    CpSrstMiscClrState *s = CP_SRST_MISC_CLR(dev);

    (void)srst_misc_clr_init(&s->state);
    s->logged = 0;
}

static void srst_misc_clr_realize(DeviceState *dev, Error **errp)
{
    CpSrstMiscClrState *s = CP_SRST_MISC_CLR(dev);

    (void)errp;
    srst_misc_clr_device_reset(dev);
    memory_region_init_io(&s->regs, OBJECT(dev), &srst_misc_clr_ops, s,
                          TYPE_CP_SRST_MISC_CLR, SRST_MISC_CLR_WINDOW_SIZE);
    sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs);
}

static const VMStateDescription srst_misc_clr_vmstate = {
    .name = TYPE_CP_SRST_MISC_CLR,
    .unmigratable = true,
};

static void srst_misc_clr_class_init(ObjectClass *klass, const void *data)
{
    DeviceClass *dc = DEVICE_CLASS(klass);
    (void)data;
    dc->realize = srst_misc_clr_realize;
    dc->vmsd = &srst_misc_clr_vmstate;
    device_class_set_legacy_reset(dc, srst_misc_clr_device_reset);
    dc->desc = "Write-only SRST_MISC CLR candidate (diagnostic state only, no guest read-back)";
}

/* shortcut: migration is undefined; implement before restoring RAM snapshots. */
static const TypeInfo srst_misc_clr_type = {
    .name = TYPE_CP_SRST_MISC_CLR,
    .parent = TYPE_SYS_BUS_DEVICE,
    .instance_size = sizeof(CpSrstMiscClrState),
    .class_init = srst_misc_clr_class_init,
};

static void srst_misc_clr_register_types(void)
{
    type_register_static(&srst_misc_clr_type);
}
type_init(srst_misc_clr_register_types)
