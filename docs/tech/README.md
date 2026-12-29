# 构建与启动排障

在 `a7c2-qemu` 目录运行。除了 README 列出的主机工具，外部只需要自己的 ILCE-7CM2 2.01 ALLLANG `BODYDATA.DAT` 和 QEMU 11.1.2 源码归档。

先检查本机依赖与输入：

```bash
./tools/check-host.sh
python3 tools/check-source.py
./start.sh --bodydata /path/to/BODYDATA.DAT --prepare-only
```

QEMU 归档应放在 `source/vendor/qemu-11.1.2.tar.xz`。缺少归档或摘要不同会明确拒绝，不自动下载或改用其它版本；固定身份见 [来源说明](../../SOURCES.md)。准备过程从 BODYDATA 导入原厂程序、内核、布局、语言和字体；不读取相机 dump、研究仓库或历史实验目录。

准备通过后构建并运行：

```bash
./build-qemu.sh
./start.sh --bodydata /path/to/BODYDATA.DAT
```

首次运行可能出现语言、日期或教程页面。窗口显示的是固件实际 LCD；取景黑色或某个拍摄操作未完成时，不表示产品已经支持相机成片。当前功能范围以 [根 README](../../README.md) 为准。

Creative Look 连按后停止响应、持续 `uipc -1022` 的消息池问题见 [issue #2 修复与验收](../../report/2026-12-07-issue-2-input-stall/README.md)。更新后需重新冷启动，旧 RAM 快照不会自动获得新的虚拟 CP 运输。

宿主没有 16GB 最低内存硬检查；16/24 GiB 稀疏 backing、实际 PSS 和 6 GiB 受限冷启动验证的区别，见[内存要求与优化实测](../../report/2026-12-07-memory-budget/README.md)。该修改只需重新冷启动，无需重编译 QEMU。

冷启动根身份探测会给 `Uid:`/`Gid:` 行附加每次运行生成的随机 token，并在串口捕获校验时移除完整的规范内核 printk 记录后，对挂载与身份同时重接校验，修复内核日志插入 `Uid:` 行导致的误判，见 [issue #3 修复与边界](../../report/2026-12-16-issue-3-root-identity/README.md)。该修改涉及宿主启动检查与冷启动探测命令；更新后需重新冷启动，无需重编译 QEMU 或重建模块。

无参数默认 `./start.sh` 已实际完成原 RAM0/init/pivot/init2、中文首设、原 HUD／菜单往返与正常保存退出，见[默认入口实跑与首帧等待修复](2026-11-09-default-cold-entry.md)。[窗口接线、文件开发与保存](2026-11-09-original-cold-window.md)及[原冷启动独立 CLI](2026-11-09-original-cold-boot.md)保留各自验收；原 BootROM/CP/WBI 等硬件阶段继续独立未完成。真CP已消费双端GPIO及原样官方BK4并推进至USER_TSK_DRV_INIT，源码、AP GIC/备份索引实测及当前SCU写入阻塞见[CP启动与通知线](../../report/2026-11-11-cp-boot-progress/README.md)。

显式 Sony USB 候选已在原 init2 Senser 服务模式通过本机 VHCI 枚举、配置1／4端点、原 jiritsu 七步认证、19B版本、worker Uid/Gid四列全零、preload中和、70,912B大OUT全文读回与同盘文件/复位周期。构建、隔离依赖及CLI用法见[USB报告](2026-11-09-usb-jiritsu.md)。[普通AP MSC边界](2026-11-10-usb-msc.md)已恢复原选择/连接页，但function、host枚举和存储读回仍未通过；旧失败run不跨轮回填。

窗口内 RAM 会话、保存并退出、同盘恢复原 MENU 和继续操作已实际通过，构建及操作见[窗口 RAM 使用与验收](2026-11-09-window-ram.md)。独立 CLI 的 QMP fd 迁移和 WBI 分账保留在[RAM 恢复说明](2026-11-09-ram-restore.md)；Sony WBI、物理热启动和拍摄不由此提升。

LCD 现支持鼠标左键触屏模拟和 GDK 单指触摸输入，已通过原 AP 坐标事件、菜单像素响应及正常保存退出验收；物理触屏设备和多指手势未验证，见[触屏支持](../../report/2026-11-11-touchscreen/README.md)。

运行数据写在 `runtime/`，不是输入固件。默认冷启动使用 4 GiB FAT32 稀疏虚拟卡，兼容[既有 1 GiB 卡](2026-11-10-1g-sd.md)。遇到读卡失败或 `Free cluster summary wrong` 时请参阅 [issue #5 修复与跨冷启动验证](../../report/2026-12-30-issue-5-fat32/README.md)。虚拟卡位于 `runtime/analysis/menu-runs/run-*/SD/`，设置位于 `runtime/analysis/camera-instances/`。关闭窗口会调用本实例的保存和退出流程；如果界面提示保存失败，应先处理错误并保留运行目录。

如果用覆盖目录测试自制程序，先移开覆盖文件再启动原版本。不要用历史 ELF、旧运行截图或空白资源替代导入失败的固件文件。
