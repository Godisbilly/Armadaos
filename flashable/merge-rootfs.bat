@echo off
chcp 65001 >nul
echo 正在合并 rootfs.img 分卷...
copy /b rootfs.img.part.aa
rootfs.img.part.ab
rootfs.img.part.ac
rootfs.img.part.ad
rootfs.img.part.ae
rootfs.img.part.af
rootfs.img.part.ag
rootfs.img.part.ah rootfs.img
echo 合并完成: rootfs.img
pause
