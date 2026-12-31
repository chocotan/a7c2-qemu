/* SPDX-License-Identifier: GPL-2.0-or-later */
/* One generic opaque configuration word (a7c2-cp-opaque-reg): property "width" selects an aligned 32-bit word
 * or an aligned halfword. Plain last-write storage; no IRQ/ready/status/clock/reset side effects. */
#include "qemu/osdep.h"
#include "qemu/module.h"
#include "hw/core/sysbus.h"
#include "hw/core/qdev-properties.h"
#include "qapi/error.h"
#include "migration/vmstate.h"
#include "opaque-reg.h"

#define TYPE_CP_OPAQUE_REG "a7c2-cp-opaque-reg"
OBJECT_DECLARE_SIMPLE_TYPE(CpOpaqueRegState, CP_OPAQUE_REG)
struct CpOpaqueRegState {
    SysBusDevice parent_obj;
    MemoryRegion regs;
    struct opaque_reg state;
    uint32_t width;
    unsigned logged;
};

static void observe(CpOpaqueRegState *s, const char *op, hwaddr offset, uint64_t value, int result)
{
    if (s->logged++ < OPAQUE_REG_LOG_CAP) {
        fprintf(stderr, "CP_OPAQUE_REG profile=virtual-cp-opaque-reg-v1 width=%u op=%s offset=0x%" HWADDR_PRIx
                " value=0x%" PRIx64 " result=%d physical_reset_known=0 side_effects=0 physical_compatible=0\n",
                (unsigned)s->state.width, op, offset, value, result);
    }
}

static bool cp_opaque_reg_accepts(void *opaque, hwaddr offset, unsigned size,
                                  bool is_write, MemTxAttrs attrs)
{
    (void)is_write;
    (void)attrs;
    return opaque_reg_accepts(&((CpOpaqueRegState *)opaque)->state, offset, size);
}

static MemTxResult cp_opaque_reg_read(void *opaque, hwaddr offset, uint64_t *value,
                                      unsigned size, MemTxAttrs attrs)
{
    CpOpaqueRegState *s = opaque;
    uint32_t data = 0;
    int rc = OPAQUE_REG_ERR_ACCESS;

    if (cp_opaque_reg_accepts(opaque, offset, size, false, attrs)) {
        rc = opaque_reg_read(&s->state, offset, size, &data);
    }
    observe(s, "read", offset, data, rc);
    if (rc != OPAQUE_REG_OK) {
        return MEMTX_ERROR;
    }
    *value = data;
    return MEMTX_OK;
}

static MemTxResult cp_opaque_reg_write(void *opaque, hwaddr offset, uint64_t value,
                                       unsigned size, MemTxAttrs attrs)
{
    CpOpaqueRegState *s = opaque;
    int rc = OPAQUE_REG_ERR_ACCESS;

    if (cp_opaque_reg_accepts(opaque, offset, size, true, attrs)) {
        rc = opaque_reg_write(&s->state, offset, size, (uint32_t)value);
    }
    observe(s, "write", offset, value, rc);
    return rc == OPAQUE_REG_OK ? MEMTX_OK : MEMTX_ERROR;
}

static const MemoryRegionOps cp_opaque_reg_ops = {
    .read_with_attrs = cp_opaque_reg_read,
    .write_with_attrs = cp_opaque_reg_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    /* valid.max_access_size = 4 hands a whole 32-bit access to accepts, which rejects it for the halfword width.
     * unaligned = true on both sides stops memory_access_size() from align-splitting an access before it reaches
     * accepts (physmem.c); a misaligned 32-bit access starting inside the window is then rejected whole instead of
     * leaving its aligned halfword part behind. accepts itself only ever takes (register offset, width). */
    .valid = { .min_access_size = 2, .max_access_size = 4, .unaligned = true, .accepts = cp_opaque_reg_accepts },
    .impl = { .min_access_size = 2, .max_access_size = 4, .unaligned = true },
};

static void cp_opaque_reg_reset(DeviceState *dev)
{
    CpOpaqueRegState *s = CP_OPAQUE_REG(dev);

    /* realise validated the width; if it is ever wrong the word fails closed (every access rejected). */
    if (opaque_reg_init(&s->state, s->width) != OPAQUE_REG_OK) {
        memset(&s->state, 0, sizeof(s->state));
    }
    s->logged = 0;
}

static void cp_opaque_reg_realize(DeviceState *dev, Error **errp)
{
    CpOpaqueRegState *s = CP_OPAQUE_REG(dev);

    if (s->width != OPAQUE_REG_WIDTH16 && s->width != OPAQUE_REG_WIDTH32) {
        error_setg(errp, "a7c2-cp-opaque-reg width must be 2 or 4, got %u", (unsigned)s->width);
        return;
    }
    cp_opaque_reg_reset(dev);
    /* One 4-byte window per word; the register is its top `width` bytes and every other byte rejects whole.
     * The machine maps the window at (address + width - 4): full32 at the address, halfword two bytes below it. */
    memory_region_init_io(&s->regs, OBJECT(dev), &cp_opaque_reg_ops, s,
                          TYPE_CP_OPAQUE_REG, OPAQUE_REG_WINDOW_SIZE);
    sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs);
}

static const VMStateDescription cp_opaque_reg_vmstate = {
    .name = TYPE_CP_OPAQUE_REG,
    .unmigratable = true,
};

static const Property cp_opaque_reg_properties[] = {
    DEFINE_PROP_UINT32("width", CpOpaqueRegState, width, OPAQUE_REG_WIDTH32),
};

static void cp_opaque_reg_class_init(ObjectClass *klass, const void *data)
{
    DeviceClass *dc = DEVICE_CLASS(klass);

    (void)data;
    dc->desc = "Generic opaque configuration word (aligned 32-bit or halfword last-write storage, model/qtest only)";
    dc->realize = cp_opaque_reg_realize;
    dc->vmsd = &cp_opaque_reg_vmstate;
    device_class_set_legacy_reset(dc, cp_opaque_reg_reset);
    device_class_set_props(dc, cp_opaque_reg_properties);
}

/* shortcut: migration is undefined; implement it before restoring RAM snapshots. */
static const TypeInfo cp_opaque_reg_type = {
    .name = TYPE_CP_OPAQUE_REG,
    .parent = TYPE_SYS_BUS_DEVICE,
    .instance_size = sizeof(CpOpaqueRegState),
    .class_init = cp_opaque_reg_class_init,
};

static void cp_opaque_reg_register_types(void)
{
    type_register_static(&cp_opaque_reg_type);
}
type_init(cp_opaque_reg_register_types)
