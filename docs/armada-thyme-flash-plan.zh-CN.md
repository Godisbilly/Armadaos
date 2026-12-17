# ArmadaOS 刷写方案 — Xiaomi Mi 10S (thyme)

> **此文是早期全量安装历史，不是当前手机的刷写步骤。** 已安装 Armada 的本机请使用[只写 B 槽的 v9 持久化方案](thyme-v9-persistent-game.zh-CN.md)。不要执行下文的双槽写入、`flash.sh` 或 `erase userdata`，否则会破坏现有系统和 A 槽恢复路径。

> 版本：2026-12-02
> 适用设备：Xiaomi Mi 10S（M2102J2SC，codename `thyme`，SM8250 / 骁龙 870）
> 本机硬件实测：见仓库根目录 `thyme_hardware_info.txt`
>
> 依据：
> - ArmadaOS 官网：<https://armadaos.dev/>
> - 社区 thyme 刷机文档：<https://github.com/code002-2/Armadaos/blob/main/docs/flashing-xiaomi-thyme.md>
> - 本仓库 `docs/flashing-xiaomi-thyme.md`（与上条一致）
> - 本仓库构建产物 `flashable/`（本次已逐项校验）

---

## 0. 结论摘要（TL;DR）

| 项 | 结论 |
|---|---|
| 目标 | 单系统：ArmadaOS 写入 Android `userdata`，Android 数据被擦除 |
| 引导 | **保留原厂小米 ABL**，从 Android 分区 `boot_a`/`boot_b` 启动 |
| 内核 | mainline `7.2.0-rc5-sm8250-modem+`（与 Android 的 4.19.157 无关） |
| boot 镜像几何 | header **v1**、pagesize **2048**、kernel/tags **0x10000000** |
| DTB | 追加在 gzip 内核流之后；原厂 ABL 按 `msm-id`/`board-id` 匹配 |
| 刷写 | `flash boot_a` + `flash boot_b` + `erase userdata` + `flash userdata rootfs.img` |
| 回退 | **只能用 fastboot 重刷**（本方案不使用 OpenABL，官网的“Boot mode: Android / Uninstall CFW”菜单不适用） |
| 本次校验 | boot 内核 = rootfs `/usr/lib/modules` 版本；SHA256 全匹配 |

---

## 1. 设备兼容性核对（本机实测）

| 检查项 | 要求 | 本机实测 | 结果 |
|---|---|---|---|
| 机型 / DT model | `thyme` | `Qualcomm Technologies, Inc. xiaomi thyme` | ✅ |
| SoC | SM8250 | SM8250（soc_id 356 = 0x164） | ✅ |
| SoC revision | 2.1 | 2.1（0x20001） | ✅ |
| DTB `qcom,msm-id` | `<0x164 0x20001>` | 0x164 / 0x20001 | ✅ |
| DTB `board-id` | `<0x2d 0>` | hw_plat 45 = 0x2d（THYME） | ✅ |
| boot 分区容量 | ≥ boot_b.img | 192 MiB（201,326,592 B） | ✅ |
| bootloader | 解锁 | `unlocked` / `verifiedbootstate=orange` | ✅ |
| 槽位 | A/B 双槽 | 2 slots，当前 `a` | ✅ |
| userdata | ext4 根分区 | 106.3 GiB（114,093,436,928 B） | ✅ |
| ABL | 原厂小米 ABL | Xiaomi 签名 ELF（证书 2024-06-05） | ✅ |

硬件摘要（详见 `thyme_hardware_info.txt`）：

- SoC：SM8250 / 骁龙 870，7nm（TSMC），soc_id 356，rev 2.1
- PMIC：PM8150 / PM8150B / PM8150L（model 65566）
- 内存：8 GB（LPDDR5）
- 存储：Kioxia THGJFCT0T44BAKLB 128 GB UFS（spec 0x0300）
- 屏幕：1080×2340 AMOLED（面板 `mdss_dsi_j2s_mp_42_02_0a_dsc_cmd`，EDID “xiaomi 42 02”，60/90 Hz，DSC）
- 触摸：内核态 FTS（`fts`，i2c 3-0049）；另有 Goodix `gt9889`
- 音频：WCD938x + 2× CS35L41
- 无线：QCA6390（ath11k + hci_qca）
- 基带：SDX55（MHI）
- 电池：4780 mAh 设计 / 4836 mAh 满充，43 循环，健康 Good

