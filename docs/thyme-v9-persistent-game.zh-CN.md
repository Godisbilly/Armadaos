# 小米 10S：从 B 槽正常重启进入 Steam 游戏模式

**仅适用于本次已经能通过 USB SSH 登录 Armada 的 thyme。不是通用全新刷机包。** 原厂 ABL、解锁状态、A 槽 TWRP 和现有 ext4 根分区均保留。不要运行上一级的 `flashable/flash.sh`，不要格式化 userdata，不要写 A 槽或 DTBO。Steam 登录、代理、休眠和通话不作为开机成功条件。

> 2026-12-17：下文提到的本机 `*.img`（含 J2S 0A 修复镜像、原版 v9 和 `pre-v9-installed-boot_b.img`）已从 Mac 删除。不要再执行那些 `fastboot flash` / `fastboot boot` 路径。恢复仍靠手机上的 A 槽 TWRP。

**本机已通过断线普通重启验收。** B 槽现为 [J2S 0A 修复镜像](../flashable/thyme-j2s-0a-normal-boot/boot-thyme-j2s-0a-graphical.img)，不是下述原版 v9。第一次直接启动后，回读 `boot_b` 前 39,653,376 字节的 SHA-256 为 `e104237dfe708a2a57ae13dfc700e75ade9f51c6d531e5eb8e418610788895f1`，用户确认 Steam 画面和触摸正常。随后用户拔掉 USB，在手机上普通重启，再次确认可见、可操作。无需电脑或 fastboot。已安装的设备不要重刷。此结果不覆盖关机冷启动或休眠唤醒。

**修复位置：** 在 DSI 连接建立后的既有面板读回中，仅当驱动已完成准备、读回恰好 1 字节且值为 `0x0C`，才发送匹配的 J2S 0A 固件序列并恢复请求的亮度。已唤醒或读失败时不发该序列。直接启动（`2242ac1c-81a5-4b4b-9616-98ae3f1db3b5`）实测初始化成功，面板从 `0x0C / 0` 到 `0x9C / 1535`，GPIO66 在 3 秒内观测到 179 个上升沿。RAM 对照保持 `0x9C`，未重初始化，用户确认画面和触摸正常。无需重装 Armada、Steam，也没有改引导固件。

**旧版与回退：** 下文的黑屏记录、安装脚本和 `d036…` 哈希均属于原版 v9。原版保留为回退镜像；仅想临时使用时，在已确认产品为 thyme、活动槽为 B 的 bootloader 中用 `fastboot boot` 加载该 v9，不要运行安装脚本覆盖已修复的 `boot_b`。

**本机实测结果：写入成功，正常 B 槽的内屏验收失败；不要把本包当作已通过独立开机的日用版。** 正常启动进入 Armada 和 Gamescope，但用户确认黑屏，面板 `0x0C / 0`。随后不改任何分区，用同一份图形镜像临时启动，面板为 `0x9C / 1535`，用户看到完整日志、Preparing ArmadaOS 和 Steam 登录页。[两次启动证据](../flashable/thyme-recovery-backup/xbl-panel/v9-persistent-result.log)。已写过本包的设备不要重复刷写。若要复现可见会话，在本机 B 槽为活动槽的 bootloader fastboot 中运行 `fastboot -s "$SERIAL" boot flashable/thyme-v9-game/boot-thyme-v9-graphical.img`（从仓库根目录执行；这是临时启动，不写分区）。

**普通重启补测：** 从运行中的 Armada 执行普通重启（不是 `reboot bootloader`），B 槽 v9 仍黑屏。v10 对照仅在面板回报休眠时执行原厂序列末尾的退出睡眠、等待 120 ms、开屏、等待 20 ms，不重写解码器。正常开机实测 `0x0C → 0x9C`、亮度读回 1535、Steam 进程在运行，但用户仍确认黑屏。因此不能用状态寄存器或服务代替可见图像验收。[v10 诊断记录](../flashable/thyme-recovery-backup/xbl-panel/v10-wake-only.log)。已还原并回读验证 B 槽 v9，A 槽恢复组合及两槽 DTBO 哈希未变；RAM 启动 v9 后，用户确认 Steam 界面重新可见。

