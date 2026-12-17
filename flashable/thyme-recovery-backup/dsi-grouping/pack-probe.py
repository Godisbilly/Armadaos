"""Pack only after comparing the candidate with the bootable thyme image."""
import gzip
import hashlib
import os
from pathlib import Path
import struct
import subprocess
import sys
import zlib

work = Path(__file__).parent
base, image, target = map(Path, sys.argv[1:])
node = '/soc@0/display-subsystem@ae00000/dsi@ae94000/panel@0'
dtb_file = work / '0a.dtb'
board = subprocess.check_output(['fdtget', '-t', 'x', dtb_file, '/', 'qcom,board-id']).strip()
compat = subprocess.check_output(['fdtget', dtb_file, node, 'compatible']).strip()
assert board == b'2d 0' and compat == b'mdss,j2s-mp-42-02-0a-dsc'
base_data = base.read_bytes()
assert hashlib.sha256(base_data).hexdigest() == 'a0f97105e83b87a23996b56c273b08a69891d0ea18b2f1482c7e407f2661f929'
header = bytearray(base_data[:2048])
assert header[:8] == b'ANDROID!' and struct.unpack_from('<I', header, 16)[0] == 0
assert struct.unpack_from('<II', header, 36) == (2048, 1)
raw = image.read_bytes()
assert raw[56:60] == b'ARM\x64' and b'Linux version 7.2.0-rc5-sm8250-modem+ ' in raw
assert b'thyme-panel-0a' in raw and compat in raw and b'panel-j2s-mp-42-02-0a-dsc' in raw
assert Path('kernel-thyme/initramfs/thyme-initramfs.cpio.gz').read_bytes() in raw
actual_config = gzip.decompress(raw[raw.index(b'IKCFG_ST') + 8:raw.index(b'IKCFG_ED', raw.index(b'IKCFG_ST'))])
for opt in (b'CONFIG_DRM_PANEL_CSOT_MP42020B=y', b'CONFIG_USB_CONFIGFS_ECM=y', b'CONFIG_EXT4_FS=y', b'CONFIG_SCSI_UFSHCD=y'):
    assert opt in actual_config.splitlines(), opt
cmd = header[64:576].split(b'\0')[0]
assert b'root=UUID=6d0d26e0-0195-45b8-ae8c-8758ebf563d8' in cmd
cmd += b' consoleblank=0 systemd.unit=multi-user.target armada_panel_test=0a60'
assert len(cmd) < 512
header[64:576] = cmd.ljust(512, b'\0')
dtb = dtb_file.read_bytes(); assert struct.unpack_from('>II', dtb) == (0xd00dfeed, len(dtb))
payload = gzip.compress(raw, compresslevel=6, mtime=0) + dtb
struct.pack_into('<I', header, 8, len(payload))
out = header + payload + bytes(-len(payload) % 2048)
assert len(out) < 192 * 1024**2
with target.open('xb') as f:
    f.write(out)
check = target.read_bytes(); q = zlib.decompressobj(31); n = struct.unpack_from('<I', check, 8)[0]
assert check == out and q.decompress(check[2048:2048+n]) == raw and q.eof and q.unused_data == dtb
print('Verified:', target, len(check), 'bytes; SHA-256', hashlib.sha256(check).hexdigest())