---

## 2. 方案选择：thyme 走 fastboot 内部存储

官网的通用流程是 **SD 卡启动 → Armada Installer → 内部存储**，并使用 **OpenABL** 的引导菜单（Boot mode、Uninstall CFW）。**该流程不适用于 thyme**：

- thyme 方案明确要求 **保留原厂小米 ABL**，不刷 OpenABL；
- 没有 OpenABL 菜单，因此官网的“切换 Android / 卸载 CFW”步骤不可用；
- 回退 Android 只能通过 fastboot 重刷分区（见 §9）。

thyme 的官方路径就是 `docs/flashing-xiaomi-thyme.md` 描述的单系统 fastboot 刷写。

---

## 3. 前置条件与风险

### 3.1 前置条件

- [ ] bootloader 已解锁（`fastboot getvar unlocked` → `yes`）；
- [ ] **不要刷入** `abl/abl_signed-*.elf`、OpenABL 或其他 ABL；
- [ ] macOS / Linux 安装 `fastboot`（本机已安装 Android platform-tools 37.0.0）；
- [ ] USB 数据线尽量**直连主机**，避开 USB Hub（本机实测经过 GenesysLogic Hub 时出现过半途 USB 中断）；
- [ ] 电量 ≥ 50%；
- [ ] 已备份数据（**userdata 会被擦除**）。

### 3.2 风险

| 风险 | 说明 | 缓解 |
|---|---|---|
| 数据丢失 | `erase userdata` + Armada rootfs 覆盖 | 刷前备份 |
| 刷错 ABL | 丢失引导 | 不要刷 `abl/*.elf`；本机已是原厂 ABL |
| dtbo 被擦 | 回退 Android 时可能黑屏/异常 | 回退时重刷 `dtbo.img` |
| 大文件写入中断 | rootfs.img 14.8 GB | 直连 USB、勿动线材 |
| 单系统 | 不支持与 Android 双启动（thyme 路径） | 接受或另备设备 |

---

## 4. 产物清单与校验（本次已逐项验证）

目录：`flashable/`

| 文件 | 大小 | SHA256（本次实测） |
|---|---|---|
| `boot_b.img` | 80,893,952 B | `d5acc31f686d1fd0a8ece36fb2100ac7e1eb3a71f85333a8b8e57c2883b1048b` |
| `rootfs.img` | 14,830,223,360 B | `7de698c4edb9623853778e53e484e37e9cd4d1b0949d48332a76701c17afa9c8` |
| `flash.sh` | — | `6d0c5d47a6176a6169df25e79791f0fa4cac7d9fc3da08b7727c7fd2be13939a` |

- `SHA256SUMS`：**全部匹配**（`shasum -a 256` 实测）。
- `rootfs.simg` 是 `rootfs.img` 的 Android sparse 版本（13.6 GB），`flash.sh` **不使用**它；除非明确需要 sparse 刷写，否则用 `rootfs.img`。
- `MANIFEST.txt`：`kernel: 7.2.0-rc5-sm8250-modem+`，bootimg 参数与实测一致。

---

## 5. 内核版本一致性（重点排错）

### 5.1 两个“内核版本”不要混淆

| 版本 | 值 | 是否与 Armada 相关 |
|---|---|---|
| Android 固件内核 | `4.19.157-perf-g92c089fc2d37` | **无关**，不要试图匹配 |
| Armada boot 镜像内核 | `7.2.0-rc5-sm8250-modem+` | 必须与 rootfs 模块目录一致 |
| rootfs 模块目录 | `/usr/lib/modules/7.2.0-rc5-sm8250-modem+` | 必须与 boot 内核一致 |

**本次实测：两者完全一致。** 本机 Android 的 4.19.157 与 Armada 的 7.2 是两套系统，不需要也不可能“统一”。