**同一图案、同一 v9 的硬件对照：** [亮屏 RAM 数据](../flashable/thyme-recovery-backup/xbl-panel/v9-scanout-compare/ram/)和[黑屏 B 槽数据](../flashable/thyme-recovery-backup/xbl-panel/v9-scanout-compare/normal/)均在同一测试程序下采集。用户确认 RAM 显示完整色条，B 槽始终黑。每个测点各完成 32 次翻页；取每组四次重复图案中间两次的稳定帧，两个启动路径的混合器 CRC 均为 `513f8d5d / fd1d98a4`，编码器 CRC 均为 `ecf18c88 / a87fc4d4`。色条窗口内 `dsc_0` 全部 80 个寄存器字相同，主机 DSI 包长为 1081 字节（含 1 字节 DCS 命令），每行一包。CRC 不测量面板是否实际接收或解码；此次没有在 v10 上测 CRC。

同样翻页次数与间隔，RAM 的编码器翻页序号推进 326，B 槽仅 165；这是主机计数，不是物理 TE 测频。下一项优先对照 J2S 0A 的面板侧 60 Hz 模式和解码状态：采集交接后的 TE 边沿与首次送帧的先后，再决定是否需要按匹配的固件描述符恢复面板时序。不要据此把行宽改一半、升电压或重复刷 v10。本轮未写分区；测试后已临时启动原 v9，用户确认 Steam 恢复可见。

**不下载镜像的 B 槽对照：** 在同一台手机、同一 v9 下，通过 `/sys/kernel/debug/gpio` 只读采样 `gpio66`（引脚保持 `mdp_vsync` 复用）。RAM 启动时 3 秒内观测到 179 个上升沿。普通重启（boot ID `95020137-82b5-471f-b3ae-b33f9281938d`）后，两个 3 秒窗口分别采到 2503、2517 次低电平，没有采到高电平；屏端回读 `0x0C / 0`。轮询可能漏掉短脉冲，这不是首帧前的测量。

**已验证的临时恢复方式：** 在本机原厂 bootloader fastboot 中确认序列号、`product=thyme`、`current-slot=b` 后，执行 `fastboot -s "$SERIAL" continue`，不下载 RAM 镜像，也不刷分区。固件日志记录 `Handling Cmd: continue` 和读取 `boot_b`；新 boot ID `5e166ffc-7514-4ef6-a926-96298725d117`。GPIO66 在 3 秒内恢复 179 个上升沿，屏端回读 `0x9C / 1535`，用户确认内屏 Steam 页面清楚、触摸有反应。两次对照读取 B 槽镜像的路径并不要求相同的引导界面；经过 fastboot 的启动结果不能替代不接电脑的普通重启验收。

**差异出现在 Linux 首次触发像素帧之前。** 同一诊断镜像在面板驱动原有的 28 ms 等待窗口读取 GPIO66，不申请引脚、不改变复用。RAM 启动测到 2 个上升沿，首个上升沿早于主机首次 `ctl_start` 约 23 ms；普通 B 槽启动时 91 次采样全低，最大采样间隔 0.324 ms，之后主机才触发首帧。两次均成功读取 GPIO。这不能区分固件交接时已经不同，还是 Linux 在首帧前改变了面板状态。

**J2S 0A 条件初始化试验未通过。** 候选镜像只在 `prepare()` 读到面板休眠后才发送匹配的固件初始化表。RAM 启动读到 `0x9C`，走保留分支，用户确认 Steam 可见。普通启动（`c1e583d8-d81d-4360-b11c-377395c6d5f6`）在早期读取时出现 DSI 错误，两条分支日志均未出现；稍后的探针才成功读到 `0x0C / 0`。按驱动控制流，条件初始化表没有执行，不能判定表本身无效。不要把读取失败当作休眠并盲发命令。候选已撤回，B 槽写回 v9。

## 产物与依据

- [B 槽安装目录](../flashable/thyme-v9-game/)：`boot-thyme-v9-graphical.img` 只改变 v9 测试镜像的 boot header 命令行，去掉 `systemd.unit=multi-user.target` 和 `armada_panel_test=0a60`。内核、内置 initramfs、追加 DTB 和根 UUID 不变。SHA-256：`d036cb0d534ed0f3ba1eeaee609546daf7ca1b9df9dfb35d21a03360034a3c90`。
- 现有 userdata 已有 Armada、USB ECM/SSH、更新后的 Steam、无线网络、触摸键盘、[音频 UCM](../system_files/usr/share/alsa/ucm2/conf.d/sm8250/XIAOMI-UMI-WCD9380-CS35L41-VA-DMIC.conf) 和 [16 位音频规则](../system_files/usr/share/wireplumber/wireplumber.conf.d/53-thyme-hifi-format.conf)。它们不在 boot 镜像中，刷上游 rootfs 会丢失本机修正；不要把含账号和 Wi-Fi 密钥的 userdata 作为分发镜像。
- KDE 需要 KWin 6.7.5 对应的库。安装目录附 Fedora 签名 RPM，`prepare-kde.sh` 验签并只提取该库，安装至 `/usr/local/lib/armada-kwin-6.7.5`，通过 systemd 用户服务 drop-in 仅供 KWin 使用。不会降级整个系统或把 `/run` 里的临时文件当成永久依赖。
- 显示采用 `GPIOD_ASIS`、厂商单编码器拓扑、540×12 DSC，继承已点亮的面板，不重发 PPS 和压缩启用命令。RAM 启动的桌面、游戏会话和音频验收见[交接记录](thyme-armada-display-handoff.zh-CN.md)。默认游戏模式由 `armada-session-default.service` 和 SDDM 启动，不依赖自动登录 Steam 账户。

