# 宿主内存要求与冷启动内存优化

当前入口没有“宿主至少安装 16GB 物理内存”的硬性检查。本轮保留固件地址和 guest RAM 布局，移除高 DDR 启动中重复的 initrd，并恢复 QEMU 自带的 TCG 缓存定容逻辑。相同实际菜单负载下，QEMU 的采样峰值 PSS 从 **1,914 MiB 降至 1,533 MiB，减少约 381 MiB（19.9%）**。

## 16/24 GiB 的来源

这些数字对应不同资源，不能相互替代：

| 数字 | 实际含义 | 代码位置 |
| --- | --- | --- |
| 16 GiB | 遗留 boot-memory 实验的连续 RAM backing 跨度，覆盖 Sony 固定 boot 参数地址；并非宿主最低容量 | `runtime/analysis/qemu-kernel-probe.sh` 的 `memory_config=16384` |
| 24 GiB | 当前高 DDR 路线的 QEMU backing / fast-shm memfd **逻辑长度** | 同脚本的 `memory_config=24576`；`fast_shm.create_ram_memfd()` |
| 6 / 8 GiB | DTB 向 guest Linux 声明的高 DDR bank；默认冷启动为 6 GiB，native AP–CP / functional RAM-card 为 8 GiB | 同脚本的 memory `reg` 设置 |
| 16 GiB | 独立原生 CP 进程的 `RLIMIT_AS` **虚拟地址空间上限** | `source/cp-boot/run-native-cp.py` 的 `limits()` / `child_limits()` |
| 32 GiB | 旧 README 对开发、构建和较大实验的余量建议，代码没有据此拒绝启动 | 根 README |

QEMU virt 的 RAM 基址是 `0x40000000`（1 GiB），Sony DDR 从 `0x400000000`（16 GiB）开始，因此现有连续映射前面有约 **15 GiB 的地址跨度**。默认 24 GiB backing 覆盖 `[0x40000000, 0x640000000)`；普通 guest DDR 位于 `[0x400000000, 0x580000000)`。固定 DTB、kernel、initrd 和共享显示分别仍位于：

- DTB：`0x400002000`；kernel / CPU0 entry：`0x400080000`。
- initrd：`0x504000000`，长度仍以实际文件设置 DTB `linux,initrd-start/end` 并检查上界。
- fast-shm：`[0x41e100000, 0x41e600000)`，文件偏移 `0x3de100000`；SD export 接在 `0x41e600000`。

`ftruncate(24 GiB)` 创建稀疏 memfd，初始化只写控制页；host 显示视图映射 5 MiB。新增回归核实初始 backing 实占不超过 64 KiB。因此任务管理器的虚拟大小、`-m 24576` 和 memfd 文件长度不能直接当成宿主 RSS。guest 真正写入的页、固件缓冲、TCG 和宿主程序仍需要物理内存；guest 释放页也不保证 host backing 立即回收。

本轮没有缩小 6/8 GiB guest bank、改变 RAMBlock 或固定地址。functional RAM-card 的大 CPIO 曾在 6 GiB bank 解包 OOM，不能凭菜单稳定时的占用把这一配置降低。把连续 backing 改成分段 RAM 还会涉及共享偏移、DMA、native AP–CP 身份合同和迁移兼容，收益需另行量测。

## 最小修改及原因

`runtime/analysis/qemu-kernel-probe.sh` 只修改两类参数：

1. **high-DDR 路线删除通用 `-initrd /initrd.img`**。原有固定 loader 已把同一个文件装载到 `0x504000000`；通用 ARM 启动还会在 `0x48000000` 加载一份。QEMU `hw/core/loader.c` 对 RAM 加载保留源缓冲供 reset 使用，再向 guest RAM 写入，因此重复通用加载同时留下源缓冲和低地址 RAM 副本。本轮 RAM0 为 192 MiB，理论上可消除约 384 MiB 的重复内容。低 DDR 路线仍保留通用 initrd；WBI 分支仍覆盖 boot 参数并清空普通 loaders。
2. **普通和 fast-shm 两个分支删除 `tb-size=2048`，保留 `thread=single`**。QEMU 11.1.2 在当前 64 位构建中按宿主物理内存的八分之一、上限 1 GiB 选择默认 TCG cache。实际读回容量从约 2 GiB 降至 1 GiB。这是容量/映射优化，不能把差额直接计为已释放 RSS。QEMU 用 `_SC_PHYS_PAGES` 查询整台宿主，未按 cgroup 限额自动定容。

