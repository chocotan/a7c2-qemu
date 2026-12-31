# 通用 opaque 配置字原型（opaque-reg）

最小通用设备：一个 QEMU 设备类型 `a7c2-cp-opaque-reg`，用属性 `width` 选择 **aligned4 full32** 或 **aligned16 halfword** 配置字，用于后续简单配置字的建模。只做“最后写值”存储，不推断任何硬件语义。本目录其它设备（HTP/SCU/F493/GPIO/ADC、机器模板、stage 脚本）未改动，本原型也未接入机器，不 commit。

## 文件

| 文件 | 内容 |
| --- | --- |
| `opaque-reg.h/.c` | 纯 C 核心，无 QEMU 依赖：`opaque_reg_init/accepts/read/write` |
| `opaque-reg-qemu.c` | QEMU 适配：`a7c2-cp-opaque-reg`，属性 `width`（2 或 4，默认 4），一个 4 字节 MMIO 窗口 |
| `test-opaque-reg.c`、`test_opaque_reg.py` | host 自测：核心 + 用 QEMU API shim 编译并直接调用真实适配回调 |
| `OPAQUE-REG.md` | 本文 |

## 模型语义

- 读返回存储值；写保存最后写值；无其它副作用（无 ready/IRQ/状态 producer、时钟、复位、ADC、GPIO 语义）。
- **模型 reset = 0**，与**物理 reset 未知**严格区分：模型从不声称物理复位值，日志固定 `physical_reset_known=0 physical_compatible=0`。
- 每个实例独立：一台机器可以声明任意多个字，互不共享状态。
- 非法宽度（非 2/4）在 realize 阶段报错；reset 遇到非法宽度时字进入 fail-closed（所有访问拒绝）。

## 访问规则

每个实例拥有一个 4 字节窗口，寄存器位于窗口顶部 `width` 字节：

| width | 寄存器窗口偏移 | 唯一接受的 (offset,size) | 整体拒绝 |
| --- | --- | --- | --- |
| 4 (full32) | 0 | (0, 4) | size 1/2/8、任何其它偏移（含邻字 4） |
| 2 (halfword) | 2 | (2, 2) | **(2, 4) 原始 size4 访问**、(0,4)、byte、奇地址、(0,2) 下方保护半字、(4,·) 邻字、size 8 |

halfword 的 size4 访问到达 `accepts` 后**整体拒绝**，`partial_success=0`：低 16 位也不会被保存。读规则与写相同。64 位偏移不截断。

## 机器接线（后续，未实施）

```c
/* full32 配置字，例如 0xf4830100 */
DeviceState *w = qdev_new("a7c2-cp-opaque-reg");                 /* width 默认 4 */
sysbus_realize_and_unref(SYS_BUS_DEVICE(w), &error_fatal);
sysbus_mmio_map(SYS_BUS_DEVICE(w), 0, 0xf4830100);               /* 窗口 = 地址 + width - 4 */

/* halfword 配置字，例如 0xf1040048 */
DeviceState *h = qdev_new("a7c2-cp-opaque-reg");
qdev_prop_set_uint32(h, "width", 2);
sysbus_realize_and_unref(SYS_BUS_DEVICE(h), &error_fatal);
sysbus_mmio_map(SYS_BUS_DEVICE(h), 0, 0xf1040048 - 2);           /* 寄存器在窗口偏移 2 */
```

即：新字只需“属性 + 一次映射”。约束：窗口 4 字节且互不重叠；halfword 窗口向寄存器下方延伸 2 字节，该范围必须是未映射或上一个 halfword 的窗口（相距 4 的 0x44/0x48/0x4c 正好平铺）。相距小于 4 的两个 halfword、或 halfword 紧贴 full32 上方（full32@A、halfword@A+4）会重叠，这种情况需要专用的多寄存器设备，不要用本原型硬凑。寄存器位于页首时窗口跨页，未验证，暂勿使用。