## 本机刷前门槛

1. 有可用的 fastboot 数据线、足够电量，能通过 SSH 访问现有 rootfs，也能通过 A 槽 TWRP/ADB 恢复。保存当前会话的工作。
2. 手机 `findmnt -nro UUID /` 必须是 `6d0d26e0-0195-45b8-ae8c-8758ebf563d8`，`systemctl get-default` 是 `graphical.target`，SDDM 和 `armada-session-default.service` 已启用。`dtbo_b` 应仍是本机安装时的空分区，**如果条件变了则停下，不要顺手擦分区**。
3. 刷前分区摘要仍在 [pre-v9-partitions.sha256](../flashable/thyme-recovery-backup/pre-v9-partitions.sha256)。当时的整分区备份 `pre-v9-installed-boot_b.img`（SHA-256 `4b2466fc3162d7591b3ed811f9e7d38da75fe20d3b2ff83216f54198801211dc`）已从 Mac 删除，不要再按这个路径刷写。

## 写入与正常启动

1. 在 **Armada** 中，把安装目录里的 `prepare-kde.sh` 和 `kglobalacceld-6.7.5-1.fc44.aarch64.rpm` 放在同一目录。用 `sudo bash ./prepare-kde.sh` 准备 KDE，必须验签成功且动态链接检查无缺失。游戏模式仍是每次开机的默认会话。
2. 通过 `sudo systemctl reboot --reboot-argument=bootloader` 进入 fastboot。Mac 上用 `fastboot devices` 识别手机，从仓库根目录执行：

   ```sh
   bash flashable/thyme-v9-game/flash-boot-b.sh --flash-boot-b "$SERIAL"
   ```

   `SERIAL` 须先设为该手机实测序列号。脚本锁定具体设备、thyme、解锁、B 槽、分区大小与镜像/备份哈希。任一条件不符则停止。仅写 `boot_b`，成功后正常重启；不执行 `fastboot boot`。
3. 验收须使用**新的 boot ID**：USB SSH 可用、根仍为原 ext4 UUID、`uname -r` 是 `7.2.0-rc5-sm8250-modem+`；`/proc/cmdline` 不再强制 multi-user；核对 `boot_b` 前 39,653,376 字节哈希等于安装镜像；再次核对 A 槽和 DTBO 哈希。SDDM 选择 `gamescope-session-plus steam`，用户能在内屏看到游戏模式界面才算图形验收通过。Steam 登录或网络问题另查。
4. `Return to Game Mode` 的管理服务在此内核缺少 tracefs，按钮并未因此自动修好。需要切换时，先保存当前应用，再通过 USB SSH 用 `sudo /usr/libexec/armada/session-control switch-desktop` 切到 KDE；返回游戏可用 `sudo /usr/libexec/armada/session-control default-gamemode && sudo systemctl restart sddm`。

## 黑屏或不能启动

- 有 SSH 就先查 `journalctl -b -u sddm`、`journalctl -kb` 和显示会话。不要因一次黑屏擦 userdata。
- 无 SSH 或需要立即恢复：进入 bootloader fastboot（必要时使用电源 + 音量下）；核对产品和序列号后执行 `fastboot -s "$SERIAL" set_active a`、`fastboot -s "$SERIAL" reboot recovery`。确认 ADB 显示 recovery、`ro.boot.slot_suffix=_a`。**不要在 TWRP 点 Wipe。**
- 要撤销 B 槽写入：Mac 上的 `pre-v9-installed-boot_b.img` 已删除，不要执行原来的 `fastboot flash boot_b`。仍可 `set_active a` 进 TWRP，不要 Wipe。KWin 私有库和 `/etc/systemd/user/plasma-kwin_wayland.service.d/90-thyme-kwin-abi.conf` 独立于 boot；若以后升级 KWin，重新检查兼容性后移除本次私有覆盖。
