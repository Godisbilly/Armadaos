# XBL bootloader 面板初始化序列分析（2026-12-02）

**v7/v8 勘误：** 本机固件明确打印 `J2S MP 42 02 0a amoled dsc cmd`，见 [UEFI 日志](logfs-grouped.txt#L452-L458)。XBL 压缩固件卷中存在[对应的 J2S 0A 描述符](Panel_J2S_MP_42_02_0a_amoled_dsc_cmd.xml)：切片 540×12，初始化表使用 `0x93`，地址窗口为全屏。下述 0B POST 实验用的是另一个面板的表，不能代表本机正常启动序列。

v7 的 [reset 修正](v7-reset-asis.patch)让 RAM 启动时的屏端回读恢复到 `9c/05ff`，不支持「必须持久化到 B 槽」的旧推论。v8 在此基线上只改变编码器拓扑，实测一个全宽混合器，96 次翻页全部完成，但色条仍只有局部响应。见 [v8 日志](v8-runtime.log)。[60 Hz 预期 PPS](j2s-0a-60hz-expected.pps) 是厂商与主线算法各自离线生成并逐字节比对的结果，不是总线抓包。

**v9：保留屏端解码器后首次显示正确图案。** 与 v8 相比，[诊断补丁](v9-preserve-decoder.patch)删除 `prepare()` 中的 PPS 和压缩启用传输，保留 28 ms 等待，并标记启动读回时间。在启动后 96.70–116.13 秒的观察窗口，用户确认完整的红蓝画面和移动灰条；[96/96 次翻页完成](v9-runtime.log)，屏端亮度为 `0x05ff`。此次探针在接管完成前读到 `-22`，不是面板掉电的证据。两条传输尚未分别对照。

以下保留 v1–v6 实验历史；其中对 XBL 选择、fastboot 和下一轮刷写的推断已由上述实测更新。

缘起：DSI 命令分组假设证伪后（见 `../dsi-grouping/README.md`），推论指向
"TWRP/厂商内核都靠 continuous splash 继承 bootloader 点亮的屏，唯一被验证过的
点亮序列在 XBL 里"。本文档是对 XBL 的逆向结果。

## 来源与选择依据

- 来源：`dl/rom/images/xbl.img`（xiaomi.eu V816.0.4.0，本机当前 bootloader）。
- XBL 内含 15 份面板 XML 描述符；**没有任何 "J2S" 条目**。与 1080×2340 CMD 模式
  匹配的只有 `J2 MP 42_02_0B POST AMOLED`（0B POST，30bpp DSC）。
- 本机 UEFI 日志（`logfs-grouped.txt`）：`androidboot.oled_panel_id=0B`、
  `J2 DSI panel id:0x40`。**[INFERENCE]** bootloader 用 J2 MP 0B POST 配置点亮本机屏；
  面板 ID 0x40 → 该配置的映射在编译进 XBL 的检测代码里，未逐一核对。
- 完整 XML：`xbl-panel-j2mp-0b-post-full.xml`（从 xbl.img 0x3516ca 提取）。

## bootloader 配置 vs 主线现状

| 项 | XBL bootloader（已验证能点亮） | 主线 0A 驱动（黑） | 主线 0B 驱动（黑） |
|---|---|---|---|
| 时序 | hfp16/hbp8/hpw8，vfp600/vbp560/vpw32，60 Hz | 相同 ✅ | 相同 ✅ |
| 位时钟 | 682 MHz | ~682 MHz ✅ | 同 ✅ |
| DSC 切片 | **1080×12**（整宽单切片），profile 8，scr 0，v1.1 | 540×12 每包两片 | 1080 宽 ✅ |
| 初始化命令 | **28 条（见下）** | 厂商内核 0A 表 59 条 | 厂商内核 0B 表 70 条 |
| 复位 | `0 2000 2000 10000 0`（µs 级） | 1/1/10 ms | 类似 |
| 其他 | LP11 init、auto-refresh、TE check、背光 11-bit DCS | — | — |

**关键事实：bootloader 的 28 条命令与厂商内核 0A 表（59 条）、0B 表（70 条）都大面积不重叠**
（16 条代表性命令逐一比对：C0 66 F3 C1、B5 2B 0A 32、D2 00 22 33、CE…、C3…、FD 01、FD 41、
FF AA 55 A5 81、3B 00 18 00 18 等核心命令在内核表中均不存在）。
也就是说主线此前试的是"厂商内核冷启动表"（本机可能从未执行过），
而**真正有实机点亮证据的 bootloader 表从未被试过**。

## bootloader 初始化序列（原样记录，`39`=DCS 长写，`05`=DCS 短写，`FF`=延时 ms）

```
39 3B 00 18 00 18
39 03 01
39 90 01
39 91 89 28 00 0C C2 00 03 1C 01 7E 00 0F 08 BB 04 3D 10 F0
05 2C
39 F0 55 AA 52 08 00        ; page 0
39 C0 66 F3 C1
39 6F 06
39 B5 2B 0A 32
39 6F 0B
39 B5 33 23 2B
39 F0 55 AA 52 08 01        ; page 1
39 6F 01
39 D2 00 22 33
39 CE 00 00 01 00 04
39 C3 95 01 92 D0 22 02 00
39 53 20
05 35                       ; TEON
39 2A 00 00 04 37           ; 列地址 0..1079
39 2B 00 00 09 23           ; 页地址 0..2339
39 FF AA 55 A5 81
39 6F 0F
39 FD 01
39 6F 10
39 FD 41
39 2F 01
05 11                       ; 退出休眠
FF 78                       ; 延时 120 ms
05 29                       ; 开屏
FF 14                       ; 延时 20 ms
```

终止序列：`05 28 / FF 0A / 05 10 / FF 78`。

注意点：开屏前就有 `05 2C`（write_memory_start）和 `2A/2B` 地址窗；
`0x91` 17 字节命令疑似面板侧 DSC/时序配置（bootloader 用 profile 8 由控制器生成 PPS，
机制与主线 `mipi_dsi_picture_parameter_set` 不同，主线仍需按 1080×12 配置发 PPS）。

## 下一轮 RAM test 建议（单变量）

新面板驱动变体 **0b-bootloader**：
- DSC 用 1080×12（即原 0B 驱动的 DSC 配置，树内现成）；
- **唯一变量 = 初始化表换成本 bootloader 序列**（相对最初 0B 尝试）；
- 时序/单混合器/ECM/回读仪表全部不动；
- 验收顺序不变：`0x0A` 是否到 `0x9C` → `0x52` 是否跟随亮度 → 用户看色条。

## 其他产物

- `logfs-grouped.img/.txt`：本次分组实验前后的 UEFI 日志，内含 A 槽 `fastboot boot`
  被 `dtbo_a` overlay 拒绝的实锤（`ApplyOverlay: ufdt apply overlay failed`）。

## 继承模式实验系列（2026-12-02 深夜，四轮）

| 版本 | 配置 | 结果 |
|---|---|---|
| v1 inherit | prepare/unprepare 全空 | 开机噪点一闪而过；之后 fb0 blank=4；面板读 -110 |
| v2 inherit2 | unprepare 也置空 | 开机噪点一闪而过（排除 unprepare 杀面板）；写 fb 无显示 |
| v3 inherit3 | +探针期采样 | modeset 前读全部失败（-22，链路未激活）；prepare 时 -110 |
| v4 inherit4 | +发 PPS（1080×12）+ 压缩模式 | 噪点（顶部+底部）一闪而过 |
| v5 inherit5 | PPS 改 540×12×2（=TWRP 流配置） | 噪点，亮的时间稍长，仍消失 |

**关键日志（v4/v5 均有）**：modeset 后 ~6 秒流正常，随后
`vblank wait timed out` + `dpu_encoder wait_for_idle failed` + `frame done timeout`
每 1.2s 重复 —— cmd 模式 frame done 依赖面板 TE，面板解不出流 → 不发 TE → 编码器卡死。

**结论链**：
1. 面板初始化不是根因（继承态下面板活着，TWRP 证明；三张初始化表都无效）。
2. PPS/DSC 参数不匹配不是根因（发与不发、1080 与 540 都一样噪点）。
3. 噪音 = 面板收到流但无法解码；~8s 后编码器因无 TE 卡死 → 黑屏。
4. 历史线索：最初 Armada 0B 版（stock 双混合器 dpu_encoder + 重初始化）曾显示**整屏绿**——
   结构性画面（解码成功但像素格式不对），比后来的噪点更接近可用。
   当前所有测试内核都带 single-mixer dpu_encoder 补丁，该补丁可能破坏了流。

**下一步候选（按优先级）**：
- A. 回退 dpu_encoder 到 stock（双混合器），继承+PPS，复现"整屏绿"再修像素格式。
- B. 对照 TWRP 厂商内核的 DSI 控制器/PHY 寄存器配置（通过 /dev/mem 或厂商调试接口），
     与主线逐项比对链路层差异。
- C. 查 mainline dpu cmd-mode 的 TE 捕获路径（te-dcs-command=1 意味着 TE 走 DSI 包而非 GPIO？）。

## v6 与 fastboot 路径盲区（2026-12-02 收尾）

v6（stock dpu_encoder + 继承 + PPS + 540×12×2，真正对齐 TWRP 流）：仍失败，
62 次 frame done/vblank 超时。注意 v5 曾被 single-mixer 补丁污染（540×12×2 恰好触发补丁条件），
v6 才是干净的 TWRP 流对照——依然失败。

**模式对照**：
| 启动方式 | 面板初始化 | TE/frame done | 结果 |
|---|---|---|---|
| fastboot boot（所有 RAM test） | 继承（不动面板） | **卡死**（无 TE） | 噪点一闪→黑 |
| fastboot boot | 重初始化（0A/0B/bootloader 表） | 健康（128 翻页成功） | 黑，0x0A=0x0C |
| 正常开机（安装的 0B 内核） | 重初始化（0B 表，90Hz） | 健康（0 超时） | 黑（历史上曾瞬时绿） |
| 正常开机（TWRP，厂商内核） | 继承（cont_splash） | 健康 | **正常显示** |

**推论**：fastboot 中转破坏了面板继承状态（ABL fastboot 界面用后，EBS 时显示被关），
导致继承模式在 RAM test 中必然失败（无 TE）。继承路径只能用**写 B 槽 + 正常开机**验证。
重初始化路径下 TE 健康但像素不上屏，0x0A 恒 0x0C（bit7+bit4 缺失，疑似"未在正常显示"状态位）。

**尚未排除的方向**：
1. 写 B 槽做正常开机的继承测试（需授权）——验证"直接启动 + 继承"是否复现 TWRP 效果。
2. TWRP 与主线 DSI 控制器/PHY 寄存器级对比（/dev/mem，不需看屏）。
3. 主线 dpu cmd-mode 像素通路：TE 健康但 GRAM 无数据，查 0x2C/地址窗口/像素包是否真发出
   （硬件 CRC 只到编码器出口，没到面板侧）。
4. 0x0A bit7/bit4 的确切含义（需面板 datasheet 或厂商驱动注释）。
