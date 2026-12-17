# 小米 10S（thyme）刷入 ArmadaOS：实机复盘

> 状态：本机已刷好。B 槽普通重启可进 Steam 游戏模式，内屏可见、触摸正常。完全关机后的冷启动、休眠唤醒尚未验收。
>
> 设备：Xiaomi Mi 10S（M2102J2SC，codename `thyme`，SM8250 / 骁龙 870）。引导仍是解锁后的原厂小米 ABL，不是 OpenABL。
>
> 本文是过程、步骤和踩坑的总结。实验日志在另两篇：[显示排查交接](thyme-armada-display-handoff.zh-CN.md)、[B 槽持久化与回退](thyme-v9-persistent-game.zh-CN.md)。早期的双槽全量方案已过时，见 [刷写方案历史稿](armada-thyme-flash-plan.zh-CN.md)。
>
> **已经能进系统的这台手机，不要再跑 `flashable/flash.sh`，不要擦 `userdata`，不要写 A 槽或 DTBO。**

验收记录写于 2026-12 初，本文于 2026-12-17 汇总。

## 1. 结论

小米 10S 不在 [Armada 官网支持列表](https://armadaos.dev/devices/supported-devices/) 里。官网的 SD 卡安装和 OpenABL 菜单（切回 Android、卸载 CFW）不适用。本机走的是社区移植：原厂 ABL 从 Android 的 `boot` 分区启动，根文件系统是写进 `userdata` 的普通 ext4，没有 bootc、OSTree 和 OTA。

发布包里的 `boot_b.img` + `flash.sh` **不是** 最终能用的组合。真正刷好的状态是：

| 项 | 本机结果 |
|---|---|
| 系统 | 单系统。Android 用户数据已被 ext4 根分区覆盖，切槽也找不回来 |
| 根分区 | UUID `6d0d26e0-0195-45b8-ae8c-8758ebf563d8`，`x-systemd.growfs` |
| 内核 | 仍报告 `7.2.0-rc5-sm8250-modem+`，但 **不是** 容器流水线导出的那份 boot |
| 当前启动 | 活动槽 B，当时写入的是 `boot-thyme-j2s-0a-graphical.img`。本机这份镜像已于 2026-12-17 删除，现存副本在手机的 `boot_b` |
| 回读校验 | `boot_b` 前 39,653,376 字节 SHA-256 为 `e104237dfe708a2a57ae13dfc700e75ade9f51c6d531e5eb8e418610788895f1` |
| 显示 | J2S MP 42 02 **0A**，1080×2340 @ 60 Hz，DSC 切片 540×12。不要按 `oled_panel_id=0B` 选驱动 |
| A 槽 | 仍是 HyperOS 内核 + TWRP，作为恢复环境。不是第二套 Armada |
| 登录 | 用户 `armada` / `armada` |

用户拔掉 USB 后，在手机上普通重启，确认 Steam 画面清楚、触摸有反应。这一步之前，同一份根分区上的原版 v9 内核在普通重启时黑屏，只有经过 fastboot 的 RAM 启动或 `fastboot continue` 才能看见。两者不能混为一谈。

## 2. 现在的分区

| 对象 | 状态 | 注意 |
|---|---|---|
| `boot_a` / `vendor_boot_a` / `dtbo_a` | 保留安装前的恢复组合 | 用来进 TWRP。不要覆盖 |
| `boot_b` | J2S 0A 修复镜像 | 只写这一个槽才让普通重启亮屏 |
| `dtbo_b` | 空分区 | 主线 DTB 没有 `__symbols__`，原厂 overlay 会让 ABL 直接失败 |
| `userdata` | Armada ext4 | TWRP 里对应 `/dev/block/sda35`。**不要 Wipe / Format Data** |
| `super` / ABL / XBL | 未改 | Android 系统分区还在，但用户数据已经没了 |

硬件对账见仓库根目录 [`thyme_hardware_info.txt`](../thyme_hardware_info.txt)。和启动相关的匹配值：`qcom,msm-id = <0x164 0x20001>`，`board-id = <0x2d 0>`。boot 几何是 header v1、pagesize 2048、kernel/tags `0x10000000`。

## 3. 踩坑（按代价排）

1. **不要把官网流程套到 thyme。** 没有 OpenABL，就没有「Boot mode: Android / Uninstall CFW」。回退只能靠 fastboot 和留好的 A 槽。
2. **不要对已经刷好的手机跑 `flash.sh`。** 脚本会擦双槽 DTBO、写双槽 boot，再擦并重写 `userdata`。A 槽 TWRP 和现有根分区（含 Steam、网络和本机修正）会一起没。
3. **不要混用两次构建的 boot 和 rootfs。** 更不要拿 Android 的 `4.19.157` 去对 Armada 的 `7.2`。两套内核没有对齐关系。在 TWRP 的 4.19 内核里 chroot Armada 根分区，模块版本必然对不上。
4. **发布版 `boot_b.img` 有两层 initramfs。** 内核里已经有约 19.4 MB 内置 initramfs，boot 镜像又附了约 41.2 MB 外置 dracut。内置 `/lib` 是非空目录，外置期望 `/lib -> usr/lib`。这是解包推出的失败路径，不是抓到的 PID 1 `ENOENT`。实际写入时只保留内置 initramfs。
5. **文档里的「UUID 绑定」不要理解成原始镜像已经这么做。** 原始 fstab 用的是 `PARTLABEL=userdata`，设备树里还有过时的 `/dev/sda38`。成功的 boot 把命令行和设备树都改成了实际 ext4 UUID。
6. **活动槽为 A 时，`fastboot boot` 会被 `dtbo_a` 打回来。** ABL 日志是 `ApplyOverlay: ufdt apply overlay failed`，主机上却可能已经回 `OKAY`。内核没有跑。RAM 对照前要先 `fastboot set_active b`。
7. **不要用黑屏、没有 USB 网卡或空 pstore 判断「没进内核」。** TWRP 能读 `logfs` 里轮转的 UEFI 日志，比看 logo 或 fastboot 返回时间可靠。这次没拆机接串口。
8. **Mac 上 RNDIS 不出网卡。** USB 产品名能看到 `armada`，但没有对应接口。后来只改已安装根分区里的 gadget 脚本，改成内核已支持的 ECM，没有再次格式化。SSH 走 IPv6 链路本地地址，不用 ADB。
9. **主机侧 CRC 正常不等于屏幕解码正常。** 混合器和编码器 CRC 在 RAM 亮屏和 B 槽黑屏时可以完全相同。验收只认用户肉眼看到的画面。电源寄存器、亮度读回、服务在跑，都不能代替。
10. **不要按 `androidboot.oled_panel_id=0B` 选面板表。** 固件实际打印的是 `J2S MP 42 02 0a`。拿 J2 MP 0B POST 的 28 条初始化表去点这块屏，实测仍是黑的。
11. **这些方向已经证伪，不要再当下一步：** DSI 命令分组（`MIPI_DSI_MSG_CHAIN`）、厂商内核那张冷启动长表、只补亮度阈值、把行宽改一半、升供电、复位后立刻读寄存器、用 v10「只唤醒」代替目视。v10 把 `0x0C` 读回成了 `0x9C`，人眼仍是黑屏。
12. **读失败不要当成休眠。** 有一轮候选在早期 DSI 错误时没走任何分支，不能用来判定初始化表无效。硬件复位后立刻读 `0x0A` 会超时，那是探针自己引入的。
13. **USB Hub 会把 14 GB 根分区写到一半。** 本机经 GenesysLogic Hub 时中断过。大文件直连主机。中断后从失败的分区重做，不要顺手擦别的分区。
14. **重新跑现有容器流水线，得不到这块屏。** J2S 0A 修复在 `flashable/thyme-j2s-0a-normal-boot/` 的面板驱动里，**还没有** 进 `kernel-thyme` 的构建输入。另外，根分区里的 ECM、KWin 私有库、UCM 和 WirePlumber 规则也不在发布 boot 镜像里。刷上游 rootfs 会把它们冲掉。
15. **不要把含账号和 Wi-Fi 密钥的 userdata 当分发镜像。** 本仓库也不收那些数十 GB 的 `*.img`。

## 4. 实际走过的步骤

下面是这台手机已经做完的过程，用来对照，不是再刷一遍的操作单。

### 4.1 刷之前

- 确认 `product=thyme`、bootloader 已解锁（`verifiedbootstate=orange`）、原厂小米 ABL。
- 记下槽位、分区大小和面板名。本机 boot 分区 192 MiB，userdata 约 106.3 GiB。
- 备份当时的 `boot_b` 和 `dtbo`。这些备份是本机文件，体积太大，没有进 Git。
- 校验导出镜像：`rootfs.img` SHA-256 为 `7de698c4edb9623853778e53e484e37e9cd4d1b0949d48332a76701c17afa9c8`，内核与 `/usr/lib/modules/7.2.0-rc5-sm8250-modem+` 一致。
- 电量充足，USB 直连。接受 `userdata` 被擦掉。

### 4.2 写入系统（只做过一次）

没有按发布脚本去写双槽。实际留下的组合是：

1. 只写 B 槽 boot。用的是修正后的镜像：发布版内核，只留内置 initramfs，保留 `clk_ignore_unused pd_ignore_unused`，根设备改成上面的 ext4 UUID。
2. 只擦 `dtbo_b`。A 槽 DTBO 保留，供 TWRP 使用。
3. 用预先解码校验过的 `rootfs.simg` 刷 `userdata`，17/17 块成功，约 329 秒。日志在 [`flashable/thyme-recovery-backup/install.log`](../flashable/thyme-recovery-backup/install.log)。
4. `set_active b` 后普通重启。先看到 USB 产品名 `armada`，再用 SSH 核对内核和用户态。

这一步只证明进了用户态。当时内屏并不正常。

### 4.3 管理通道

- 在 TWRP：`adb devices -l` / `adb shell`。TWRP 挂上了 `/data`，不代表正在跑 Armada。
- 在 Armada：USB SSH，不用 ADB。本机 Mac 上曾是 `en13`，地址 `fe80::54:48ff:fe59:4d01%en13`。重接后用 `networksetup -listallhardwareports` 确认网卡名，再换掉接口后缀。
- 连接形式：`ssh -6 -l armada 'fe80::54:48ff:fe59:4d01%en13'`。用户名和地址分开传。
- 旧会话里的 `$PD`、`rssh`、`ramrun` 不要假设还在。

### 4.4 屏幕是怎么定位的

面板能回答 DCS，但两套系统把它带到了不同状态：

| 实机状态 | 电源 `0x0A` | 亮度 `0x52` | 人眼 |
|---|---:|---:|---|
| TWRP 短按唤醒 | `0x9C` | `0x012C`（300） | 能看到 TWRP |
| 早期 Armada 冷初始化 | `0x0C` | `0x0000` | 黑屏；软件亮度怎么变，屏端不变 |
| v9 经 fastboot 的启动 | `0x9C` | 1535 | Steam 可见 |
| 原版 v9 普通重启 | `0x0C` | 0 | 黑屏；同一套主机 CRC 仍与亮屏相同 |

排查时一次只改一件事，并且先用 `fastboot boot` 做 RAM 对照，不写分区。走过的阴性结果：

- 命令分组被控制器接受，屏幕仍黑。不是根因。
- XBL 里那张 J2 MP 0B POST 表不是本机选中的面板。
- 纯继承（`prepare` 什么都不发）只有噪点一闪，随后 TE 卡死。
- 主动重发 PPS 和压缩启用，也不能稳定显示。
- v9 保留固件解码器状态、单编码器、540×12 DSC、`GPIOD_ASIS`、60 Hz 和 28 ms 等待后，RAM 启动第一次看到完整色条，之后看到桌面和 Steam。把这份镜像写进 B 槽后，普通重启仍黑。
- 差异出现在 Linux 第一次送像素之前：RAM 启动时 GPIO66 在首帧前就有上升沿，普通 B 槽启动时这段窗口里一直是低。

### 4.5 最后一处修复

在 DSI 已经连上、驱动完成 `prepare` 之后再读屏。只有读回**恰好 1 字节且值为 `0x0C`** 时，才发送与本机匹配的 J2S 0A 固件序列，并恢复请求的亮度。已经唤醒，或者读失败，都不发这张表。

直接启动（boot ID `2242ac1c-81a5-4b4b-9616-98ae3f1db3b5`）实测：面板从 `0x0C / 0` 到 `0x9C / 1535`，GPIO66 在 3 秒内 179 个上升沿。同一份内核做 RAM 对照时保持 `0x9C`，不重新初始化，画面也正常。

源码在 [`flashable/thyme-j2s-0a-normal-boot/panel-j2s-0a.c`](../flashable/thyme-j2s-0a-normal-boot/panel-j2s-0a.c)，固件表在同目录的 `j2s-0a-xbl.inc`。这不是上游仓库里的默认面板驱动。

### 4.6 怎么算刷好

同时满足才算，缺一条都不算：

- 新的 boot ID，不是上一次 RAM 启动的延续；
- 根仍是原来的 ext4 UUID，`uname -r` 仍是 `7.2.0-rc5-sm8250-modem+`；
- 回读的 `boot_b` 前缀哈希等于上面那一串；
- A 槽和两槽 DTBO 的哈希没有被这次写入改掉；
- 拔掉电脑后，不进 fastboot，在手机上普通重启，内屏能看清 Steam，触摸能操作。

Steam 是否登录、代理是否可用、休眠和通话，都不当作开机成功的条件。

## 5. 进系统之后还改过什么

这些在根分区里，不在 boot 镜像里。

- **默认会话**是游戏模式（`armada-session-default.service` + SDDM），不依赖 Steam 账号自动登录。
- **KDE** 需要与 KWin 6.7.5 匹配的 `libKGlobalAccelD`。系统里的 6.8.3 缺符号。`prepare-kde.sh` 验签后只把该库放到 `/usr/local/lib/armada-kwin-6.7.5`，不降级整个系统。
- **切会话**不要靠界面上的 Return to Game Mode。这个内核没有 tracefs，按钮不会自己好。先保存应用，再经 USB SSH：
  - 到桌面：`sudo /usr/libexec/armada/session-control switch-desktop`
  - 回游戏模式：`sudo /usr/libexec/armada/session-control default-gamemode && sudo systemctl restart sddm`
- **音频**：UCM 只在控件存在时才加载 Voice Call，避免缺少听筒混音器时把 HiFi 也带坏。WirePlumber 只对本机内置麦克风和外放强制 S16LE。KDE 录音测试要选 `HiFi (InternalMic, Speaker)`，不要选听筒。用户确认录音波形有变化、外放能听清。听筒音质和通话没测。
- **触摸键盘**：Maliit 配合 KWin，已能输入并提交。游戏模式的触摸在最终重启里另外确认过。
- **无线**：桌面会话里通过网关和外部 HTTPS 检查。国内 Steam CDN 仍不稳，要代理或 `steam-now` 离线模式。

## 6. 坏了怎么回

先分清是哪一层坏了。有 SSH 就先看 `journalctl -b -u sddm` 和 `journalctl -kb`，不要因为一次黑屏去擦数据。

进 TWRP（不动根分区）：

```sh
fastboot -s "$SERIAL" set_active a
fastboot -s "$SERIAL" reboot recovery
```

确认 ADB 显示 recovery，且 `ro.boot.slot_suffix=_a`。在 TWRP 里不要点 Wipe。

Mac 上的 boot、rootfs 和分区备份已于 2026-12-17 删除，不能再按旧路径 `fastboot flash`。写 v9 之前那份 `boot_b` 备份的 SHA-256 是 `4b2466fc3162d7591b3ed811f9e7d38da75fe20d3b2ff83216f54198801211dc`，只作记录；它能进用户态，但不是现在这块能亮的屏。现在还在的恢复路径是手机上的 A 槽 TWRP。要再改 B 槽之前，先从手机把当前 `boot_b` 读回来。

回 Android 系统还要另刷当时的 `boot`、`vendor_boot`、`dtbo`，并重新初始化 userdata。那会清掉现在这套 Armada。细节在历史稿第 11 节，确认要放弃当前系统之后再做。

## 7. 还没有验收

| 项 | 状态 |
|---|---|
| 完全关机后的冷启动 | 未做。普通重启通过，不能推广成拔电池 |
| 休眠 / 唤醒 | 未做 |
| 听筒音质、通话 | 未做。旧问题（听筒断续、q6voice 校准）仍在 |
| 90 Hz / HDR | 当前按 60 Hz 点亮 |
| 相机、蜂窝数据、NFC、指纹 | 内核有一部分，用户态没接好；指纹依赖专有 TEE，不支持 |
| 把面板修复合进可重复构建的内核包 | 还没做。现在只能靠已写入的这份 boot |

## 8. 仓库里有什么

Git 里有文档、硬件报告、面板驱动源码、补丁和文本日志。`*.img`、`*.simg` 仍被 `.gitignore` 排除。验收之后，本机这批约 28 GB 的镜像和分区备份已于 2026-12-17 删除，其中包括发布版 `rootfs.img`、各轮 RAM 测试 boot，以及 `pre-v9-installed-boot_b.img`。

哈希还留在文档里，用来识别曾经用过的文件。哈希相同不代表可以拿去刷另一台手机，本机也已经没有这些文件可以再刷。
