# DSI 命令分组实验（交接文档 §6 第 2 条）

日期：2026-12-02。状态：**已上机，假设证伪（2026-12-02 晚）**。

## 上机结果（阴性）

RAM 启动 `boot_thyme_0a60_grouped_ramtest.img`（活动槽须为 B；A 槽会被 `dtbo_a` overlay 失败挡在 ABL，见下）。
内核正常进用户态，SSH 可读仪表：

| 测量 | 分组前（postdisplay 基线） | 分组后 | 变化 |
|---|---|---|---|
| `thyme-wake` 各阶段 `power`（DCS 0x0A） | `0c` | `0c` | 无 |
| `panel_status` dbv（DCS 0x52），请求 1535 | `0000` | `0000` | 无 |
| DSI/DMA 错误 | 无 | 无（链式发送未触发超时，说明分组传输本身被控制器接受） | — |
| 屏幕 | 黑 | 黑（用户确认） | 无 |

**结论：命令分组不是根因。** 7 组命令按厂商方式合并突发发送后，面板状态与逐条发送完全一致。
分组路径已被排除，不再复查。

## A 槽 RAM 启动陷阱（本次实锤）

活动槽为 A 时，`fastboot boot` 会被 ABL 套上 `dtbo_a`（原厂 Android DTBO）overlay 到主线 DTB，
`ApplyOverlay: ufdt apply overlay failed` → `Error: Dtb overlay failed` → 秒回 fastboot，
**内核根本没运行**（logfs UEFI 日志实锤，与交接文档 §2 记录一致）。
**RAM test 前必须 `fastboot set_active b`**（dtbo_b 已擦除，无 overlay），测完按需设回。

## 对下一步的推论

TWRP 的 `cont_splash enabled` 意味着 **TWRP 也没有冷初始化过这块屏**——`0x9C` 状态是 bootloader（XBL/ABL）
点亮后遗留的。也就是说本机上**唯一被验证过的点亮序列在 bootloader 里**，厂商内核的冷初始化路径
（乃至其 on-command 表）在本机可能从未真正执行过。§6 第 1 条（区分继承点亮 vs 冷初始化）因此升级为
主线方向：应转去分析 XBL/ABL 显示驱动对这块面板的实际初始化序列。

镜像：`flashable/boot_thyme_0a60_grouped_ramtest.img`，39,653,376 B，
SHA-256 `928b551d6b7996dac68714870590d42396f0b6a9de54cd06bc9e9854cf81c9b4`。
构建：容器 `thyme-0a-build-thyme-panel-0a-4tzfrx` 内 `/src`（= fef638ad + 单混合器 dpu_encoder + 仪表版面板驱动）+ 本目录两个补丁；
`make O=/out LOCALVERSION=+ Image`（**必须带 `LOCALVERSION=+`**，否则 release 缺 `+`，与 rootfs 模块目录 vermagic 不匹配）；
`pack-probe.py` 全部断言通过（base 镜像哈希、几何、内置 initramfs、config、cmdline UUID、DTB board-id/compatible）。
仪表保留：`thyme_observe` 分阶段回读 + `panel_status` sysfs（`after-display-on` 观测点移到分组表末尾）。

## 机制结论（源码级，已核实）

**厂商 4.19（LineageOS sm8250 `lineage-24.0`，`techpack/display/msm/dsi/`）：**

1. `dsi_panel_create_cmd_packets()`：DT 表每条记录第 2 字节 = `last_command`，为 1 时置 `msg.flags |= MIPI_DSI_MSG_LASTCOMMAND`（`dsi_panel.c:2387,616`）。
2. `dsi_message_tx()`（`dsi_ctrl.c:1510-1535`）embedded/FETCH_MEMORY 路径：把每条记录的 MSM 包头+payload **追加**到同一命令缓冲（`cmd_len += length`）；只有带 LASTCOMMAND 的记录才定长并触发一次 DMA kickoff。非末尾记录的包头字节 3 **不设** BIT(7)；末尾记录 `buffer[3] |= BIT(7)`。
3. `dsi_kickoff_msg_tx()`（`dsi_ctrl.c:1346`）：LASTCOMMAND → `DSI_CTRL_CMD_LAST_COMMAND` 硬件标志。

**主线 7.2（yuweiyuan8/linux-xiaomi-thyme-mainline @ fef638ad）：**

