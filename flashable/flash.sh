#!/bin/bash
# Flash Armada (exported container, no-OTA) to the Xiaomi Mi 10S.
# Single-system: root goes into the Android 'userdata' partition (Android erased).
set -euo pipefail
cd "$(dirname "$0")"
sha256sum -c SHA256SUMS
echo "==> using partition userdata (single-system, Android erased)"
fastboot erase dtbo_a
fastboot erase dtbo_b
fastboot flash boot_a boot_b.img
fastboot flash boot_b boot_b.img

fastboot erase userdata
fastboot flash userdata rootfs.img
fastboot reboot
