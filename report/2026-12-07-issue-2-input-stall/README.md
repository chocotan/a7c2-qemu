# Issue #2：Creative Look 连按后消息池等待

已解决本 issue 复现出的消息池生命周期问题。排查、实现和本报告由 AI 编程助手在仓库所有者授权下完成；不把这些结果解释为全部 CP 业务或所有冻结情形已实现/排除。

## 原因与复现

使用官方 ILCE-7CM2 2.01，`BODYDATA.DAT` SHA256 为 `eb4943e6099754d64deaef5047942e9bfe258f232d0b7bc39fa23b3cd10e1e31`；原 `appFw.so` 为 `2ea02f7ecbc5bb917316fe8ef4ce5ffd87eb66efaae78ba2ce11420552df539b`。宿主为 Linux x86_64，复用实际原冷启动、原 App32 队列及窗口 Fast-SHM 输入，按约 3 Hz 操作 Creative Look，逐次要求原 App receive 和稳定改变的真实 LCD。

原版第 329 次 DOWN 附近冻结。AppFw 停在原 `vpool_alloc → osal_valloc_msg_wait → appFw+0x1795708`，申请 `0x9088076b` GUI 元数据；后续约每 32.5 秒 guest 时间重复 `-1022`。GUI/OSD consumer 此前持续提交，没有退出故障。

卡住的池由官方 **`osal_uipc.ko`** 实现，公共变量池容量 **512 KiB**，不是新增的宿主池。同跑原 `/proc/osal/uipc` 读回：

| 状态 | 当前总空闲 B | 最大连续空闲 B | 当前消息数 | `8FC` outstanding |
| --- | ---: | ---: | ---: | ---: |
| 连按前 | 438,144 | 14,976 | 366 | 212 |
| 冻结现场 | 22,272 | 832 | 2,805 | 1,526 |

原 kernel 在没有 public sender 时，对远端异步发送打印 `Skip snd` 后返回 0，却不投递也不释放原 envelope；发送方因此不再释放。按键/电源通知、1504B GPS 周期消息和 UPM publication 长期占住公共池，形成资源压力和碎片化。相关历史证据见 [GUI 分配等待](../live-input-graphics-wait.md)与[公共池调查](../functional-camera-evidence/p1-candidate15.md)。

三个目的统一改成发送失败的实验未出现正常首设 LCD。原 UPM 的某些失败分支会先无限等待 semaphore，因此该方案未采用。

## 修复

原冷启动在原 `osal_uipc` 装载成功后注册 [虚拟 CP 运输](../../source/cp-transport/README.md)，保留已有软件模型优先处理的行为：

- 对仍到达原 public 边界的未实现**异步**消息，记录最近 16 笔有界诊断，随后调用原 `osal_free_msg(destination,message)` 释放 envelope。未知消息也跳过，不再永久积累；不解引用、释放或调用 payload 中的指针。
- 按原 ABI 提供异步/同步两个函数指针槽。未实现**同步**请求返回 `-1020`，保留调用方请求及输出，不伪造成功回复或 CP ACK。
- 接管前给每笔在途消息预留 lease；原 free 在 IRQ 安全锁外执行。释放失败保存真实负错误码并锁存，不重试、不诱发发送者二次释放。生产 `.ko` 的实际台账和历史实体有构建检查。
- public owner 冲突不覆盖；最终 bootin 同时核成功标记和已装模块，官方 init2 忽略 insmod 返回码也不能放行失败。

没有扩大 OSAL 池、修改官方内核/库、强行清除 App 状态或伪造成像完成。

另修复宿主 `VideoRecordManager.stop_if_recording()`：未录像时，原实现持有普通 Lock 又调用再次取锁的 `snapshot()`，会导致 OFF/export 死锁。现在从锁外取快照，空闲时也不残留 stop request。

## 验证结果

