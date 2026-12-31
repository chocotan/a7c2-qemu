/* SPDX-License-Identifier: GPL-2.0-or-later
 * r121 AP AIF clock intent at physical 0xf3402020 (observed original STR W9=1
 * followed by LDR of the same address). Reads return the last written intent as
 * an explicit test-shim readback; the reset, hardware read response, actual
 * clock, completion and IRQ remain unknown.
 */
#include "qemu/osdep.h"
#include "qemu/module.h"
#include "hw/core/sysbus.h"

#define TYPE_A7C2_CP_AIF_CLOCK "a7c2-cp-aif-clock"
OBJECT_DECLARE_SIMPLE_TYPE(A7c2CpAifClockState, A7C2_CP_AIF_CLOCK)

#define AIF_PREFIX 7u
#define AIF_WINDOW (AIF_PREFIX + 4u)
#define AIF_LOG_CAP 256u

struct A7c2CpAifClockState {
    SysBusDevice parent_obj;
    MemoryRegion mmio;
    uint32_t last_intent;
    unsigned accepted_writes;
    unsigned accepted_reads;
    unsigned rejected;
};

static void aif_log(A7c2CpAifClockState *s, const char *operation,
                    hwaddr offset, uint64_t value, MemTxResult result)
{
    unsigned *count;
    if (result != MEMTX_OK) {
        count = &s->rejected;
    } else if (strcmp(operation, "intent-read") == 0) {
        count = &s->accepted_reads;
    } else {
        count = &s->accepted_writes;
    }
    if (*count >= AIF_LOG_CAP) {
        return;
    }
    ++*count;
    fprintf(stderr, "CP_AIF_CLOCK profile=aif-clock-intent-v2 op=%s"
            " address=0xf340%04" HWADDR_PRIx " offset=0x%" HWADDR_PRIx
            " value=0x%" PRIx64 " result=%u clock_started_verified=0"
            " read_response_known=0 readback_hardware_verified=0"
            " physical_compatible=0\n",
            operation, 0x2020 + offset - AIF_PREFIX, offset, value,
            (unsigned)result);
}

static bool aif_accepts(void *opaque, hwaddr offset, unsigned size,
                        bool is_write, MemTxAttrs attrs)
{
    A7c2CpAifClockState *s = opaque;
    bool valid = offset == AIF_PREFIX && size == 4;
    if (!valid) {
        aif_log(s, "reject-shape", offset, 0, MEMTX_ERROR);
    }
    return valid;
}

static MemTxResult aif_read_attrs(void *opaque, hwaddr offset, uint64_t *data,
                                 unsigned size, MemTxAttrs attrs)
{
    A7c2CpAifClockState *s = opaque;
    *data = s->last_intent;
    aif_log(s, "intent-read", offset, *data, MEMTX_OK);
    return MEMTX_OK;
}

static MemTxResult aif_write_attrs(void *opaque, hwaddr offset, uint64_t value,
                                   unsigned size, MemTxAttrs attrs)
{
    A7c2CpAifClockState *s = opaque;
    s->last_intent = (uint32_t)value;
    aif_log(s, "intent-write", offset, value, MEMTX_OK);
    return MEMTX_OK;
}

static const MemoryRegionOps aif_ops = {
    .read_with_attrs = aif_read_attrs,
    .write_with_attrs = aif_write_attrs,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = {
        .min_access_size = 1,
        .max_access_size = 8,
        .unaligned = true,
        .accepts = aif_accepts,
    },
    .impl = {
        .min_access_size = 1,
        .max_access_size = 8,
        .unaligned = true,
    },
};

static void aif_init(Object *object)
{
    A7c2CpAifClockState *s = A7C2_CP_AIF_CLOCK(object);
    SysBusDevice *bus = SYS_BUS_DEVICE(object);
    memory_region_init_io(&s->mmio, object, &aif_ops, s,
                          TYPE_A7C2_CP_AIF_CLOCK, AIF_WINDOW);
    sysbus_init_mmio(bus, &s->mmio);
}

static void aif_class_init(ObjectClass *klass, const void *data)
{
    DeviceClass *dc = DEVICE_CLASS(klass);
    dc->desc = "Native AP AIF clock intent with last-written test-shim readback; no IRQ";
}

static const TypeInfo aif_type = {
    .name = TYPE_A7C2_CP_AIF_CLOCK,
    .parent = TYPE_SYS_BUS_DEVICE,
    .instance_size = sizeof(A7c2CpAifClockState),
    .instance_init = aif_init,
    .class_init = aif_class_init,
};

static void aif_register_types(void)
{
    type_register_static(&aif_type);
}

type_init(aif_register_types)
