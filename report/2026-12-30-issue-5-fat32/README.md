# Issue #5 · FAT32 虚拟卡导入、关机保存和再次冷启动

[原始反馈](https://github.com/chocotan/a7c2-qemu/issues/5) 来自 Windows 11 上的 WSL2 用户。本次验证环境是 Arch Linux x86_64、dosfstools 4.2、项目 QEMU 与 ILCE-7CM2 2.01 ALLLANG。使用 `original-init-cold` 和软件色卡，没有接入真实设备。WSL2 和 Windows 桌面没有在本轮复测。

## 现象和修复

普通 `mkfs.fat -F 32` 在本机为 1 GiB 和 4 GiB 文件分别留下了 8 和 32 个卷外扇区。`9238ed1` 中，宿主按整文件容量识别 FAT32，漏掉了这类卷。即使宿主已正确处理 FSInfo，guest 的 `rm-file-device.c` 仍会因为容量不完全相等而拒绝注册。实测原厂界面提示无法读取存储卡，串口出现 `FULL_RM_FILE_FAILED`，刷盘返回 `-1021`。该失败实例经身份核对后用 QMP 退出，未保存成功。

宿主和 guest 现在允许通过几何检查、尾部留白少于 64 个 512 字节扇区的 FAT32 卷。宿主只在工作副本中把签名有效的 FSInfo 空闲簇计数和下一簇提示设为未知，保留卷尾数据。新缓存绑定源文件身份，旧缓存失效。完整校验模式分别记录源和工作副本的 SHA256，快速模式没有计算的摘要保留为空。导出仍要求 `fsck.fat -n` 返回 0。

兼容入口的两轮验收显式开启摘要检查，分别核对原卡与 initramfs 成员。`newc` 无法存储单个 4 GiB 文件，兼容入口会在打包这类外部镜像前报错。4 GiB 卡应使用默认冷启动。

## 复现和验收

更新源码后正常冷启动，`run-menu-probe.sh` 会调用 `build-observers.sh` 更新 guest 组件。如果自管构建缓存，请用 `A7C2_FORCE_REBUILD=1` 启动一次。无需为此次修改重编 QEMU。使用自有的普通 FAT32 测试镜像，关闭窗口后等保存完成，再从新的 `SD/card.img` 启动。

```bash
A7C2_SD_IMAGE=/path/to/test-card.img ./start.sh
fsck.fat -n /path/to/first-run/SD/card.img
A7C2_SD_IMAGE=/path/to/first-run/SD/card.img ./start.sh
```

本轮使用[现有控制探针](../2026-12-07-issue-2-input-stall/probe.py) 驱动 `tools/run-original-cold.py` 的 live 路径和实际 App32 输入，读取原厂 LCD。每轮使用独立的出厂内部盘，第二轮只继承第一轮的卡。没有走 GTK 外壳或 RAM 恢复。使用已有并经构建收据核对的 QEMU，重新构建了 ARM64 guest 组件。启动使用默认快速模式，宿主另行核对源卡、导出卡和照片的完整 SHA256。

| 验收项 | 第一次 | 第二次 |
| --- | --- | --- |
| 虚拟卡 | 4 GiB 空卡，留白 32 扇区，主备 FSInfo 已转换 | 复用导出卡，未重复改动 |
| 原厂启动 | RAM0、init、p7、init2、AP 绘制、中文菜单往返 | 同一冷启动链，成功打开已有数据库和 XML |
| 拍摄与播放 | `DSC00001.JPG`，播放显示 1/1 | 拍摄前读回第一张，再写入 `DSC00002.JPG`，播放显示 1/2 |
| 保存与退出 | 原厂刷盘 0、恢复成功、19 卷冻结、QMP 正常退出 | 同前 |
| 独立检查 | `fsck.fat -n` 返回 0，14 个文件 | `fsck.fat -n` 返回 0，15 个文件 |

两张图来自同一静态色卡，均为 640×480、58,241 字节。第一张跨启动内容相同。两次导出的 SHA256 分别为 `5aeef9b42db8e92908993b6fd5d19f0b027009305845150e522fe8a38be39d08` 和 `9fb372d9cbd8277e1e07a45c4c3969590a41f2035b09b60bcda3fc8cedb9e605`。`Free cluster summary uninitialized` 表示空闲簇数需按 FAT 计算，检查器返回 0。

本地私有证据在 `runtime/diagnostics/issue5-cold/`。`first1` 和 `first2` 因外层隔离目录身份和临时挂载点问题提前终止，`first3` 复现 guest 拒卡，`first4` 和 `second1` 是修复后的两轮。各轮 `run/result.json`、`run/SD/export.json` 和 `run/console.log` 分开保留。实例盘及派生启动镜像的恢复映射见本地 `archive.json`。本轮不验证完整物理引导链、真实 ISP、全部自定义 FAT 布局或 WSLg。
