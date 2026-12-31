# SPDX-License-Identifier: GPL-2.0-or-later
"""Host tests for the generic opaque configuration word: the pure C core and the actual QEMU adapter source.

The adapter is compiled against a small QEMU API shim, so these checks exercise the real callbacks, ops table,
properties, realise and reset paths without a QEMU build or VM. They are not QEMU acceptance: the memory-core
behaviour that the ops rely on (whole 32-bit rejection, no align-split) is argued in OPAQUE-REG.md against the
QEMU source and must be confirmed by a qtest once the machine wires the device.
"""
import os
from pathlib import Path
import shutil
import subprocess

import pytest

HERE = Path(__file__).resolve().parent
CFLAGS = ["-std=c11", "-Wall", "-Wextra", "-Werror", "-fsanitize=address,undefined"]


@pytest.fixture
def build_dir(tmp_path):
    tmpdir = os.environ.get("TMPDIR")
    assert tmpdir, "set TMPDIR to a project-owned directory"
    base = Path(tmpdir).resolve()
    assert base.is_relative_to(HERE.parents[3]), "TMPDIR must be inside this project"
    assert tmp_path.resolve().is_relative_to(base), "tmp_path must follow TMPDIR"
    return tmp_path


def _build_and_run(directory, name, sources):
    if shutil.which("cc") is None:
        pytest.skip("cc not available")
    exe = directory / name
    built = subprocess.run(
        ["cc", *CFLAGS, "-I", str(directory), "-I", str(HERE), "-o", str(exe), *map(str, sources)],
        capture_output=True, text=True, timeout=120)
    assert built.returncode == 0, built.stdout + built.stderr
    ran = subprocess.run([str(exe)], capture_output=True, text=True, timeout=120)
    assert ran.returncode == 0, ran.stdout + ran.stderr
    assert "ALL" in ran.stdout and "CHECKS PASSED" in ran.stdout, ran.stdout


def test_opaque_reg_core_host_selftest(build_dir):
    _build_and_run(build_dir, "test-opaque-reg", [HERE / "opaque-reg.c", HERE / "test-opaque-reg.c"])


QEMU_SHIM = r"""
#ifndef OPAQUE_REG_QEMU_TEST_SHIM_H
#define OPAQUE_REG_QEMU_TEST_SHIM_H
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

typedef uint64_t hwaddr;
#define HWADDR_PRIx PRIx64
typedef struct MemTxAttrs { unsigned unused; } MemTxAttrs;
typedef enum MemTxResult { MEMTX_OK, MEMTX_ERROR } MemTxResult;
typedef struct MemoryRegionOps {
    MemTxResult (*read_with_attrs)(void *, hwaddr, uint64_t *, unsigned, MemTxAttrs);
    MemTxResult (*write_with_attrs)(void *, hwaddr, uint64_t, unsigned, MemTxAttrs);
    int endianness;
    struct {
        unsigned min_access_size, max_access_size;
        bool unaligned;
        bool (*accepts)(void *, hwaddr, unsigned, bool, MemTxAttrs);
    } valid;
    struct { unsigned min_access_size, max_access_size; bool unaligned; } impl;
} MemoryRegionOps;
typedef struct MemoryRegion {
    const MemoryRegionOps *ops;
    void *opaque;
    uint64_t size;
} MemoryRegion;
typedef struct DeviceState { int unused; } DeviceState;
typedef struct SysBusDevice {
    DeviceState parent_obj;
    MemoryRegion *mmio;
} SysBusDevice;
typedef struct Error { const char *message; } Error;
typedef struct Property { const char *name; size_t offset; uint32_t defval; } Property;
typedef struct VMStateDescription { const char *name; bool unmigratable; } VMStateDescription;
typedef struct DeviceClass {
    void (*realize)(DeviceState *, Error **);
    void (*reset)(DeviceState *);
    const Property *properties;
    const VMStateDescription *vmsd;
    const char *desc;
} DeviceClass;
typedef DeviceClass ObjectClass;
typedef struct TypeInfo {
    const char *name, *parent;
    size_t instance_size;
    void (*class_init)(ObjectClass *, const void *);
} TypeInfo;
static const TypeInfo *registered_type;
#define TYPE_SYS_BUS_DEVICE "sysbus-device"
#define DEVICE_LITTLE_ENDIAN 0
#define OBJECT(x) ((void *)(x))
#define SYS_BUS_DEVICE(x) ((SysBusDevice *)(x))
#define DEVICE_CLASS(x) ((DeviceClass *)(x))
#define OBJECT_DECLARE_SIMPLE_TYPE(T, C) \
    typedef struct T T; \
    static inline T *C(void *obj) { return (T *)obj; }
#define DEFINE_PROP_UINT32(n, T, f, d) { (n), offsetof(T, f), (d) }
#define type_init(fn) static void (*const registered_init)(void) = (fn);

static inline void memory_region_init_io(MemoryRegion *r, void *owner,
    const MemoryRegionOps *ops, void *opaque, const char *name, uint64_t size)
{
    (void)owner; (void)name;
    r->ops = ops; r->opaque = opaque; r->size = size;
}
static inline void sysbus_init_mmio(SysBusDevice *s, MemoryRegion *r)
{
    s->mmio = r;
}
static inline void error_setg(Error **errp, const char *fmt, ...)
{
    static Error error;
    error.message = fmt;
    if (errp) { *errp = &error; }
}
static inline void device_class_set_legacy_reset(DeviceClass *dc, void (*fn)(DeviceState *))
{
    dc->reset = fn;
}
static inline void device_class_set_props(DeviceClass *dc, const Property *props)
{
    dc->properties = props;
}
static inline void type_register_static(const TypeInfo *info)
{
    registered_type = info;
}
#endif
"""

