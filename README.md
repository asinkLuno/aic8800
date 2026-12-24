# AIC8800 Driver for Linux 7.3 (USB)

基于绿联（UGREEN）提供的 AIC8800 驱动源码，**只面向 Linux 7.3 及以上内核、USB 接口**。
厂商代码里针对旧内核（2.6 ～ 7.2）、Android、PCI/SDIO、Wireless-Extensions、厂商私有命令等
历史包袱已全部删除（约 2.4 万行），构建零配置，并以 DKMS 包形式安装——内核升级后自动重编。

支持芯片：AIC8800DC / DW / D80 / D81 / D80X2。

## 安装

```bash
sudo pacman -S --needed dkms linux-headers
sudo bash install.sh
```

`install.sh` 做三件事：

1. 把源码拷到 `/usr/src/aic8800-6.4.3.0/`，`dkms add / build / install`（对所有已装头文件的内核都安装一份）；
2. 安装固件到 `/lib/firmware/aic8800DC`、`aic8800D80`，以及让网卡从「驱动光盘」切换为网卡的 udev 规则；
3. 写 `/etc/modules-load.d/aic8800.conf` 让驱动开机即加载，然后重载模块、重启 wpa_supplicant。

以后内核升级，pacman 的 dkms 钩子会自动为新内核重编并安装，不需要再做任何事。

官方图文步骤另见 [AX300 驱动安装教程_Linux_V4.0.pdf](AX300%20驱动安装教程_Linux_V4.0.pdf)，
但该 PDF 未提及下面三个「装不上」的常见原因。

## 装不上的三个常见原因

### 1. 仓库不含固件，必须单独安装

驱动运行时从 `/lib/firmware/aic8800*/` 读取固件，本仓库只收录源码。固件由 `install.sh` 自动下载
（也可手动 `bash tools/fetch-firmware.sh`）。缺少固件时内核日志显示：

```
rwnx_load_firmware: fmacfw_patch_8800dc_u02.bin file failed to open
```

### 2. 网卡初始是「驱动光盘」而不是网卡

设备插上后先模拟成一个 3.7 MB 只读 U 盘，不会出现 `wlan0`：

```
lsusb  ->  a69c:5722  aicsemi Aic MSC
lsblk  ->  sda  3.7M  1  flash
```

对该盘做一次 SCSI eject 后芯片才重启进入 Wi-Fi 模式并重新枚举：

| CD 模式 PID | eject 后 | 芯片系列 | 固件目录 |
|---|---|---|---|
| `a69c:5722` / `a69c:5721` | `a69c:88de` | AIC8800DC / DW | `aic8800DC` |
| `a69c:5732` | `a69c:8d80` → `a69c:8d81` | AIC8800D80 / D81 | `aic8800D80` |

`install.sh` 安装的 `/etc/udev/rules.d/99-aic8800.rules` 会匹配 `a69c:572*` 自动完成这一步。
`eject -s` 返回非 0 是正常的（设备在命令执行中途消失）。

> `udevadm trigger` 默认是 `--action=change`，不会命中 `ACTION=="add"` 的规则；
> 要让已插着的网卡立即切换，必须用 `udevadm trigger --action=add`。

### 3. 驱动在 wpa_supplicant 启动之后才加载

`wlan0` 已出现、`iw dev` 能看到 `phy#0`，但 NetworkManager 一直显示「不可用」、扫不到 AP：

```
wpa_supplicant:  wlan0: Failed to initialize driver interface
NetworkManager:  Couldn't initialize supplicant interface: wpa_supplicant couldn't grab this interface
NetworkManager:  supplicant interface keeps failing, giving up
```

原因：`cfg80211` 随本驱动一起加载；若 wpa_supplicant / NetworkManager 在此之前就已启动，
这个旧实例无法初始化后来才出现的网卡。驱动加载**之后**新启动的 wpa_supplicant 则一次成功。
`/etc/modules-load.d/aic8800.conf` 让驱动开机即加载（早于网络服务），`install.sh` 在热加载后也会重启 wpa_supplicant。
应急办法：`sudo systemctl restart wpa_supplicant`。

## 诊断

```bash
journalctl --no-pager -k | grep -iE 'aic|rwnx|firmware'   # dmesg 在 Arch 上默认仅 root 可读
dkms status                                              # 每个内核一行，应为 installed
sudo bash tools/try-switch.sh                            # 依次尝试 7 种光盘模式切换方式，日志写到 /tmp/aic-switch.log
```

验收：

```bash
lsusb | grep -i a69c      # a69c:88de / a69c:8d81
ip link                   # wlan0 存在且 state UP
iw dev wlan0 link         # Connected to ... rx bitrate: ... HE-MCS
```

## 目录

```
aic_load_fw/      固件加载模块（USB 设备接入后下载固件 / BT patch）
aic8800_fdrv/     主驱动（cfg80211 / mac80211 侧）
common/           两个模块共用的 md5、调试头文件
tools/            copy-source.sh / fetch-firmware.sh / install-firmware.sh / try-switch.sh
                  strip-kernel-compat.py / test-*.sh / test-refactor-equivalence.py
dkms.conf         DKMS 包定义（版本号只在这里）
install.sh        一键：DKMS 安装 + 固件 + udev + modules-load
```

## 维护

- **内核下限**：提升到 X.Y 时运行 `make && uv run --no-project tools/strip-kernel-compat.py --min X.Y.0 --with-macros`，
  它用编译器记录的宏表按 C 语义折叠所有已定死的 `#if`，并用 `tools/test-refactor-equivalence.py` 证明预处理结果不变。
- **测试**：`tools/test-dkms-build.sh <kver>` 以 DKMS 的方式拷贝源码并为指定内核编译；
  `tools/test-refactor-equivalence.py <git-ref>` 逐目标文件比对与某个提交的预处理输出。

## 许可证

本驱动基于绿联官方源码修改，遵循原许可证。
