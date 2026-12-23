# AIC8800 Driver for Linux 6.18+

本仓库基于绿联（UGREEN）提供的 AIC8800 驱动，适配 Linux 6.18 及以上内核。

## 背景

AIC8800 是 Wi-Fi 6 无线网卡芯片系列。厂商随包提供的驱动只覆盖较老的内核，本仓库在其基础上做了修复，使其能在 6.18+ / 7.x 内核上编译并正常运行。

## 修改内容

- 修复内核 API 变更导致的编译错误（含 `remain_on_channel` 在 7.1/7.2/7.3 上的三次签名变化）
- 适配新的内核网络子系统接口
- 兼容内核 6.18+ 的模块加载机制
- 补齐 Linux 侧的「Zero-CD 模式」切换、固件安装与诊断工具（见下）

## 安装

```bash
sudo bash install.sh
```

脚本依次执行：编译 → 安装模块 → 部署固件与 udev 规则 → 重载模块 → 报告设备状态。

官方图文步骤另见：[AX300 驱动安装教程_Linux_V4.0.pdf](AX300%20驱动安装教程_Linux_V4.0.pdf)。
注意该 PDF 未提及下面两件事，而它们恰恰是装不上的最常见原因。

## 装不上的两个常见原因

### 1. 仓库不含固件，必须单独安装

驱动在运行时从磁盘读取固件（`aicbluetooth.c` / `aicwf_compat_8800dc.c`），路径为 `/lib/firmware/aic8800*/`。
本仓库只收录源码，固件按需下载：

```bash
bash tools/fetch-firmware.sh        # 下载到 firmware/（默认 aic8800DC + aic8800D80）
sudo bash tools/install-firmware.sh # 复制到 /lib/firmware/ 并安装 udev 规则
```

缺少固件时内核日志会显示：

```
rwnx_load_firmware: fmacfw_patch_8800dc_u02.bin file failed to open
load patch bin fail: -1
aic8800_fdrv 1-3:1.0: probe with driver aic8800_fdrv failed with error -1
```

### 2. 网卡初始是「驱动光盘」而不是网卡

这类设备插上后先模拟成一个 3.7 MB 只读 U 盘（里面放 Windows 驱动），不会出现 `wlan0`：

```
lsusb  ->  a69c:5722  aicsemi Aic MSC
lsblk  ->  sda  3.7M  1  flash
```

只有对该盘做一次 SCSI eject，芯片才会重启进入 Wi-Fi 模式并重新枚举：

| CD 模式 PID | eject 后 | 芯片系列 | 固件目录 |
|---|---|---|---|
| `a69c:5722` | `a69c:88de` | AIC8800DC / DW | `aic8800DC` |
| `a69c:5721` | `a69c:88de` | AIC8800DC / DW | `aic8800DC` |
| `a69c:5732` | `a69c:8d80` → `a69c:8d81` | AIC8800D80 / D81 | `aic8800D80` |

`a69c:5722` 切到 `88de` 是本仓库实测验证过的路径（芯片 `chip_id=7, chip_sub_id=1`）。

`eject -s /dev/sdX` 会返回非 0，因为设备在命令执行中途消失，这是**正常现象**。
`tools/install-firmware.sh` 安装的 `/etc/udev/rules.d/99-aic8800.rules` 会匹配 `a69c:572*` 并自动完成这一步。

> 踩坑提示：`udevadm trigger` 默认是 `--action=change`，不会命中 `ACTION=="add"` 的规则。
> 要让已插着的网卡立即切换，必须用 `udevadm trigger --action=add`。

## 诊断工具

```bash
sudo bash tools/try-switch.sh
```

依次尝试 7 种切换方式（udev 规则匹配、`eject`、`sg_raw` 原始 CDB、`usb_modeswitch -K/-R`、解绑
`usb-storage` 等），每步打印 `lsusb` / `lsblk` 状态，并把完整日志写到 `/tmp/aic-switch.log`。

查看内核日志（`dmesg` 在 Arch 上默认限制给 root，普通用户可用 journal）：

```bash
journalctl --no-pager -k | grep -iE 'aic|rwnx|firmware'
```

## 验收

```bash
lsusb | grep -i a69c      # a69c:88de / a69c:8d81
ip link                   # wlan0 存在且 state UP
iw dev wlan0 link         # Connected to ... rx bitrate: ... HE-MCS
```

## 目录

```
aic_load_fw/      固件加载模块（Zero-CD 之后由 aic8800_fdrv 接手 DC/D80 系列）
aic8800_fdrv/     主驱动模块（cfg80211/mac80211 侧）
common/           两个模块共用的 md5、版本与调试头文件
tools/            fetch-firmware.sh / install-firmware.sh / try-switch.sh
install.sh        一键编译 + 安装 + 固件 + udev 规则
```

## 兼容性

- Linux 内核版本：6.18 – 7.x（CI 实编译验证：7.1.8-arch1）
- 芯片型号：AIC8800 / AIC8800DC / AIC8800DW / AIC8800D80 / AIC8800D81 / AIC8800D80X2

## 许可证

本驱动基于绿联官方源码修改，遵循原许可证。
