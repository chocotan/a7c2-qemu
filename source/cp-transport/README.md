# 原冷启动虚拟 CP 运输

这是 QEMU 原冷启动的运输端，不执行 CP，不生成业务 ACK，也不扩大或替换 Sony OSAL 消息池。

原 `osal_uipc.ko` 在缺少 public sender 时会对远端异步发送返回 0，但既不投递也不释放 envelope。发送方认为所有权已经转移，长期菜单操作因公共池耗尽/碎片化而卡在分配。该端点在原 OSAL 装载后注册唯一 public owner：

- 已被用户态软件模型处理的消息仍由原模型处理；只有继续到原 public 边界的未实现异步流量在此记录并跳过，调用原 `osal_free_msg(destination,message)` 恰好一次。
- 有界保存最近 16 笔目的/source/长度/头部/摘要，不解引用、释放或调用 payload 中的指针。
- `osal_reg_public` 的 ABI 是两个函数指针槽。异步槽接管 envelope；同步槽明确返回 `-1020`，不修改或释放调用者的请求，不伪造成功输出。
- 在途和释放失败共用固定容量的 lease 台账；接管前预留容量，释放在 IRQ 安全锁外执行。释放失败不重试，保留记录、锁存故障并拒绝后续接管；不让原发送者再次释放同一笔请求。
- 注册冲突失败，不覆盖现有 public owner。该模块只由原冷启动适配器装入，没有卸载、真机或刷写入口。最终 bootin 另查成功标记和实际已装模块，官方 init2 忽略 insmod 返回码也不能放行失败。

构建复用现有 AArch64 GCC/LD，输出为 `source/build/cp-transport-<source-key>/`，源码 key 包含 C、descriptor 和构建配方。失败材料不覆盖，新尝试使用新目录；完整缓存须通过源码/模块摘要读回。构建还核 6 个原 kernel ABI 导入和生产 `.ko` 中的实际台账、历史实体；volatile 防止优化器删除只供故障调查的记录。

```bash
python3 -B source/cp-transport/build.py
TMPDIR="$PWD/runtime/tmp" PYTHONDONTWRITEBYTECODE=1 \
  python3 -B -m pytest -q source/cp-transport/test_build.py
```

测试直接编译生产 C，覆盖普通与未知异步流量、0/4096B、同步请求原值和调用方所有权、双线程释放、固定交错的失败槽预留、故障锁存，以及首次缺编译器后恢复、缓存复用和篡改拒绝。host 锁适配不等于实际 kernel IRQ 验收；实际菜单、池读回和恢复范围见 [issue #2 报告](../../report/2026-12-07-issue-2-input-stall/README.md)。

原内核 ABI 固定为官方 2.01 的 `4.9.337-scel+ SMP preempt mod_unload aarch64`，非通用 Linux 模块。源码按 GPL-2.0-only 分发，完整许可文本复用 [COPYING](../persistent-flash/COPYING)。
