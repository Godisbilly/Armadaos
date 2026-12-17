# 小米 10S（thyme）ArmadaOS 排查交接：v9 已进入可交互的 KDE 桌面

> **最新：B 槽普通重启已通过。** J2S 0A 修复镜像已安装；用户在拔掉 USB 后从手机普通重启，确认 Steam 页面清楚、触摸正常。见 [修复镜像、实测结果与回退](thyme-v9-persistent-game.zh-CN.md)。下述 v9 桌面及黑屏记录均为早期对照。

> **v9 首次通过独立色条验收（一次 RAM 启动）。** 保留 v8 的 `GPIOD_ASIS`、单编码器、60 Hz 和 28 ms 等待，不向屏端重发 PPS 与压缩启用命令。用户在 96 次翻页期间确认完整的上红下蓝画面和左右移动的灰条。v8 在相同图案下只有局部响应。尚未验证第二次启动、图形桌面或休眠恢复；不要把测试镜像直接当日用包。见 [v9 日志](../flashable/thyme-recovery-backup/xbl-panel/v9-runtime.log)。
> 用户随后补充：同一次测试还在手机内屏看到了完整的命令行页面和系统启动页。这是色条之外的目视证据；两个页面未与日志逐帧对时，不能据此认定已进入桌面或游戏模式。该次测试从 RAM 启动，没有重刷系统。
> **第二次 v9 RAM 启动：桌面和实际操作已验收。** 原 rootfs 的 KWin 6.7.5 加载 `libKGlobalAccelD` 6.8.3 时缺少符号。只给本次 KWin 会话使用签名验证通过的 Fedora 6.7.5 库后，KDE 在 DSI-1 上以 1080×2340 @ 60 Hz 运行，用户确认菜单可开合。见 [桌面记录](../flashable/thyme-recovery-backup/xbl-panel/v9-desktop.log)。临时桌面选择和兼容库位于 `/run`，不会跨重启保留。
>
> **输入、联网、录音回放：** Maliit 配合 KWin 触摸弹出策略已能输入并提交 `123`；无线连接通过网关和外部 HTTPS 检查。音频使用[按控件存在性选择的 UCM 配置](../system_files/usr/share/alsa/ucm2/conf.d/sm8250/XIAOMI-UMI-WCD9380-CS35L41-VA-DMIC.conf)和[仅限 thyme 内置麦克风与外放的 S16LE 规则](../system_files/usr/share/wireplumber/wireplumber.conf.d/53-thyme-hifi-format.conf)。KDE 录音测试需选择 `HiFi (InternalMic, Speaker)`，而不是听筒。用户确认新录音波形有变化、外放能听清刚录的内容；未测试通话或听筒质量。
>
> 固件实际选择 J2S MP 0A，非 J2 MP 0B POST。见 [XBL 选择日志](../flashable/thyme-recovery-backup/xbl-panel/logfs-grouped.txt#L452-L458)、[匹配的描述符](../flashable/thyme-recovery-backup/xbl-panel/Panel_J2S_MP_42_02_0a_amoled_dsc_cmd.xml) 和 [v8 实机记录](../flashable/thyme-recovery-backup/xbl-panel/v8-runtime.log)。两套软件在 60 Hz 全屏模式下生成的 128 字节 PPS 相同，不代表已验证面板采纳。保留 A 槽恢复环境，勿运行 `flash.sh`。

## 先读这三条

1. **不要从刷机重来。** 原 Armada 根分区和 Steam 安装均保留；修复位于显示驱动，不需要重新安装用户态。
2. **当前是 B 槽独立启动，不依赖 RAM 镜像。** A 槽恢复环境、两槽 DTBO 和原版 v9 回退镜像均保留。
3. **验收以可见图案为准。** TWRP 请求 300 时屏端读回 `0x012C`。早期 Armada 冷初始化读回零；v7/v8 的继承路径已能读回 `0x05FF`（1535）。后者仍显示噪点，因此单看电源状态、亮度或翻页完成均不足以判定内屏正常。

## 1. 手机和分区现状

| 对象 | 交接状态 |
|---|---|
| 手机与主机 | 小米 10S，代号 `thyme`，SM8250-AC / 骁龙 870。只有一台 Apple Silicon Mac。设备标识、分区和面板的实测值见[硬件报告](../thyme_hardware_info.txt)。 |
| A 槽 | 可启动 TWRP，使用 HyperOS 4.19.157 内核。保留 `boot_a`、`vendor_boot_a`、`dtbo_a` 作为恢复路径。TWRP 不是 Armada。 |
| B 槽 | 已写入 `flashable/thyme-v9-game/boot-thyme-v9-graphical.img`。旧 Armada `boot_b` 整分区备份为 `flashable/thyme-recovery-backup/pre-v9-installed-boot_b.img`。`dtbo_b` 维持原先的空分区，不要恢复 Android overlay。 |
| 共享 `userdata` | 在用户明确确认后已覆盖为 Armada ext4 根分区，不是双系统。Android 原用户数据不能靠切槽恢复。UUID `6d0d26e0-0195-45b8-ae8c-8758ebf563d8`；恢复环境中对应 `/dev/block/sda35`。**TWRP 不要执行 Wipe / Format Data。** |
| 引导固件 | 使用已解锁的小米原厂 ABL。这轮安装没有刷 ABL、XBL、`super` 或 `metadata`，不需要 OpenABL、重新解锁或降级固件。 |

[Armada 官网支持列表](https://armadaos.dev/devices/supported-devices/) 不包含小米 10S；本次用的是 [thyme 社区移植](https://github.com/code002-2/Armadaos)，不是官方掌机的 SD 卡安装路径。旧[本地刷写方案](armada-thyme-flash-plan.zh-CN.md)记录了早期假设，不代表这台机器最终验证过的操作。**不要运行随包 `flash.sh` 来排查黑屏**：脚本会擦双槽 DTBO、写双槽 boot 并擦共享 `userdata`。

## 2. 启动失败：已经解决的部分

- **原厂 Android DTBO 与主线设备树不兼容，有实机直接证据。** 在 A 槽临时启动诊断镜像时，主机上的 `fastboot boot` 返回 `OKAY`，但 ABL 的日志显示内核解压完成后出现 `ApplyOverlay: ufdt apply overlay failed`、`Error: Dtb overlay failed`，随后 ABL 仍在处理 fastboot 命令。因此这一次确实没有进入 Linux。TWRP 选用的 Android DTBO 是第 5 项，板号 `0x2d`；离线应用到 Armada DTB 也失败，overlay 要求 154 个符号，主线 DTB 没有 `__symbols__`。板号和 SoC ID 本身匹配。
- **单槽对照有不同结果。** 先备份并核验 DTBO，仅临时清除 B 槽 DTBO，同一个 RAM 探针即被 ABL 匹配到正确的 thyme DTB，并走到退出 UEFI。之后的日志记录到无按键请求进入 recovery，符合探针 PID 1 的延时重启行为；随后的 `BootLinux Fail` 属于 **B 槽 Android recovery 缺原厂 DTBO**，不是前一个探针的 overlay 错误。对照结束时曾恢复并校验 B 槽 DTBO；正式安装时才再次清除。日志见 [A 槽失败](../flashable/thyme-recovery-backup/after-UEFILOG1.txt)、[B 槽交接](../flashable/thyme-recovery-backup/control-UEFILOG2.txt)、[随后 recovery 回落](../flashable/thyme-recovery-backup/control-UEFILOG1.txt)。
- **发布镜像还有一处独立的打包问题。** `flashable/boot_b.img` 是 header v1、2048 字节页，包含正确的 gzip 内核和追加 DTB；但内核本身已有约 19.4 MB 的内置 initramfs，boot 镜像又附加了约 41.2 MB 的外置 dracut。解包分析发现：内置 `/lib` 是非空目录，外置 dracut 期望 `/lib -> usr/lib`，外置 systemd 的 ELF 加载器路径可能因此断掉。这是**从二进制和解包规则预测的失败路径**，没有抓到本机原发布版 PID 1 的 `ENOENT`，不要写成已证实的唯一死因。
- **实际成功的安装组合。** 修正版保留发布版内核，只用内置 initramfs，保留 `clk_ignore_unused pd_ignore_unused`，把 boot 参数和 DT 中的根目标统一为实际 ext4 UUID，避免 DT 中旧的 `/dev/sda38`。原始 rootfs 的 fstab 用 `PARTLABEL=userdata`；不要把文档所说的“UUID 绑定”误当成原始镜像已验证的机制。预先解码校验 `rootfs.simg`，得到 14,830,223,360 字节，SHA-256 为 `7de698c4edb9623853778e53e484e37e9cd4d1b0949d48332a76701c17afa9c8`。实际 sparse 刷写 17/17 块成功，[安装日志](../flashable/thyme-recovery-backup/install.log)。之后先观测到根文件系统服务创建的 `armada` USB 设备，再通过 SSH 验证内核和用户态。
- 早前曾测试 verbose、关闭面板、极简 DT、ACM、v3/raw Image 等；黑屏、无 ACM 或空 pstore 都不能单独证明未进内核。TWRP 可读 `logfs` 的轮转 UEFI 日志，比根据 logo 或 fastboot 返回时间猜测更可靠。无需先拆机接串口。

## 3. Mac 的管理通道

初装 Armada 使用 RNDIS：Mac 能枚举 USB 产品 `armada`，却没有对应网卡。后来通过 A 槽 TWRP **只修改了已安装根文件系统中的 USB gadget 脚本**，改用内核已支持的 ECM，没有再次格式化。原脚本见 [armada-usbgadget.rndis](../flashable/thyme-recovery-backup/armada-usbgadget.rndis)，设备上也有 `/usr/libexec/armada-usbgadget.rndis-original`。

- **当前在 TWRP：用 `adb devices -l` / `adb shell`。** TWRP 自带持久化 `/data` 挂载并不代表在运行 Armada。
- **运行 Armada 时：用 USB SSH，不用 ADB。** 本次 Mac 网卡是 `en13`，手机地址为 `fe80::54:48ff:fe59:4d01%en13`，SSH 用户 `armada`；用户名和地址用 `ssh -6 -l armada 'fe80::54:48ff:fe59:4d01%en13'` 分开传入。重新连接后先用 `networksetup -listallhardwareports` 确认网卡名；必要时替换 `%en13`。不需要改 Wi-Fi 路由。连接前应核对 TWRP 中 `/data/etc/ssh/ssh_host_ed25519_key.pub` 对应的主机指纹。
- 历史诊断用的 `$PD`、`$MACDIAG`、`$SOCK`、`rssh`、`ramrun` 是旧会话的环境变量和函数，**新对话不要假设存在**。项目内证据优先，`/tmp` 和 Docker 容器仅作构建缓存。

## 4. 显示实测：哪些结果可靠

**面板识别。** TWRP 和 bootloader 报告 `mdss_dsi_j2s_mp_42_02_0a_dsc_cmd`，1080×2340，DSI 命令模式，支持 60/90 Hz；正常参考为约 59.8 Hz。另一个字段 `androidboot.oled_panel_id=0B` 不能直接代替实际选择的面板节点。原始 Armada 绑定的是 `panel-j2s-mp-42-02-0b-dsc`。0A、0B 的原厂表都在本机 DTBO 的第 5 项中；应比较 **J2S MP** 同名变体，不要误取 J1U、J2 或其他同厂节点。

**用户看到的现象。** 历次出现过全黑、整屏绿、四列色带短暂可见后混色、顶部少量图案和中间一条线后迅速黑屏。应保留这些正向观察；但短暂画面未与某一启动阶段一一对时。明确对时的受控翻页和色条实验中，用户报告全黑。不能把“曾出光”写成“已正常显示”，也不能据此断言屏幕损坏。

| 实验 | 结果及边界 |
|---|---|
| 原 B 槽，0B 驱动 | SDDM、Gamescope 启动，选中 DSI-1 和 Adreno 650，输出 1080×2340 @ 90 Hz。整屏绿时 SSH 采样的 KMS 帧并非绿色（4096 个缩采样像素中仅 1 个明显偏绿）。改用去掉 blank 的文字控制台仍黑。Steam 的确另有首次更新联网错误，但不能解释独立色条也不可见。 |
| 0A 面板、60 Hz 临时内核 | 源码固定在 [fef638ad](https://github.com/yuweiyuan8/linux-xiaomi-thyme-mainline/tree/fef638ad12716e441faf72be1b6c5de4214b8633)。使用运行内核配置和原内置 initramfs；加入独立 0A 驱动，按原厂 60 Hz 表核对 59 条 DCS 写入、100 ms 退出休眠延时。DSC 为每色 10 位、压缩后 8 bpp、切片 540×12、每包两片；原 0B 路径用 1080 宽切片。新镜像实机已确认绑定 0A、60 Hz，单改这些仍不能稳定显示。注意：逐条核对了指令内容，不等于逐项复现原厂 DMA 分组。 |
| 混合器 / DSC 拓扑 | 第一个 0A 版本实际分配两个 540 宽混合器；原厂 DT 为 `1 1 1`。另编仅变更该测试机拓扑的版本，实测一个 1080 宽混合器，仍未获得稳定画面。所有面板测试使用 `fastboot boot`，没有覆盖 B 槽。 |
| 图像是否只是写在内存里 | 停掉占用 DRM master 的 `armada-splash-early.service`，确认 fbcon FB 97 正在扫描、blank=0，再做直接 DRM page flip。用户观察窗口内 128/128 次翻页完成。另两组硬件 CRC 测量中，灰条换边后混合器 CRC 从 `513f8d5d` 变为 `fd1d98a4`，编码器端从 `ecf18c88` 变为 `a87fc4d4`，各自有稳定样本。**已证实不同画面到达 SoC 显示接口测点，不等于面板已正确解码。** [翻页日志](../flashable/thyme-recovery-backup/panel-0a-60hz/flip-baseline.log) · [CRC](../flashable/thyme-recovery-backup/panel-0a-60hz/flip-crc.log) |
| DSI PLL / GPIO | 多版内核都出现 `DSI PLL(0) lock failed`；上游参考启动日志也有。测试中像素/字节时钟约 113.67/85.25 MHz，与 682 MHz 链路设置一致。原厂 60/90 Hz 的刷新选择 GPIO 50 均设高，本机主线实读也为高。均不能单独判定为根因；未调高供电电压。 |

## 5. 面板自己的回读：当前最有区分度的证据

不要把 Linux `actual_brightness` 当作实测亮度。下表 `0x0A`、`0x52` 是发给面板的 DCS 读请求；TWRP 使用确认过协议的 `mipi_reg` 读模式，Armada 使用临时驱动读接口。

| 实机状态 | DCS 电源状态 `0x0A` | DCS 亮度 `0x52` | 观察 |
|---|---:|---:|---|
| TWRP 自动熄屏 | `0x9C` | `0x0000` | 用户报告黑屏；日志记录亮度从 300 降到 5，再到 0。此态不能当成亮屏对照。 |
| TWRP 短按唤醒 | `0x9C` | `0x012C`（300） | 用户确认看到 TWRP 页面。请求亮度 300，sysfs `actual_brightness` 仍为 0；面板回读与请求一致。DCS 像素格式 `0x0C` 读回 `0x07`。 |
| Armada，0A 单混合器，显示初始化后 | `0x0C` | `0x0000` | 主线软件请求值 536、1024、1535 变化，软件 `actual_brightness` 跟着变，但面板回读不变。补上原厂亮度阈值 246 对应的高/低 VI 指令后，128、536、1024、1535 四档仍均为零。 |
| Armada，分阶段临时探针 | `0x11` 退出休眠后等 100 ms：`0x08`；`0x29` 开屏后：`0x0C`；PPS 之后：`0x0C`；启用压缩并等待后：`0x0C` | 初始化结束仍为 `0x0000` | 两次独立 RAM 启动，原开屏指令和延时保持一致。开屏位确实改变；没有观察到 PPS 或压缩步骤把开屏位清掉。这不是 DSC 解码正确的证明。 |

正常亮屏的 `0x9C` 和 Armada 的 `0x0C` 相差 `0x90`，包括标准 DCS 的退出休眠状态位 `0x10`。**可以断言：面板能回答命令，但两套系统没有把它带到相同状态；不能断言：已锁定唯一坏指令，或只要再写一次 `0x11` 就能修好。**

失败探针也值得保留：在硬件复位后立即读 `0x0A` 会返回 `-110`，随后第一条 `0xF0` 初始化写入也超时；前四个无此早读的启动未记录同样错误。移除早读、只在 `0x11` 等待结束后取样则成功。**不要把复位后立即读取引入的现象当作原始故障。**

证据：[TWRP 熄屏](../flashable/thyme-recovery-backup/panel-0a-60hz/twrp-before-wake.log) · [TWRP 唤醒](../flashable/thyme-recovery-backup/panel-0a-60hz/twrp-after-wake.log) · [Armada 亮度阶梯](../flashable/thyme-recovery-backup/panel-0a-60hz/dbv-series.log) · [补 VI 后](../flashable/thyme-recovery-backup/panel-0a-60hz/vi-dbvs.log) · [退出休眠后](../flashable/thyme-recovery-backup/panel-0a-60hz/postwake.log) · [开屏及压缩后](../flashable/thyme-recovery-backup/panel-0a-60hz/postdisplay.log)。

## 6. v1–v6 的历史排查（下列旧假设已由页首 v7/v8 结果更新，不作为下一步指令）

1. **继承点亮 vs 冷初始化：已确认 TWRP 靠继承，bootloader 序列已提取（2026-12-02）。** 原厂内核日志有 `cont_splash enabled in 1 of 1 display(s)`（[TWRP 交接日志](../flashable/thyme-recovery-backup/panel-0a-60hz/twrp-handoff.log)），即 TWRP 也未冷初始化此屏，`0x9C` 是 bootloader 遗留状态。已从 `xbl.img` 逆向出 bootloader 实际使用的面板配置（`J2 MP 42_02_0B POST`，1080×12 DSC + **28 条初始化命令**），与厂商内核 0A/0B 表都大面积不重叠——**有实机点亮证据的序列从未被主线试过**。完整分析与序列见 [xbl-panel/](../flashable/thyme-recovery-backup/xbl-panel/)。下一轮 RAM test：DSC 1080×12 + bootloader 初始化表，其余不变。
2. ~~比较供应商驱动的实际发包~~ **已完成，假设证伪（2026-12-02）。** 厂商 `dsi_ctrl.c` 确实把 `last_command=0` 的连续记录累积成一次命令 DMA（仅末条置 BIT(7)），主线逐条独立发送；0A 表有 7 个多记录组。已实现 `MIPI_DSI_MSG_CHAIN` 补丁 + 分组命令表并 RAM 上机（`boot_thyme_0a60_grouped_ramtest.img`）：链式传输被控制器接受（无 DMA 超时），但面板 `0x0A` 仍 `0x0C`、`0x52` 仍 `0x0000`、屏幕仍黑，与逐条发送完全一致。**命令分组不是根因，此方向关闭。** 全过程与日志见 [dsi-grouping/](../flashable/thyme-recovery-backup/dsi-grouping/)。**另：RAM test 前必须 `fastboot set_active b`**——活动槽为 A 时 ABL 会套 `dtbo_a` overlay，直接失败回 fastboot，内核不会运行。
3. **保持其他变量不变。** 沿用 0A、60 Hz、单混合器、同一根分区和 ECM。一次只测一项；先比 `0x0A` 能否到达 TWRP 的 `0x9C`、`0x52` 是否能随已知亮度变化，再让用户看独立色条。不要仅凭 `connected`、`On`、主机 `OKAY` 或任一寄存器就宣布点亮。不要使用未验证的寄存器写入、调高电压、刷 ABL 或同时改多个条件。
4. **通过标准。** 用户能持续看清文字、正确颜色与移动图案；USB SSH 仍通；至少再完成一次临时启动验证，才讨论持久化 B 槽。Steam 联网、桌面及外设验收在此之后。未获新的明确授权，不写测试内核到 B 槽，不动 A 槽恢复组合，不清数据。

## 7. 产物与恢复材料

以下 SHA-256 用于识别镜像，不代表显示验收通过。`RAM test` 均不应当作最终刷机包。

| 文件 | 用途 | SHA-256 |
|---|---|---|
| `flashable/boot_thyme_builtin.img` | B 槽持久安装版；已验证能进用户态，原 0B 驱动 | `a0f97105e83b87a23996b56c273b08a69891d0ea18b2f1482c7e407f2661f929` |
| `flashable/boot_thyme_0a60_ramtest.img` | 0A、60 Hz 初版 RAM test | `a78292eb296eccd3a76a9edc21432b692cc88495d1e01c8a447bf3da5deef445` |
| `flashable/boot_thyme_0a60_single_ramtest.img` | 0A、60 Hz、单混合器 RAM 对照基线 | `d3e9ac08ba87ccaeb3959a4f633c75b55bbf1956dbd3dcc5b47abaf51f079e6a` |
| `flashable/thyme-recovery-backup/original-boot_b.img` | 安装前实机 B 槽 boot 备份 | `6b6bb68f30faaa43b0972c8e8fa5606045c6979f001d5f637a73e4a213c2a920` |
| `flashable/thyme-recovery-backup/dtbo_a.img` | 安装前实机 DTBO；备份时与 B 槽哈希相同 | `a0f550a32c15b95a6ba0bbe141976bad905d23fc74367e3e3ff0f41bc90c6d3a` |
| `flashable/boot_thyme_0a60_grouped_ramtest.img` | DSI 命令分组 RAM test（已上机，阴性：分组非根因） | `928b551d6b7996dac68714870590d42396f0b6a9de54cd06bc9e9854cf81c9b4` |
| `flashable/boot_thyme_0b_boottbl_ramtest.img` | XBL bootloader 28 条初始化表 + DSC 1080×12 RAM test（已上机，阴性：仍 0x0C/0x0000） | `ac9427ec232204ff4cc248fcb309be98b1df6f212199068d36e9c5d8e4d8e4c3` |
| `flashable/boot_thyme_inherit_ramtest.img` | 继承 v1：prepare/unprepare 全空（已上机：开机噪点一闪，TE 卡死） | `9ddc0dfe802eeec55b9df7027a49dfda5497463cc7c4f3dec4473847f66cebf1` |
| `flashable/boot_thyme_inherit2_ramtest.img` | 继承 v2（已上机：同 v1，排除 unprepare 因素） | `ce6ec11dd954d1380659678dcb4e486cd465fc671064c6720f8be334bd95cd47` |
| `flashable/boot_thyme_inherit3_ramtest.img` | 继承 v3 + 探针期采样（已上机：modeset 前链路未激活无法采样） | `1dc9c0b3cc5af82f43031720144164d2c3920568fa5a6905333beb28cb02964d` |
| `flashable/boot_thyme_inherit4_pps_ramtest.img` | 继承 v4 + PPS 1080×12（已上机：噪点一闪，TE 卡死） | `7ba453fd2cf34a155bd116ac6da377186902d7431e7a5f58331a1a9f492f591f` |
| `flashable/boot_thyme_inherit5_pps540_ramtest.img` | 继承 v5 + PPS 540×12×2（被 single-mixer 补丁污染，见 v6） | `974d262d39160e0886c8e46c21c94c0c5933c45846c71a1dbf23c11c03aec49c` |
| `flashable/boot_thyme_inherit6_stockenc_ramtest.img` | v6：接管时仍主动断言面板复位，不能据此判断 fastboot 是否支持继承 | `c2fbb8e48f66b03be2e5f7f24a6644f418edfef25e7e265dd3053f1b6a3554bb` |
| `flashable/boot_thyme_inherit9_no_decoder_write_ramtest.img` | v9：保留固件解码器状态，一次 RAM 启动下完整色条验收通过 | `9bc36688e432be53a0cb786ea3802d5904d2c311fb7cc85eb90504dd955f2b17` |

[诊断目录](../flashable/thyme-recovery-backup/panel-0a-60hz/)保留了面板驱动、0A 开屏指令、DTB、拓扑试验源码和各轮日志。[dsi-grouping/](../flashable/thyme-recovery-backup/dsi-grouping/)是 §6 第 2 条的落实：分组机制对比、0A 表 7 个命令组解析、`MIPI_DSI_MSG_CHAIN` 补丁（已上机，阴性）。[xbl-panel/](../flashable/thyme-recovery-backup/xbl-panel/)是 XBL bootloader 面板配置的逆向与第三轮实验（已上机，阴性）。`pack-probe.py` 是在临时构建目录上下文中使用的打包器，不是独立的一键重建脚本。旧缓存路径 `/tmp/thyme-panel-0a-4TZfrX` 可能仍有 `running.config`、容器名和 `wake-stages/`；`/tmp/thyme-loader-7mxkcA` 可能仍有拆出的 `overlay-5.dtbo`。缓存丢失时，以项目内已校验镜像、原 DTBO 和固定源码提交为准。

**验收边界：** 本机已通过断开电脑后的普通重启；尚未验收完全关机后的冷启动或休眠唤醒。
