#!/bin/bash
set -e
echo "Merging rootfs.img parts..."
cat rootfs.img.part.* > rootfs.img
sha256sum -c SHA256SUMS
echo "rootfs.img ready. Run: fastboot flash userdata rootfs.img"