保留 `-kernel` 和 `-append`，维持 ARM Linux reset、PSCI 和 secondary CPU 初始化。自动生成的低地址 DTB 位置随通用 initrd 删除而变化；Sony 的实际高 DDR 启动仍消费固定 `0x400002000` DTB。独立验收核对了这一内核入口，不把低地址 DTB 的变化遗漏为“所有地址完全相同”。

无需重编译 QEMU，重新冷启动会消费新的脚本。旧 RAM 会话不因修改启动脚本而自动获得内存收益；新旧迁移流互恢复本轮未实跑。

## 实际量测与验证

在同一 Linux x86_64 宿主、同一只读已准备 QEMU / 官方固件资产上，对基线和候选各建一个独立可写实例，串行执行同一负载：原 RAM0/init/pivot/init2 冷启动、中文首设、Creative Look 60 次 DOWN（每次要求 App 消费和实际 LCD 变化）、返回 HUD、省电、按键唤醒、SD 保存、原厂 19 卷冻结、QMP 正常退出。

两轮分别处于独有 systemd scope，设置 `MemoryMax=6G`、`MemorySwapMax=0`，均无 OOM / OOM kill。**这证明此负载可在 6 GiB 的进程组上限内完成，不代表整台 6 GiB 宿主可运行所有功能。** 构建、GTK/noVNC、宿主系统、长录像、33MP RAW 和独立 CP 的峰值需另计。

每约 250 ms 读取 `/proc/<pid>/smaps_rollup`，最终按 QMP 已认证的实际 QEMU peer PID 筛选。PSS 分摊共享页，避免把 Python / bwrap 的 RSS 混算成 QEMU。下表均为本轮观测值，不是任意场景的保证下限：

| 指标 | 原版 | 候选 |
| --- | ---: | ---: |
| QEMU 采样峰值 PSS | 2,006,627,328 B ≈ 1,914 MiB | 1,607,388,160 B ≈ 1,533 MiB |
| QEMU 采样峰值 RSS | 2,020,683,776 B | 1,622,376,448 B |
| 退出前 memfd 实际分配块 | 1,184,239,616 B | 987,086,848 B |
| memfd 逻辑长度 | 25,769,803,776 B | 25,769,803,776 B |
| initrd ROM 记录 | 低、高地址各一份 | 仅高地址一份 |
| TCG code 使用 / 容量 | 309,885,363 / 2,147,478,528 B | 309,873,555 / 1,073,736,704 B |
| TCG 全缓存 flush | 0 | 0 |
| 从 Popen 至 QMP quit，含导航/省电/保存 | 109.60 s | 110.03 s |
| 完整探针，含派生工厂盘准备 | 130.49 s | 131.46 s |
| 连续实际 LCD 响应 / 保存 / 冻结 / 退出 | 60 / 通过 / 19 卷 / rc=0 | 60 / 通过 / 19 卷 / rc=0 |

PSS 减少 **399,239,168 B（约 381 MiB，19.9%）**，与移除两份 192 MiB 重复内容相符。TCG 本轮生成代码约 296 MiB，两种容量都未触发全缓存 flush；单轮耗时相近，不据此宣称全面性能基准通过。

两个 scope 的 `memory.peak` 都触及 6 GiB，`memory.events max` 分别为 30,201 / 24,898。scope 还计算工厂盘准备、文件页缓存和辅助进程；发生过限额回收压力。因此不能用该峰值主张整个 scope 节约了多少内存，也不能据此给出绝对最低容量。上面的内存降幅只比较实际 QEMU 的 PSS。

### 源码、回归和独立验收