1. `dsi_cmds2buf_tx()` = `dsi_cmd_dma_add()` + `dsi_cmd_dma_tx()`：每条消息在 `tx_buf` 偏移 0 处写单个包，`data[3] = BIT(7)` **无条件**置位，立即 kick DMA 并等完成中断。无任何跨消息累积。
2. `drm_mipi_dsi.h` 只有 `MIPI_DSI_MSG_REQ_ACK`(BIT0) / `MIPI_DSI_MSG_USE_LPM`(BIT1)；BIT(3) 空闲（下游恰好用它做 LASTCOMMAND，语义相反）。

## 本机 0A 面板 60 Hz on-command 表的分组（从 overlay-5.dtbo 程序化解析）

59 条记录，**7 个多记录组**（组 = 连续 `last_command=0` + 一条 `last_command=1`，一次 DMA 发完）：

| 组 | 记录 | 内容 |
|---|---|---|
| 1 | 7-9 | `6f 01` · `c0 33` · `b2 58 00 08 08` |
| 2 | 10-12 | `6f 01` · `ca 30` · `b5 80` |
| 3 | 13-14 | `6f 01` · `c6 13` |
| 4 | 16-17 | `6f 01` · `d2 00 12 61 25 43 07` |
| 5 | 20-23 | `6f 01` · `b3 13` · `6f 01` · `b4 13` |
| 6 | 31-34 | `6f 0d` · `f3 ab` · `6f 05` · `fd 00 da` |
| 7 | 36-37 | `6f 0a` · `fc 02` |

模式：全是 `0x6f <offset>` 选择子寄存器 + 紧跟的目标寄存器写入。若 DDIC 在两次独立 LP 传输之间使 0x6f 选择失效，后续写入会落到错误偏移或被丢弃。

旁证：`0x11`（退出休眠，记录 55）和 `0x29`（开屏，记录 56）在厂商表里就是**单条组**——与主线逐条发送行为一致。这正解释了实测：`0x0A` 在 `0x11`/`0x29` 后有变化（`0x08`→`0x0C`），而分组内的电源/寄存器配置未生效，亮度 `0x52` 始终为 0。

**边界**：这是可验证的收发路径差异 + 合理的失效机理，不是已抓波形的根因证明。组内 LP 传输在硬件上是否真正消除包间 LP-EoT，取决于控制器对 embedded 模式包头的处理，实验本身即验证。

## 文件

| 文件 | 用途 |
|---|---|
| `dsi-host-cmd-chain.patch` | 主线 `dsi_host.c` + `drm_mipi_dsi.h`：新增 `MIPI_DSI_MSG_CHAIN`(BIT3)；CHAIN 消息只入缓冲不 kick，末条置 BIT(7) 一次发完。已对 fef638ad 原始源码 `git apply --check` 通过 |
| `panel-j2s-0a-grouped.patch` | 面板驱动：新增 `j2s_send_group()`，on.inc 换为分组版。对 `../panel-0a-60hz/panel-j2s-0a.c` `git apply --check` 通过 |
| `thyme-0a-60hz-on-grouped.inc` | 分组版 on 命令表，由 overlay-5.dtbo 程序化生成（非手工转写） |

## 已知限制（RAM test 可接受）

- 若链中某条 `dsi_cmd_dma_add()` 失败，`cmd_chain_len` 残留非零，下一条消息会追加在旧偏移。RAM test 出错即重启，不处理。
- 仅改了 cmd DMA 路径；FIFO_STORE / read 路径不受影响（read 的 max-pkt-size 消息无 CHAIN，立即触发，行为不变）。

## 上机验证步骤（需用户在场看屏）

1. 构建：内核树应用两个补丁 + 拷贝 grouped inc 到面板驱动目录，`KERNEL_SRC=<tree> kernel-thyme/build.sh`（或沿用 /tmp 缓存的 Docker 构建流程）。
2. `fastboot boot` RAM 启动新镜像（**不写 B 槽**），其余变量保持：0A、60 Hz、单混合器、同 rootfs、ECM。
3. 验收顺序（交接文档 §6.3）：
   - DCS `0x0A` 是否到达 TWRP 的 `0x9C`（此前 Armada 为 `0x0C`）；
   - `0x52` 是否随亮度请求变化（此前恒 `0x0000`）；
   - 用户看独立色条/文字。
4. 任一不满足即回退分析，不连续试多个改动。