QEMU_TEST = r"""
#include "opaque-reg-qemu.c"

int main(void)
{
    CpOpaqueRegState w32 = {0}, w16 = {0}, bad = {0};
    DeviceClass dc = {0};
    MemTxAttrs attrs = {0};
    Error *error = NULL;
    uint64_t value;

    registered_init();
    assert(registered_type == &cp_opaque_reg_type);
    assert(strcmp(cp_opaque_reg_type.name, "a7c2-cp-opaque-reg") == 0);
    assert(strcmp(cp_opaque_reg_type.parent, TYPE_SYS_BUS_DEVICE) == 0);
    assert(cp_opaque_reg_type.instance_size == sizeof(CpOpaqueRegState));
    cp_opaque_reg_type.class_init(&dc, NULL);
    assert(dc.realize == cp_opaque_reg_realize && dc.reset == cp_opaque_reg_reset);
    assert(dc.vmsd == &cp_opaque_reg_vmstate && dc.vmsd->unmigratable);
    assert(strcmp(dc.vmsd->name, "a7c2-cp-opaque-reg") == 0);
    assert(dc.properties != NULL && strcmp(dc.properties[0].name, "width") == 0);
    assert(dc.properties[0].offset == offsetof(CpOpaqueRegState, width));
    assert(dc.properties[0].defval == OPAQUE_REG_WIDTH32);
    assert(dc.desc != NULL && strstr(dc.desc, "opaque") != NULL);

    /* Ops contract the memory core sees: valid.max = 4, no align-split, one strict accepts. */
    assert(cp_opaque_reg_ops.valid.min_access_size == 2 && cp_opaque_reg_ops.valid.max_access_size == 4);
    assert(cp_opaque_reg_ops.impl.min_access_size == 2 && cp_opaque_reg_ops.impl.max_access_size == 4);
    assert(cp_opaque_reg_ops.valid.unaligned && cp_opaque_reg_ops.impl.unaligned);
    assert(cp_opaque_reg_ops.valid.accepts == cp_opaque_reg_accepts);
    assert(cp_opaque_reg_ops.read_with_attrs == cp_opaque_reg_read);
    assert(cp_opaque_reg_ops.write_with_attrs == cp_opaque_reg_write);
    assert(cp_opaque_reg_ops.endianness == DEVICE_LITTLE_ENDIAN);

    /* Realise: qdev_new applies the property default (width 4); an explicit width 2 instance. Both own one 4-byte window. */
    w32.width = dc.properties[0].defval;
    w16.width = OPAQUE_REG_WIDTH16;
    dc.realize((DeviceState *)&w32, &error);
    assert(error == NULL && w32.width == OPAQUE_REG_WIDTH32 && w32.state.width == OPAQUE_REG_WIDTH32);
    dc.realize((DeviceState *)&w16, &error);
    assert(error == NULL && w16.state.width == OPAQUE_REG_WIDTH16);
    CpOpaqueRegState *devices[] = { &w32, &w16 };
    for (unsigned i = 0; i < 2; i++) {
        CpOpaqueRegState *s = devices[i];
        assert(s->regs.size == OPAQUE_REG_WINDOW_SIZE && s->regs.ops == &cp_opaque_reg_ops);
        assert(s->parent_obj.mmio == &s->regs && s->regs.opaque == s);
        assert(s->state.last_write == 0);
    }

    /* Every (offset, size) through the real callbacks: exactly (register offset, width) succeeds. */
    for (unsigned i = 0; i < 2; i++) {
        CpOpaqueRegState *s = devices[i];
        uint32_t reg = opaque_reg_offset(&s->state);
        for (uint64_t offset = 0; offset <= OPAQUE_REG_WINDOW_SIZE + 1; offset++) {
            for (unsigned size = 1; size <= 8; size++) {
                int legal = offset == reg && size == s->state.width;
                struct opaque_reg before;
                memcpy(&before, &s->state, sizeof(before));
                value = UINT64_C(0xfeedfacecafebeef);
                assert(cp_opaque_reg_accepts(s, offset, size, false, attrs) == legal);
                assert(cp_opaque_reg_accepts(s, offset, size, true, attrs) == legal);
                if (legal) {
                    assert(cp_opaque_reg_write(s, offset, UINT64_C(0x1122334455667788), size, attrs) == MEMTX_OK);
                    assert(s->state.last_write == (size == 2 ? 0x7788u : 0x55667788u));
                    assert(cp_opaque_reg_read(s, offset, &value, size, attrs) == MEMTX_OK);
                    assert(value == s->state.last_write);
                } else {
                    assert(cp_opaque_reg_write(s, offset, 1, size, attrs) == MEMTX_ERROR);
                    assert(cp_opaque_reg_read(s, offset, &value, size, attrs) == MEMTX_ERROR);
                    assert(value == UINT64_C(0xfeedfacecafebeef));
                    assert(memcmp(&before, &s->state, sizeof(before)) == 0);
                }
            }
        }
        for (unsigned k = 0; k < 3; k++) {
            hwaddr offset = k == 0 ? UINT64_C(0x100000000) + reg : k == 1 ? UINT64_MAX : UINT64_C(0xffffffff00000000);
            assert(!cp_opaque_reg_accepts(s, offset, s->state.width, true, attrs));
            assert(cp_opaque_reg_write(s, offset, 1, s->state.width, attrs) == MEMTX_ERROR);
        }
        /* Last write wins, then model reset clears it and keeps the width. */
        assert(cp_opaque_reg_write(s, reg, 0xf00f, s->state.width, attrs) == MEMTX_OK);
        assert(cp_opaque_reg_read(s, reg, &value, s->state.width, attrs) == MEMTX_OK && value == 0xf00f);
        dc.reset((DeviceState *)s);
        assert(cp_opaque_reg_read(s, reg, &value, s->state.width, attrs) == MEMTX_OK && value == 0);
        assert(s->logged == 1 && s->state.width == (i == 0 ? 4u : 2u));
    }
    /* Independence of the two instances. */
    assert(cp_opaque_reg_write(&w32, 0, 0x11111111, 4, attrs) == MEMTX_OK);
    assert(cp_opaque_reg_write(&w16, 2, 0x2222, 2, attrs) == MEMTX_OK);
    assert(cp_opaque_reg_read(&w32, 0, &value, 4, attrs) == MEMTX_OK && value == 0x11111111);
    assert(cp_opaque_reg_read(&w16, 2, &value, 2, attrs) == MEMTX_OK && value == 0x2222);

    /* Bad widths fail realise with an error and no MMIO window; reset with a bad width fails closed. */
    static const uint32_t bad_widths[] = { 0, 1, 3, 5, 8, 0xffffffffu };
    for (unsigned i = 0; i < sizeof(bad_widths) / sizeof(bad_widths[0]); i++) {
        memset(&bad, 0, sizeof(bad));
        bad.width = bad_widths[i];
        error = NULL;
        dc.realize((DeviceState *)&bad, &error);
        assert(error != NULL && bad.parent_obj.mmio == NULL);
        dc.reset((DeviceState *)&bad);
        assert(bad.state.width == 0 && bad.state.last_write == 0);
        assert(!cp_opaque_reg_accepts(&bad, 0, 4, true, attrs) && !cp_opaque_reg_accepts(&bad, 2, 2, true, attrs));
        assert(cp_opaque_reg_write(&bad, 0, 1, 4, attrs) == MEMTX_ERROR && bad.state.last_write == 0);
    }
    puts("OPAQUE_REG QEMU shim: ALL CHECKS PASSED");
    return 0;
}
"""


def test_opaque_reg_qemu_adapter_with_host_shim(build_dir):
    """Exercise the actual adapter callbacks, ops table, properties, realise and reset; not QEMU acceptance."""
    (build_dir / "opaque-reg-qemu-shim.h").write_text(QEMU_SHIM, encoding="ascii")
    for name in ("qemu/osdep.h", "qemu/module.h", "hw/core/sysbus.h",
                 "hw/core/qdev-properties.h", "qapi/error.h", "migration/vmstate.h"):
        header = build_dir / name
        header.parent.mkdir(parents=True, exist_ok=True)
        header.write_text('#include "opaque-reg-qemu-shim.h"\n', encoding="ascii")
    harness = build_dir / "test-opaque-reg-qemu.c"
    harness.write_text(QEMU_TEST, encoding="ascii")
    _build_and_run(build_dir, "test-opaque-reg-qemu", [HERE / "opaque-reg.c", harness])