| 层次 | 结果 |
| --- | --- |
| 原问题 | 两轮实际冻结栈；自动轮第 329 次附近冻结，并取得同跑池/队列快照 |
| 初始有限通知候选 | 1,000 次 DOWN、之后省电/唤醒、保存及 QMP 正常退出通过 |
| 通用 async 跳过版本 | **2,000 次 DOWN**，每次真实 LCD 改变；之后省电/按键唤醒、保存、19 卷冻结、QMP rc0/owner group 退出通过 |
| 最终错误码 ABI 修正 | 当前源码对应模块另跑 **300 次 DOWN**，上述恢复和正常退出通过 |
| 通用跳过版本池读回 | 2,000 键前后空闲均 **521,984B**，最大块均 **518,784B**；消息数 **25→25**；`83F/86F/8FC` outstanding 均 **0→0** |
| 最终 ABI 模块池读回 | 300 键前后空闲均 **521,984B**，最大块均 **518,400B**；消息数 **25→25**，上述三队列均0 |
| host 所有权/启动/关闭回归 | **104 passed**；覆盖未知跳过、同步原值、双线程固定失败交错、真实产物台账、非零构建失败保全和新尝试恢复、BOOTIN 拒绝失败 |
| host 媒体/活动录像/空闲关闭 | **3 passed**，含真实 H.264/MP4 编码、保存、ffprobe 和解码 |
| 独立验收 | 2 个检查组，每轮 2 个 AI 工作线程，共2轮；旧 P1 已修复，后续错误码与失败收据 P2 已补检查 |

最终模块 SHA256 为 `a3d3914e4e4dae6db27b87b6b2864d5061025010cd1f1308ef2f041c7b0f0292`，源码、构建收据、派生 payload 与 guest OpenSSL 读回一致。

额外执行的旧 `test_original_cold_launcher.py` 有5项未变 fixture 失败，原输出保留；未修改生产边界去迁就这些旧用例。104项不是全仓库测试通过。

## 复现、更新和边界

更新 `main` 后需**重新冷启动**。新模块由 cold prepare 自动构建并纳入派生 payload，不需要重新编译 QEMU。旧 RAM 快照继续复用捕获时的 build，不会自动获得修复；不删除或修改它们及 backing 依赖。

`probe.py` 驱动实际后端与原 LCD，没有替代画面；更新后的已准备产品可执行：

```bash
python3 -B report/2026-12-07-issue-2-input-stall/probe.py \
  --product /absolute/path/to/prepared/product \
  --output /absolute/path/to/prepared/product/runtime/diagnostics/issue-2-new \
  --creative-look --count 2000 --candidate
```

输出目录必须不存在。`--factory` 可复用已核验只读 factory，新增前核 64 GiB 余量及本轮12 GiB峰值。实际长测使用准备好的产品资产和本 main 的运输模块/冷启动 adapter，经既有 helper 清单装配；没有改另一个工作树的权威源码。

**未覆盖**：ARM64 宿主与原报告 noVNC 前端、完整 main 窗口默认入口的端到端启动、兼容 direct-bootin 路线、修改后 RAM 往返，以及未模拟的 CP/物理硬件功能。未实现同步业务现在明确不可用，不能把跳过消息当作对应功能成功；不保证任意固件代码不再出现其它等待或冻结。

## 本地证据与资源

原日志、截图、私有盘、构建 JSON 和收据留在受管 `runtime/diagnostics/issue-2-*-20261207/`，不提交：

- `issue-2-guest-stacks-20261207/`：冻结栈与原 OSAL/AP/CP 的有界静态证据。
- `issue-2-pool-readback-20261207/`：第329次附近复现及完整 free-list。
- `issue-2-candidate-v1-20261207/`、`issue-2-final-discard-20261207/`、`issue-2-final-abi-20261207/`：1000/2000/300键原输入、LCD、池、保存与退出收据。
- `issue-2-baseline-20261207/final-assessment-v2.json`：最终核收；首次解析漏计缩进 free-list 行，旧结果保留并由v2明确取代，没有用于交付统计。
- `issue-2-baseline-20261207/storage-final.json`：专属输出采样实占 **18,239,139,840B**，实际回收 **0B**，采样文件系统可用 **186,059,984,896B**；净空间变化不当作任务回收量。

实验进程均已正常退出或按任务身份取消。首轮宿主关机死锁以固定世代/pidfd 取消，原失败盘保留；ECHILD 的真实退出码未知，没有补写 `-9/137` 或改计正常退出。两个取消轮的5个原路径 socket 节点随失败材料保留，未宣称完整活引用回收审计。保留材料下一消费者为 issue 复测/恢复核对；仅在证据接管、恢复/backing 依赖及精确活引用核清后回收。**未执行回收。**

回退应先停机并核 owner 退出，再恢复本次前的 cold adapter/源码并冷启动；没有热卸载模块的恢复承诺。原 BODYDATA、官方程序、现有用户实例及其它工作树保持受保护。
