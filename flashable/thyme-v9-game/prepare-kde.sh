#!/usr/bin/env bash
# Run as root on the already installed thyme Armada rootfs. No RPM transaction.
set -euo pipefail
cd -- "$(dirname -- "$0")"
rpmfile=kglobalacceld-6.7.5-1.fc44.aarch64.rpm
libdir=/usr/local/lib/armada-kwin-6.7.5
unitdir=/etc/systemd/user/plasma-kwin_wayland.service.d
conf=$unitdir/90-thyme-kwin-abi.conf
[[ $EUID == 0 && $(uname -m) == aarch64 ]]
[[ $(findmnt -nro UUID /) == 6d0d26e0-0195-45b8-ae8c-8758ebf563d8 ]]
[[ $(readlink -f /usr/lib64/libkwin.so.6) == /usr/lib64/libkwin.so.6.7.5 ]]
work=$(mktemp -d); trap 'rm -rf -- "$work"' EXIT
install -m 0600 "$rpmfile" "$work/input.rpm"
cd "$work"
printf '%s  input.rpm\n' 7c9c779ce7576affa35946b8b2e45504539ee9364803d0a6a68890c472046c74 | sha256sum -c -
LC_ALL=C rpmkeys --checksig --verbose input.rpm | tee signature
# Require Fedora 44's signing key as well as the package digest.
grep -iq '36f612dcf27f7d1a48a835e4dbfcf71c6d9f90a6: OK' signature
rpm2cpio input.rpm | cpio --quiet -id './usr/lib64/libKGlobalAccelD.so.6.7.5'
lib=libKGlobalAccelD.so.6.7.5
printf '[Service]\nEnvironment=LD_LIBRARY_PATH=%s\n' "$libdir" > unit
for path in "$libdir" "$unitdir" "$conf" "$libdir/$lib" "$libdir/libKGlobalAccelD.so.0"; do
  [[ ! -L $path ]] || [[ $path == "$libdir/libKGlobalAccelD.so.0" && $(readlink "$path") == "$lib" ]] || exit 1
done
if [[ -e $conf ]]; then cmp unit "$conf"; fi
if [[ -e $libdir/$lib ]]; then cmp "usr/lib64/$lib" "$libdir/$lib"; fi
if [[ -e $libdir/libKGlobalAccelD.so.0 && ! -L $libdir/libKGlobalAccelD.so.0 ]]; then exit 1; fi
install -d -m 0755 "$libdir" "$unitdir"
install -m 0755 "usr/lib64/$lib" "$libdir/$lib"
[[ -L $libdir/libKGlobalAccelD.so.0 ]] || ln -s "$lib" "$libdir/libKGlobalAccelD.so.0"
LD_LIBRARY_PATH="$libdir" ldd -r /usr/lib64/libkwin.so.6 > linkage 2>&1
! grep -Eq 'undefined symbol|not found' linkage || { cat linkage; exit 1; }
grep -F "libKGlobalAccelD.so.0 => $libdir/libKGlobalAccelD.so.0" linkage
install -m 0644 unit "$conf"