### 5.2 必须同一次构建配对

- `boot_b.img` 与 `rootfs.img` **必须来自同一次导出**（initramfs 与 rootfs 通过文件系统 UUID 绑定）。
- 混用不同构建会导致：黑屏、卡在启动、或 root 文件系统找不到。
- rootfs ext4 UUID（本次）：`6d0d26e0-0195-45b8-ae8c-8758ebf563d8`
- rootfs `fstab`：`PARTLABEL=userdata / ext4 defaults,x-systemd.growfs 0 1`

### 5.3 快速核对命令

```bash
# 1) boot 镜像内核版本（Android bootimg，header v1，kernel 从 2048 开始，gzip）
python3 - <<'EOF'
import struct,zlib,re
d=open("flashable/boot_b.img","rb").read()
ks=struct.unpack_from("<I",d,8)[0]; page=struct.unpack_from("<I",d,36)[0]
k=zlib.decompressobj(31).decompress(d[page:page+ks])
print(re.findall(rb"Linux version [^\x00]{0,80}",k)[:1])
EOF

# 2) rootfs 模块目录（Linux / macOS + e2fsprogs）
debugfs -R 'ls -l /usr/lib/modules' flashable/rootfs.img
# macOS: /opt/homebrew/opt/e2fsprogs/sbin/debugfs ...
```

期望输出均为 `7.2.0-rc5-sm8250-modem+`。

### 5.4 常见“内核版本不一致”来源

1. **混用构建**：boot 与 rootfs 来自不同 export → 重新导出同一次构建。
2. **在 Android/TWRP 的 4.19 内核下 chroot Armada rootfs** → 模块版本必然不匹配；Armada 必须用它自己的 7.2 内核启动。
3. **rootfs 被旧镜像覆盖**（例如重复刷写不同版本）→ 重新刷同构建的 rootfs.img。
4. **手动重打 boot 镜像**用错内核/参数 → 使用 `boot_b.img` 原文件，不要自行 repack。

---

## 6. 刷写前检查清单

```bash
cd flashable
shasum -a 256 -c SHA256SUMS          # 必须全部 OK
fastboot devices                     # 必须列出设备
fastboot getvar current-slot         # 记录槽位（a/b）
fastboot getvar unlocked             # yes
```

- [ ] `SHA256SUMS` 全部 OK
- [ ] 设备在 fastboot
- [ ] 原厂 ABL（未刷 OpenABL/其他 ABL）
- [ ] boot 内核 = rootfs modules = `7.2.0-rc5-sm8250-modem+`
- [ ] 已接受 userdata 被擦除
- [ ] USB 直连、线材稳定

---

## 7. 刷写步骤

### 7.1 推荐：使用随包 `flash.sh`

```bash
cd flashable
./flash.sh
```

`flash.sh` 实际执行的命令（与仓库一致）：

```bash
sha256sum -c SHA256SUMS
fastboot erase dtbo_a
fastboot erase dtbo_b
fastboot flash boot_a boot_b.img
fastboot flash boot_b boot_b.img
fastboot erase userdata
fastboot flash userdata rootfs.img
fastboot reboot
```

### 7.2 手动等价命令

```bash
cd flashable

# A/B 双槽都刷（槽位无关）
fastboot flash boot_a boot_b.img
fastboot flash boot_b boot_b.img

# 清空并写入 ext4 根文件系统（14.8 GB，耗时数分钟）
fastboot erase userdata
fastboot flash userdata rootfs.img

fastboot reboot
```

> `flash.sh` 额外执行 `erase dtbo_a` / `erase dtbo_b`；是否保留见 §8。

### 7.3 注意事项

- **不要** `fastboot flash boot`（只写当前槽）——必须 `boot_a` + `boot_b` 都写。
- **不要** 刷 `abl` / `xbl` / `vendor_boot` / `super`：Armada 不使用它们（Android 系统保留在 `super`，便于回退）。
- `fastboot flash userdata rootfs.img` 写入 14.8 GB；首次启动时 `x-systemd.growfs` 自动扩到 106.3 GiB。
- 若中途 USB 断开：重新进入 fastboot，从失败的分区继续（命令可重复执行）。

