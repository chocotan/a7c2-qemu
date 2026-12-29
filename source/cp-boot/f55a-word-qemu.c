/* SPDX-License-Identifier: GPL-2.0-or-later */
/* One virtual JPEG_R word per instance; no status, IRQ or firmware shadow handling. */
#include "qemu/osdep.h"
#include "qapi/error.h"
#include "qemu/module.h"
#include "hw/core/qdev-properties.h"
#include "hw/core/sysbus.h"
#include "migration/vmstate.h"
#include "f55a-word.h"

#define TYPE_CP_F55A_WORD "a7c2-cp-f55a-word"
#define F55A_MAX_ACCESS 8u
/* An intact access of up to 8 bytes can first overlap A from A-(8-1). */
#define F55A_REJECT_BYTES (F55A_MAX_ACCESS - 1u)
OBJECT_DECLARE_SIMPLE_TYPE(CpF55aWord, CP_F55A_WORD)
struct CpF55aWord {
    SysBusDevice parent_obj;
    MemoryRegion regs;
    MemoryRegion prefix;
    uint32_t word;
    unsigned logged;
    uint8_t bank;
};

static const char *const bank_tags[] = { "CP_F55A", "CP_F55B", "CP_F55C", "CP_F55D", "CP_F55E" };

static void observe(CpF55aWord *s, const char *op, hwaddr off, unsigned size, uint64_t data)
{
    if (s->logged < 1536) { /* Full boundary matrix includes before/after lane reads. */
        s->logged++;
        fprintf(stderr, "%s op=%s offset=0x%" HWADDR_PRIx " size=%u value=0x%" PRIx64 "\n",
                bank_tags[s->bank], op, off, size, data);
    }
}

static bool accepts(void *opaque, hwaddr off, unsigned size, bool write, MemTxAttrs attrs)
{
    if (!f55a_accepts(off, size, write)) {
        observe(opaque, write ? "reject-write" : "reject-read", off, size, 0);
        return false;
    }
    return true;
}

static MemTxResult read_lane(void *opaque, hwaddr off, uint64_t *data, unsigned size,
                             MemTxAttrs attrs)
{
    CpF55aWord *s = opaque;
    if (!f55a_read(s->word, off, size, data)) {
        return MEMTX_ERROR;
    }
    observe(s, "read", off, size, *data);
    return MEMTX_OK;
}

static MemTxResult write_word(void *opaque, hwaddr off, uint64_t data, unsigned size,
                              MemTxAttrs attrs)
{
    CpF55aWord *s = opaque;
    if (!f55a_write(&s->word, off, size, data)) {
        return MEMTX_ERROR;
    }
    observe(s, "write", off, size, data);
    return MEMTX_OK;
}

static const MemoryRegionOps ops = {
    .read_with_attrs = read_lane,
    .write_with_attrs = write_word,
    .endianness = DEVICE_LITTLE_ENDIAN,
    /* Let accepts reject whole wide/misaligned requests starting in this window.
     * Requests starting outside it can reach us as fragments from upstream. */
    .valid = { .min_access_size = 1, .max_access_size = F55A_MAX_ACCESS, .unaligned = true, .accepts = accepts },
    .impl = { .min_access_size = 1, .max_access_size = 4, .unaligned = true },
};

/* Reject whole accesses before the default 4-byte split can deliver a valid
 * R8/W32 tail. CUADRS and preceding bytes remain unimplemented: re-audit
 * overlap before modelling a neighbour. Already split inputs are out of scope. */
static bool reject_prefix(void *opaque, hwaddr off, unsigned size, bool write, MemTxAttrs attrs)
{
    CpF55aWord *s = opaque;
    fprintf(stderr, "%s op=prefix-%s offset=0x%" HWADDR_PRIx " size=%u value=0x0\n",
            bank_tags[s->bank], write ? "write" : "read", off, size);
    return false;
}

static const MemoryRegionOps prefix_ops = {
    .endianness = DEVICE_NATIVE_ENDIAN,
    .valid = { .min_access_size = 1, .max_access_size = F55A_MAX_ACCESS, .unaligned = true, .accepts = reject_prefix },
    .impl = { .min_access_size = 1, .max_access_size = 4, .unaligned = true },
};

static void f55a_reset(DeviceState *dev)
{
    CpF55aWord *s = CP_F55A_WORD(dev);
    s->word = 0; /* Experimental initial value; physical reset unknown. */
    s->logged = 0;
}

static void f55a_realize(DeviceState *dev, Error **errp)
{
    CpF55aWord *s = CP_F55A_WORD(dev);
    g_autofree char *name = NULL;
    g_autofree char *reject = NULL;

    if (s->bank >= ARRAY_SIZE(bank_tags)) {
        error_setg(errp, "Unknown JPEG_R bank %u", s->bank);
        return;
    }
    name = g_strdup_printf("a7c2-cp-f55%c-word", 'a' + s->bank);
    reject = g_strconcat(name, "-reject", NULL);
    f55a_reset(dev);
    memory_region_init_io(&s->regs, OBJECT(dev), &ops, s, name, 4);
    sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->regs);
    memory_region_init_io(&s->prefix, OBJECT(dev), &prefix_ops, s, reject, F55A_REJECT_BYTES);
    sysbus_init_mmio(SYS_BUS_DEVICE(dev), &s->prefix);
}

static const Property f55a_properties[] = {
    DEFINE_PROP_UINT8("jpeg-bank", CpF55aWord, bank, 0),
};

static const VMStateDescription f55a_vmstate = {
    .name = TYPE_CP_F55A_WORD,
    .unmigratable = true,
};

static void f55a_class_init(ObjectClass *klass, const void *data)
{
    DeviceClass *dc = DEVICE_CLASS(klass);
    dc->realize = f55a_realize;
    dc->vmsd = &f55a_vmstate;
    dc->desc = "Experimental CP JPEG_R byte-read / word-write storage";
    device_class_set_props(dc, f55a_properties);
    device_class_set_legacy_reset(dc, f55a_reset);
}

static const TypeInfo f55a_type = {
    .name = TYPE_CP_F55A_WORD,
    .parent = TYPE_SYS_BUS_DEVICE,
    .instance_size = sizeof(CpF55aWord),
    .class_init = f55a_class_init,
};

static void register_f55a(void)
{
    type_register_static(&f55a_type);
}
type_init(register_f55a)
