# Issue #3：冷启动根身份检查被内核 printk 打断

日期：2026-12-16。对象：`runtime/analysis/original_cold_boot.py` 的冷启动 mountinfo/根身份检查，以及 `tools/run-original-cold.py` 的冷启动探测命令。本排查、实现与验收由 AI 编程助手在仓库所有者授权下完成；未在本次干净工作树中重新执行完整 QEMU 冷启动，范围见下文。

## 现象与证据

[issue #3](https://github.com/chocotan/a7c2-qemu/issues/3) 报告：约 954 次窗口会话中有 1 次（8 个窗口同时启动时），客户机冷启动正常、应用已启动，但启动器以 `ValueError: Original cold guest root identity differs` 中止，窗口没有拿到 LCD。失败会话的 `guest-root.raw` 片段：

```text
Uid:	0[ 1633.797685] VIRTUAL_CP_SKIPPED id=0x92b4086f source=0xa1e000 bytes=1504 command=0x2300 sequence=128 released=1 CP_business_complete=0
	0	0	0
OBS GUI_MODEL_COMMITTED packets=1 types=0x3f changed=0x3f bytes=748 ...
Gid:	0	0	0	0
PRODUCT_COLD_PROC_END
```

`tools/run-original-cold.py` 发送探测命令后用 `serial_command` 取回原始串口输出，写入 `guest-root.raw`，再交给 `runtime/analysis/original_cold_boot.py::verify_root_observation`。该函数原本要求 `Uid:`、`Gid:` 各恰好出现在一条完整行中且为四个零；被内核日志拆开的 `Uid:` 不符合正则，因此误判。

## 原因

内核 `printk` 直接写控制台，不经过 tty 写锁；当它插入探针的用户态输出中间时，会把 `Uid:\t0\t0\t0\t0\n` 拆成两行，两段 `0` 字段之间多出一条带时间戳的内核日志记录。被拆开的流仍是根身份：`Uid:` 的四个字段分别为 `0`，`Gid:` 未受影响，客户机也正常启动并提交了 GUI 模型（`OBS GUI_MODEL_COMMITTED`）。

该记录来自 issue #2 修复新增的 `VIRTUAL_CP_SKIPPED` 诊断（`source/cp-transport/transport.c:82`，`KERN_INFO`，带时间戳且以换行结束）。Linux 4.9.337（`CONFIG_PRINTK_TIME=y`）的控制台记录格式为 `[%5lu.%06lu] message\n`：秒为 1–4 位时按宽度 5 左补空格、5–20 位不补空格，后接 6 位小数和 1 个空格，且秒不出现前导零。`printk` 可在任意位置打断用户态行，因此不能把串口输出中的物理行直接当作不可分割的用户态记录，也不能仅靠删除带时间戳文本可靠区分用户态与内核续行。

## 修复

1. **探测命令加入每次运行的随机身份 token**（`tools/run-original-cold.py:264-271`）：宿主生成 `secrets.token_hex(8)`，guest 用 `/bin/busybox grep -E '^(Uid|Gid):' /proc/$$/status | while IFS= read -r line; do printf '%s\t<token>\n' "$line"; done` 把 token 附在每条身份行末尾。命令仍保留 `PRODUCT_COLD_PROC_BEGIN` / `PRODUCT_COLD_PROC_END` 输出行；token 与 `guest-root.raw` 一并保留在本次 run 的 `result.json`（`root_observation_token`）中以便复核。
2. **身份 token 绑定**（`runtime/analysis/original_cold_boot.py:149-257`）：`verify_root_observation(raw, identity_token=None)` 在传入 token 时要求：
   - `PRODUCT_COLD_PROC_BEGIN` 与 `PRODUCT_COLD_PROC_END` 两个**输出行**存在于重接后的流中；probe 区域内 token 恰好出现两次，且任何非身份行都不含 token 的 8 字符以上片段；原始输出标记可识别时，原始 probe 区域内 token 计数不得大于 2；对含规范记录的原始物理行（排除命令回显与身份行续行）还检查：含字母词前缀中的 ≥7 字符 token 片段、任意前缀中的完整 token、printk 消息正文（去掉时间戳前缀后）中的完整 token 或含字母 ≥8 字符片段，以及“前缀以 token 前缀结尾（≥1 字符）且消息正文含其余后缀（≥4 字符）”的拆分形式，以发现被 printk 吞掉或拆断的额外 token note；
   - probe 区域内恰好一条 `Uid:` 行和一条 `Gid:` 行（同时整个重接流中 `Uid:`/`Gid:` 各只出现一次），四字段全零，且行末带该 token。
   在 token 化且区域/唯一性约束满足的模型下，内核/续行不可能知道本次随机 token，把 token 放在用户态行末尾使多行 printk 续行、缺换行片段吞字段或伪装身份时都无法同时保留真实 token；区域外、额外或被合并的身份行，以及 probe 区域内直接可见或符合上述模式的额外/残缺 token 行会被拒绝（BEGIN/END 标记外的注释性 token 不影响区域校验，旧实现也接受）；不符合上述模式的畸形拆分/吞并组合（例如携带额外 token note 且拆分点后跟非 token 字符）由下文“未验证与边界”覆盖。token 仅由每次运行的宿主生成并写入用户态 probe 输出。
3. **挂载与身份在同一流上严格校验**：移除完整规范 printk 记录后，挂载与身份都只在**重接后的流**上校验（不再出现挂载用原始流、身份用重接流的组合）。重接流中任何以 mountinfo 前缀开头但字段数/分隔符不完整的行都直接拒绝；原始捕获若已显示 `/initrd` 或重复根行，也先拒绝，防止重接把它隐藏。无规范记录可移除时，才按原始流校验。
4. **只移除规范记录**：`KERNEL_CONSOLE_RECORD` 精确匹配上述 `%5lu` 形式（1–4 位秒按宽度 5 补空格、5–20 位无前导零不补空格、6 位小数、一个空格、换行；20 位不逐一限制 u64 上限）。无时间戳、非规范填充（错空格/前导零/错误小数位/21 位秒）不会被当作内核记录。正则从时间戳匹配到下一个换行：若 printk 自身缺换行，可能吞掉被中断行的后续文本；此时由 token/标记/严格 mountinfo 行校验拒绝，但不保证所有畸形片段都能被识别；只有规范完整记录才按预期重接。
5. `identity_token=None` 保留 HEAD 的严格原始行为，供旧捕获与既有测试使用；生产启动器始终传入 token。探测命令改为 token 化后，旧的无 token `guest-root.raw` 不再被当作新的 token 化探测接受（issue 原始片段作为旧证据保留；回归测试用同一拆行结构加 token 验证修复路径）。
6. 返回值结构（`p7_root`、`internal_mounts` 等）与调用方契约不变。

设计取舍：最初两版尝试过纯宿主侧“剥离 printk 后重接”，独立复核用多行 printk 续行、缺换行片段、两个独立记录、跨流校验等方式构造出了非根身份误接受与隐藏挂载/重复行的反例。当前版本改为**随机 token 锚定用户态身份行 + 原始/重接流严格校验 + 规范记录精确匹配**；复核方最终 harness（35 个非法基例 × 15 种消息形态，共 119,565 例）在新解析下接受 639 例，全部在去除 token 的等价捕获上也被 HEAD 接受（“旧拒绝、新接受”为 0）；合法 token 化基例的全部插入边界（LF 218 切点、CRLF 224 切点 × 5 种消息）与 23,871 个双记录切点对均 0 失败。该结论限定于上述 harness 和已列测试；多行 printk 续行组合仍存在下述边界（见“未验证与边界”）。

## 验证结果

新增/更新回归位于 `runtime/analysis/test_original_cold_boot.py:136-344`，全部为宿主侧检查，未启动 VM、未构建 QEMU、未修改产品资产：

| 检查 | 结果 |
| --- | --- |
| 按 issue 原文拆行结构、带 token 的 `Uid:` 中插入 `VIRTUAL_CP_SKIPPED` 片段（含中间 `OBS` 行） | 通过；旧解析对同一结构报 `Original cold guest root identity differs` |
| 5 种规范记录（`VIRTUAL_CP_SKIPPED`、`[    0.000000]`、`[K]**UIPC ERROR**`、11 位及 20 位秒）在完整 token 化探针输出的**每个字节边界**插入（LF） | 全部通过；挂载与身份均恢复 |
| 同样的逐字节插入在 CRLF 控制台下 | 全部通过 |
| 两个独立规范记录在所有切点组合插入（LF，全部切点对） | 全部通过；挂载与身份均恢复 |
| 历史式交错：记录位于 mountinfo 行尾 | 通过 |
| 10 类 token 化身份负例：非零字段、重复 Uid/Gid、缺失 Uid/Gid、行首空格、五字段、带尾随文本 | 全部拒绝 |
| 7 类交错/续行负例：多行 printk 零续行（Uid/Gid）、缺换行记录吞 token、`OBS`/尾随文本/NUL 伪装真实字段行 | 全部拒绝 |
| 5 类双记录跨流负例：隐藏 `/initrd`、隐藏重复根行、隐藏重复 Uid（root/root 与 nonroot/root）、隐藏行首空格 Uid | 全部拒绝 |
| 6 类挂载隐藏负例：缺换行片段中的 `/initrd`、`/initrd/foo`、隐藏重复根行、多行拆断 `/initrd`、规范记录插在 `/initrd` 中间、`/initrd` 目标前的缺换行片段 | 全部拒绝 |
| 11 类非规范时间戳/填充（错空格、0 空格、4/5 位数字错配、前导零、21 位秒等）插入身份行 | 全部拒绝，不被当作内核记录剥离 |
| token 缺失、仅一行带 token、缺少 `PRODUCT_COLD_PROC_BEGIN`/`END` 输出行 | 全部拒绝 |
| 13 类区域外/额外身份与 token 行负例：身份在标记前/标记外、标记前隐藏非根 Uid、`OBS` 吞并非根 Uid、额外 token note 被缺换行记录吞掉/多行记录拆断/短前缀拆分、标记被拆断时吞掉 token note、数字后缀拆分（含 `id:` 前缀）、全数字 token 被记录吞掉、1–3 字符短前缀拆分（含全数字 token） | 全部拒绝 |
| token 化外部验收 harness（20 个非法基例 × 10 种消息形态 × 全部插入位置 + 全部双记录切点对，共 566,995 例） | 新解析接受 552 例；这 552 例在去除 token 的等价捕获上也均被 HEAD 接受，**“旧拒绝、新接受”为 0** |
| 复核方 35 基例 harness（35 × 15 × 全部切点，119,565 例） | 新解析接受 639 例，全部在去除 token 后也被 HEAD 接受，**“旧拒绝、新接受”为 0** |
| 合法 token 化基例：5 种规范消息 × 全部切点（LF 218、CRLF 224）+ 全部双记录切点对（23,871） | **0 失败** |
| 历史 `guest-root.raw` 只读扫描（`analysis/scratch` 下 28 份，含 3 份真实在 `/proc/cmdline`、`/proc/1/cmdline`、`/tmp` mountinfo 行内插入 `[K]**UIPC ERROR**` 的捕获） | 旧入口 **28/28 通过**；把 token 附到 `Uid:`/`Gid:` 行后新入口 **28/28 通过**（该批捕获没有拆断 `Uid:`/`Gid:`，用于无回归与 token 兼容验证） |
| shell 探测循环宿主镜像（`/bin/sh` + 伪 status 文件） | 输出保持 tab、token 附在行末，退出码 0；busybox ash 内的真实执行未在本轮运行（见“未验证”） |
| `test_original_cold_boot.py`（修复前基线 45 项） | **113 passed**（新增 68 项） |
| 相关冷启动宿主回归：`test_original_cold_boot.py`、`test_fast_boot_controls.py`、`test_original_ram_restore.py`、`test_sony_usb_device.py`、`test_virtual_lens_hud.py` | **166 passed, 1 skipped** |
| `SOURCE-SHA256SUMS` 本次新增/修改的 5 个条目 | 逐项 `sha256sum -c` 通过；整清单仍有 **134** 个既有无关不匹配（与修复前基线相同，未新增） |
| 未修改的 `test_original_cold_launcher.py` | 5 项既有 fixture 失败（1 passed），与 issue #2 报告记录一致，未计入通过 |
| 未修改的 USB 测试（`test_usb_ee_normal_cold.py`、`test_usb_msc.py`） | 本工作树失败：缺少已清理的私有/产品资产（如 `menu-root/usr/lib/libIMDB.so`），另有既有测试 fake 未接收 `verify_sha` 的 API 漂移；均与本次修改无关，未计入通过 |

复现命令（`TMPDIR` 与 `--basetemp` 置于项目内，避免 pytest 使用 `/tmp` 触发路径保护）：

```bash
TMPDIR="$PWD/validation/tmp" PYTHONDONTWRITEBYTECODE=1 \
  python3 -m pytest -q --color=no -p no:cacheprovider \
  --basetemp="$PWD/validation/tmp/issue3" runtime/analysis/test_original_cold_boot.py
```

文件改动：`runtime/analysis/original_cold_boot.py`、`runtime/analysis/test_original_cold_boot.py`、`tools/run-original-cold.py`、`docs/tech/README.md`、本报告、`SOURCE-SHA256SUMS`。未改动生产数据、私有资产、QEMU 或内核模块。

## 未验证与边界

- **未在本次会话重新执行完整 QEMU 冷启动**：干净工作树没有已准备的产品资产（`runtime/analysis/menu-root` 等），而原问题为 1/954 的并发时序；单次或少量冷启动也不能证明竞态复现。生产探测命令已改为 token 化 shell 循环；其 POSIX 行为在宿主 `/bin/sh` 镜像上验证，但**未在原 guest 的 busybox ash 中实跑**，需要在下次真实冷启动中确认输出格式与退出状态。
- 更新 `main` 后需重新冷启动；旧的无 token `guest-root.raw` 不会被新 token 路径重解释。issue 原始捕获用旧入口复现原报错、用同结构 token 化捕获验证修复路径。
- 只识别本内核规范写入的完整 printk 记录；无时间戳输出、非规范时间戳、多行 printk 未带时间戳的续行按未处理边界处理。若多行 printk 隐藏了 `/initrd`/重复根/`/usr` 等行，同时另一条记录拆断根/`/usr` 行或身份行，旧解析会因根/`/usr` 行失败而拒绝，而新解析修复该行后可能接受被多行 printk 隐藏的部分（复核已构造此类组合）；这属于上述“多行续行不处理”的边界，单行规范记录下未发现同类绕过，token/身份锚定仍成立。
- 缺换行/畸形 printk 片段可能匹配到被中断行的换行并吞掉后续文本；token、输出标记、token 片段计数和严格 mountinfo 行校验会在发现残留/结构破坏时拒绝，但不保证识别所有畸形片段（例如拆分 token 的后缀短于 4 字符且全为数字、或额外 token note 无可见词前缀的组合）。命令回显排除依赖命令关键字/标记匹配；在观测到的 guest 80 列、prompt 4 几何和全部 28 份历史捕获下无失败，但其它回显折行宽度下若 printk 正好落在仅含 token 的回显片段上，可能误拒健康捕获（fail-closed）。若原始与重接文本同时丢失非法行（旧实现也会接受的情形），仍可能漏检；报告中的“0 旧拒绝/新接受”限定于列出的测试与 harness，不代表对任意畸形多行交错的绝对保证。
- `verify_chain_log`、串口完成标记和 `serial_command` 的异常/哨兵匹配未改动；若 printk 拆断那些标记，仍会以各自的失败方式暴露。本修复不宣称解决所有控制台交错。
- 需要下一次实际冷启动（尤其多窗口并发）进一步观察；修复涉及宿主解析与探测命令，无需重编译 QEMU 或重建模块。