- 新增 **13** 项：执行生产 shell 参数块的 12 个组合，覆盖低/高 DDR、fast-shm、WBI、cold/quiet；另 1 项核 24 GiB 稀疏 backing 的初始分配和控制头读回。
- 既有适用回归 **27** 项通过：冷启动控制、共享显示/输入、RAM 恢复合同。未重复计入上述 13 项；main 工作树未构建的原生混合器检查未执行。
- 量测器故障路径补 **5** 项：同步 HMP/`/proc` 诊断失败仍发送正常 quit，QMP 失步不盲发 quit，采样异常和空 QEMU 样本必须拒绝有效结果。
- 独立验收使用 **2 个工作线程、合计 9 个检查组**。线程 1 核 ARM 加载、复位/PSCI、迁移合同和参数回归，共 4 组；线程 2 初验共 3 组，发现两项量测器 P2：诊断可阻止 quit、采样异常可被当成正常停止。主会话修复后，同一线程 2 补跑 2 组（5 项故障回归及 selftest），均 rc=0，确认两 P2 消除，并独立重算两轮 PSS。组数与线程数分开记录，不把重复测试次数当新增覆盖。
- `bash -n`、`git diff --check` 通过。生产脚本的实际候选 SHA256 为 `9550391ee7985bc51d2faea484e51390a36c821c209db0de57fc3c88ef9d984f`；原版为 `93848be7780572afcca49b851b29ab6000ad67d0dede345e25c8aedf7e328185`。
- 全仓库 `sha256sum -c SOURCE-SHA256SUMS` 为 **rc=1，134 处既存摘要不匹配**。主会话与修改前 HEAD 逐项核对，失败集合和实际内容一致；本次 7 个源码/文档文件摘要另行通过，清单只更新这些明确范围，不回填无关旧摘要。原始失败日志和 `source-assessment.json` 保留，整仓库摘要检查不记为通过。

实际两轮使用量测器 v1；旧源码保留于任务数据 `probe-v1.py`，原始收据不回填。主会话另核样本数、QMP peer PID、完整 ROM/JIT 响应、真实退出与原始日志，没有把 `probe_completed` 单独当成量测通过。最终量测器增加异常回传、独立 `measurement_valid`、exe 分类及源码摘要，故障分支由上述纯 mock 回归验证；生产参数未再修改，未为量测错误处理重复创建大实例。

## 复现与证据

[probe.py](probe.py) 复用 issue #2 已有实际菜单/保存探针。它只把所选启动脚本的资产根路径绑定到准备产品，记录原脚本和派生脚本摘要，所有写入在新输出目录中；不复制整套工程，不修改被复用的只读输入。

先在项目内创建专属 `TMPDIR`，然后使用自己的已准备产品和不存在的输出目录。例如：

```bash
TMPDIR="$PWD/runtime/diagnostics/my-memory-tmp" \
  systemd-run --user --scope --unit=a7c2-memory-example \
  --property=MemoryMax=6G --property=MemorySwapMax=0 \
  --property=MemoryAccounting=yes \
  python3 -B report/2026-12-07-memory-budget/probe.py \
    --product "$PWD" \
    --output "$PWD/runtime/diagnostics/my-memory-run" \
    --launcher "$PWD/runtime/analysis/qemu-kernel-probe.sh" --count 60
```

systemd 用户服务和 memory controller 必须可用；内存过低可能使本轮独有实例失败，原始输出和退出状态应保留。该探针不是宿主内存探测器，也不会自动声称通过完整相机功能。纯故障检查可运行 `python3 -B -m pytest report/2026-12-07-memory-budget/test_probe.py`，并显式配置项目内 pytest 临时目录。

本机受管证据（未加入源码交付）位于：

- 准备产品 `runtime/diagnostics/memory-budget-baseline-20261207/` 与 `memory-budget-candidate-20261207/`：原始采样、QEMU 命令、smaps、ROM/JIT 读回、菜单像素、保存/冻结/退出收据和两份独立盘。
- main 工作树 `runtime/diagnostics/memory-budget-20261207/`：基线恢复脚本、v1 量测器、主会话核收脚本、`assessment.json`、分项 `storage.json`、测试和独立验收日志。

两个 VM 均以 QMP 正常退出，owner group 已退出，稀疏 memfd 随持有者退出而释放。两份冻结实例和原始对照证据约 **6.21 GB 实占**继续保留，下一消费者为内存结论复核及低内存环境重现；删除前仍须完成全部引用、别名和恢复依赖核查。本轮未执行磁盘回收，实际回收 **0 B**；文件系统可用字节和最终分项账本以任务收尾收据为准，系统净变化不记作本任务回收。

未重新验证 ARM64 宿主、GTK/noVNC 操作、完整拍摄/长录像、native AP–CP 双实例、WBI 或实际 RAM 保存恢复。保留原 guest bank 和地址合同；本报告的冷启动及菜单结果不提升这些未测范围。