---

## 8. dtbo 与 DTB（文档与实践的差异）

- Armada 的 DTB **追加在 gzip 内核流之后**；原厂 ABL 扫描并匹配：
  - `qcom,msm-id = <0x164 0x20001>`
  - `board-id = <0x2d 0>`
- 仓库文档表格写“**不擦 dtbo**”，但 `flash.sh` 实际执行 `erase dtbo_a` / `erase dtbo_b`。

建议：

- **首次刷写按 `flash.sh` 的行为**（擦 dtbo），避免 Android 的 dtbo overlay 干扰 mainline DTB；
- 如坚持保留 dtbo，可先跳过 erase 试刷；若黑屏/回 fastboot，再擦除 dtbo 重试；
- **回退 Android 时必须重刷 dtbo**（`dl/rom/images/dtbo.img`），否则 Android 可能无法正常启动。

---

## 9. 首次启动与验收

首次启动需几分钟（ext4 growfs + Steam 预置）。登录：`armada` / `armada`。

| 检查项 | 命令 / 现象 |
|---|---|
| 显示 | 1080×2340；`cat /sys/class/drm/card0-DSI-1/modes` |
| 触摸 | `grep -A2 fts /proc/bus/input/devices` 出现 `Name="fts"` |
| 音频 | `cat /proc/asound/cards` 出现 `XIAOMI-UMI-WCD9380-CS35L41-VA-DMIC` |
| Wi-Fi | `dmesg \| grep ath11k`；`ip link` 出现 `wlan0` |
| 蓝牙 | `dmesg \| grep hci_qca` |
| USB 网络 | RNDIS，主机侧 `192.168.42.1` |
| SSH | `sshd.service` |
| 内核 | `uname -r` → `7.2.0-rc5-sm8250-modem+` |

---

## 10. 故障排查

| 症状 | 检查 | 处理 |
|---|---|---|
| 黑屏 / 直接回 fastboot | ABL 是否原厂；bootimg 几何；DTB 是否追加；双槽是否都刷 | 见下 |
| 卡启动 / 找不到 root | boot 与 rootfs 是否同构建；rootfs UUID；userdata 是否刷入成功 | 重新导出/重刷 |
| “内核版本不一致” | §5.3 两个命令的输出 | 统一到同一构建；不要在 4.19 内核下跑 rootfs |
| 触摸无反应 | `dmesg \| grep -i fts` | 确认内核 `CONFIG_TOUCHSCREEN_ST_FTS`；`/proc/bus/input/devices` 有 `fts` |
| 无声 | `cat /proc/asound/cards`；`dmesg \| grep -E 'q6\|adsp\|apr'` | ADSP 未就绪时重启；检查 UCM2 |
| Wi-Fi 无 wlan0 | `dmesg \| grep ath11k`；`ls /usr/lib/firmware/ath11k/QCA6390/hw2.0/` | 固件是否在 rootfs |
| 开关机/睡眠异常 | `ARMADA_SUSPEND_MODE=s2idle` | 内核无 s2idle 时回退 fake suspend |

黑屏 / 回 fastboot 的定向排查：

```bash
# 1) 确认 ABL 是原厂小米签名 ELF（不是 OpenABL）
fastboot getvar product            # thyme

# 2) 确认 boot 几何（本地 boot_b.img）
file flashable/boot_b.img
# -> Android bootimg ... page size: 2048, cmdline(root=PARTLABEL=userdata ...)

# 3) 单槽重刷
fastboot flash boot_a flashable/boot_b.img
fastboot flash boot_b flashable/boot_b.img
fastboot reboot
```

---

## 11. 回退 Android（thyme 无 OpenABL 菜单）

> 官网的 “Boot mode: Android” / “Uninstall CFW” 依赖 OpenABL，thyme 方案**不适用**。

`super`（Android 系统）在 Armada 刷写中未被修改；只需恢复 boot 相关分区并重新初始化 userdata：