## 为什么这样设 ops（依据 QEMU 11.1.2 源码，`system/physmem.c`、`system/memory.c`）

- `valid.max_access_size = 4`：`memory_access_size()` 以 `valid.max` 截断访问长度；若设为 2，一个 32 位访问会被拆成两个 halfword 分别进入 `accepts`（r94–r96 的 partial 写入即由此产生，r97 改为 4 修复）。设为 4 后 32 位访问整体到达 `accepts`，由 `accepts` 按 `size == width` 一次拒绝。
- `valid.unaligned = impl.unaligned = true`：`memory_access_size()` 仅在 `impl.unaligned` 为假时按地址对齐截断长度。置真后 `address_space_write` 路径（qtest、DMA）上一个从窗口内部起始的未对齐 32 位访问不会被对齐拆分，而是整段交给 `accepts` 拒绝；若不置真，从 A-1 起始的 32 位写会被拆成 1+2，其中对齐到寄存器的 halfword 会被保存。`memory_region_init_io()` 断言 `impl.unaligned` 蕴含 `valid.unaligned`，所以两者必须同时为真；未对齐访问最终仍被 `accepts` 拒绝，设备回调只会看到 (寄存器偏移, width)。
- 4 字节窗口、halfword 寄存器放在偏移 2：未对齐 32 位访问只要首字节落在窗口内就整段拒绝；首字节落在下方未映射区域时，`memory_access_size()` 只会按 1/2/4 步进，进入窗口的剩余段只能以长度 3 或 2 落在偏移 0、以长度 2 落在偏移 1，再余 1 字节落在偏移 2，三者都因偏移或 size 不符被拒绝，拼不出 (2,2)。full32 同理，进入窗口的剩余长度永远到不了 4。
- TCG CPU 路径：子页窗口经 subpage iomem → `subpage_accepts` → `flatview_access_valid`，按上述规则整体拒绝，不进入 `subpage_write`。

以上为源码推导，未在 QEMU 构建中运行；接入机器后须用 qtest 复核：寄存器地址 `writel`（拒绝且读回不变）、`writeq`、`writeb`、寄存器上下 A±1/A±2/A±3 的 32 位写、邻字、合法 `writew`。

## 适用与不适用

- 适用：只保存最后写值、读回存储的简单配置字（如 F493 0xe4/e8/ec、bank +0xf8/+0x100、GPIO1 DIR/FUNC/INEN、ADC CLKCTL 0x0c/0x44/0x48/0x4c 这类 opaque latch）。
- **不适用**：混合状态字（同一地址既有配置位又有状态位，如 bf536e 读 0x0c bit0 作 status consumer）、真实 ADC 转换/采样/ready、GPIO 输入/pin 状态/IRQ producer、任何需要副作用或跨寄存器行为的寄存器。这些仍需各自的状态模型，本原型不自动合成 ready/IRQ/状态 producer。
- 迁移未定义（`unmigratable`），日志上限 32 条。不证明物理兼容性。

## host 自测

在产品根目录（`analysis/issue-4-main`）运行，材料写项目内目录：

```sh
mkdir -p runtime/tmp/opaque-reg
TMPDIR="$PWD/runtime/tmp/opaque-reg" python3 -B -m pytest -q -p no:cacheprovider \
  --basetemp "$PWD/runtime/tmp/opaque-reg/pytest" source/cp-boot/test_opaque_reg.py
```

覆盖：两种位宽、last-write、模型 reset、halfword size4 整体拒绝且无部分写、边界（byte/奇地址/邻字/size 8/64 位偏移）、实例独立性；适配层经 shim 验证 ops 表（`valid.max=4`、两处 `unaligned`、严格 `accepts`）、属性默认值、realize/reset 及非法宽度报错。C 核心与 shim 适配均以 `-std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined` 编译；不启动 QEMU 构建或 VM。

源码按 GPL-2.0-or-later 授权。
