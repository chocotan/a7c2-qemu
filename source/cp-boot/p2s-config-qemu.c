/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Cold CP experiment only. No transfer engine, events, ACK or IRQ output. */
#include "qemu/osdep.h"
#include "qemu/module.h"
#include "hw/core/sysbus.h"
#include "migration/vmstate.h"

#define TYPE_CP_P2S "a7c2-cp-p2s-config"
/* Keep the seven possible preceding starts of a whole 64-bit access in
 * the same region. Fragments already split upstream are not identifiable. */
#define P2S_CLEAR 7u
#define P2S_ENABLE (P2S_CLEAR + 4u)
OBJECT_DECLARE_SIMPLE_TYPE(CpP2s, CP_P2S)
struct CpP2s {
    SysBusDevice parent_obj;
    MemoryRegion regs;
    bool enabled;
};

static bool accepts(void *opaque, hwaddr off, unsigned size, bool write, MemTxAttrs attrs)
{
    if (size == 4 && (off == P2S_CLEAR || off == P2S_ENABLE)) {
        return true;
    }
    fprintf(stderr, "CP_P2S reject-%s offset=%" HWADDR_PRIu " size=%u\n",
            write ? "write" : "read", off, size);
    return false;
}

static MemTxResult read_config(void *opaque, hwaddr off, uint64_t *data,
                               unsigned size, MemTxAttrs attrs)
{
    CpP2s *s = opaque;
    if (!accepts(s, off, size, false, attrs)) {
        return MEMTX_ERROR;
    }
    /* The event set is empty by construction, not a hardware reset claim. */
    *data = off == P2S_ENABLE && s->enabled;
    fprintf(stderr, "CP_P2S read reg=%s value=%u\n",
            off == P2S_ENABLE ? "908" : "904", (unsigned)*data);
    return MEMTX_OK;
}

static MemTxResult write_config(void *opaque, hwaddr off, uint64_t data,
                                unsigned size, MemTxAttrs attrs)
{
    CpP2s *s = opaque;
    if (!accepts(s, off, size, true, attrs) || data > 1 ||
        (off == P2S_CLEAR && data != 1)) {
        fprintf(stderr, "CP_P2S reject-data offset=%" HWADDR_PRIu " value=%" PRIu64 "\n",
                off, data);
        return MEMTX_ERROR;
    }
    if (off == P2S_ENABLE) {
        s->enabled = data;
    }
    /* 904 bit 0 records a software request only. No pending state to clear. */
    fprintf(stderr, "CP_P2S %s value=%u\n",
            off == P2S_ENABLE ? "write reg=908" : "clear-request reg=904", (unsigned)data);
    return MEMTX_OK;
}

static const MemoryRegionOps ops = {
    .read_with_attrs = read_config,
    .write_with_attrs = write_config,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = { .min_access_size = 1, .max_access_size = 8, .unaligned = true, .accepts = accepts },
    .impl = { .min_access_size = 4, .max_access_size = 4, .unaligned = true },
};

static void p2s_reset(DeviceState *dev)
{
    CP_P2S(dev)->enabled = false;
}

static void p2s_realize(DeviceState *dev, Error **errp)
{
    CpP2s *s = CP_P2S(dev);
    p2s_reset(dev);
    memory_region_init_io(&s->regs, OBJECT(dev), &ops, s, TYPE_CP_P2S, P2S_ENABLE + 4);
    sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs);
}

static const VMStateDescription vmstate = { .name = TYPE_CP_P2S, .unmigratable = true };

static void p2s_class_init(ObjectClass *klass, const void *data)
{
    DeviceClass *dc = DEVICE_CLASS(klass);
    dc->realize = p2s_realize;
    dc->vmsd = &vmstate;
    dc->user_creatable = false;
    dc->desc = "Experimental native CP P2S empty-event interrupt configuration";
    device_class_set_legacy_reset(dc, p2s_reset);
}

static const TypeInfo p2s_type = {
    .name = TYPE_CP_P2S,
    .parent = TYPE_SYS_BUS_DEVICE,
    .instance_size = sizeof(CpP2s),
    .class_init = p2s_class_init,
};

static void register_p2s(void)
{
    type_register_static(&p2s_type);
}
type_init(register_p2s)