```bash
cd "/Users/godisbilly/Documents/thyme 刷机"

# 1) 恢复 boot / vendor_boot / dtbo（xiaomi.eu V816.0.4.0，本机已验证可启动）
fastboot flash boot_a  dl/rom/images/boot.img
fastboot flash boot_b  dl/rom/images/boot.img
fastboot flash vendor_boot dl/rom/images/vendor_boot.img
fastboot flash dtbo  dl/rom/images/dtbo.img

# 2) Armada 的 ext4 rootfs 占用了 userdata，Android 需要重新初始化
fastboot erase userdata

fastboot reboot
```

- 上述 `boot.img` 是 HyperOS 内核 + TWRP ramdisk 的已验证组合；开机后可通过 **音量上 + 电源** 进入 TWRP。
- 如需彻底恢复官方状态：使用 `dl/rom/macos_fastboot_update_rom.sh` 整包刷写（会写 `super`，不擦 userdata，但 userdata 已被 Armada 覆盖，仍需格式化）。
- 如 dtbo 被擦除未恢复：Android 可能黑屏/异常，务必重刷 `dtbo.img`。

---

## 12. 升级 / 重刷

- 本方案无 OTA、无 bootc/OSTree；**升级 = 重新刷写**。
- 升级必须同时替换 `boot_b.img` 与 `rootfs.img`（同一构建），否则内核/模块/UUID 不一致。
- 重刷不会恢复 Android 数据（userdata 已被覆盖）。

---

## 13. 已知问题（来自社区文档）

| 功能 | 状态 |
|---|---|
| 听筒音质断续/失真 | 已知问题，待内核级定位 |
| 通话无声 | q6voice 校准注册被 CVD 拒绝，待修 |
| 相机（桌面集成） | 内核驱动在树，libcamera 管线未打包 |
| 蜂窝数据/通话 | 内核 MHI/WWAN 已开，用户态未配 |
| NFC | 用户态未配 |
| 指纹 | 不支持（专有 TEE） |
| HDR / 90 Hz | 当前按 60 Hz 点亮，HDR 未启用 |
| Steam CDN | 国内直连不稳，配代理或 `steam-now` 离线模式 |

---

## 14. 附录

### 14.1 本机验证记录（2026-12-02）

- `boot_b.img`：kernel `7.2.0-rc5-sm8250-modem+`（armada@thyme-builder，gcc 13.3.0），`kernel_size=39,659,980`，`ramdisk_size=41,229,383`（early_cpio + zstd initramfs），header v1 / page 2048 / kernel+tags 0x10000000。
- `rootfs.img`：ext4，volume `armada`，UUID `6d0d26e0-0195-45b8-ae8c-8758ebf563d8`，block 3,620,660 × 4096。
- `/usr/lib/modules`：`7.2.0-rc5-sm8250-modem+`（与 boot 内核一致）。
- `SHA256SUMS`：全部匹配。
- 设备：soc_id 356 / rev 2.1 / hw_plat 45；boot 分区 192 MiB；userdata 106.3 GiB；原厂 ABL。

### 14.2 参考链接

- ArmadaOS 官网：<https://armadaos.dev/>
- 内部存储安装（通用流程，依赖 SD 卡/OpenABL）：<https://armadaos.dev/getting-started/install-to-internal-storage/>
- 切换 Android / 卸载（OpenABL，本机型不适用）：<https://armadaos.dev/getting-started/uninstalling-and-restoring-android/>
- thyme 刷机文档：<https://github.com/code002-2/Armadaos/blob/main/docs/flashing-xiaomi-thyme.md>
- 内核源码：<https://github.com/yuweiyuan8/linux-xiaomi-thyme-mainline>

### 14.3 本机关键文件

| 文件 | 用途 |
|---|---|
| `flashable/boot_b.img` | Armada boot（header v1） |
| `flashable/rootfs.img` | Armada ext4 根文件系统 |
| `flashable/flash.sh` | fastboot 刷写脚本 |
| `flashable/SHA256SUMS` | 校验和 |
| `dl/rom/images/{boot,vendor_boot,dtbo}.img` | 回退 Android 的已验证组合 |
| `thyme_hardware_info.txt` | 本机完整硬件信息 |
