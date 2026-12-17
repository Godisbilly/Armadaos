#!/usr/bin/env bash
# Host-side. This is not an installer for an unprepared phone.
set -euo pipefail
cd -- "$(dirname -- "$0")"
[[ $# == 2 && $1 == --flash-boot-b && -n $2 ]] || { echo 'usage: bash flash-boot-b.sh --flash-boot-b FASTBOOT_SERIAL' >&2; exit 2; }
serial=$2
fb=(fastboot -s "$serial")
var() { "${fb[@]}" getvar "$1" 2>&1 | awk -v k="$1:" '$1==k {print $2}'; }
[[ $(var product) == thyme && $(var current-slot) == b && $(var unlocked) == yes ]]
size=$(var partition-size:boot_b)
[[ $size =~ ^0[xX][0-9a-fA-F]+$ && $((size)) -eq 201326592 ]]
image=boot-thyme-v9-graphical.img
backup=../thyme-recovery-backup/pre-v9-installed-boot_b.img
if command -v sha256sum >/dev/null; then sum=(sha256sum); else sum=(shasum -a 256); fi
printf '%s  %s\n' d036cb0d534ed0f3ba1eeaee609546daf7ca1b9df9dfb35d21a03360034a3c90 "$image" 4b2466fc3162d7591b3ed811f9e7d38da75fe20d3b2ff83216f54198801211dc "$backup" | "${sum[@]}" -c -
"${fb[@]}" flash boot_b "$image"
"${fb[@]}" reboot
