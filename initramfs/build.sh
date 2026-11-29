#!/bin/sh
# Build the R11S volume-key boot menu + initramfs + Android boot image
#
# usage: ./build.sh --kernel <kernel-payload> [--bootmenu-src bootmenu.c]
#        [--out boot-r11s-keys.img]
#
# kernel payload = Image.gz with the device tree appended (what the R11S
# mainline kernel build produces for Android boot images).
set -e
cd "$(dirname "$0")"

KERNEL=""
OUT="boot-r11s-keys.img"
SRC="bootmenu.c"
while [ $# -gt 0 ]; do
	case "$1" in
		--kernel) KERNEL="$2"; shift 2 ;;
		--out) OUT="$2"; shift 2 ;;
		--bootmenu-src) SRC="$2"; shift 2 ;;
		*) echo "unknown arg: $1"; exit 1 ;;
	esac
done
[ -n "$KERNEL" ] || { echo "need --kernel <Image.gz+dtb>"; exit 1; }

CC=${CC:-clang}
echo "== compiling bootmenu =="
$CC --target=aarch64-linux-gnu -fuse-ld=lld -nostdlib -static -O2 \
	-fno-stack-protector -ffreestanding -DDISABLE_TOUCH \
	-o bootmenu "$SRC"
chmod 755 bootmenu

echo "== assembling initramfs =="
rm -rf rootfs
mkdir -p rootfs/bin rootfs/dev
cp busybox-aarch64 rootfs/bin/busybox
chmod 755 rootfs/bin/busybox
cp init rootfs/init
chmod 755 rootfs/init
cp bootmenu rootfs/bootmenu
chmod 755 rootfs/bootmenu
( cd rootfs && find . -print0 | cpio --null -o -H newc 2>/dev/null ) | gzip -9 > initrd.img
ls -lh initrd.img

echo "== packing boot image =="
python3 pack-bootimg.py --kernel "$KERNEL" --ramdisk initrd.img \
	--header boot-header.bin --output "$OUT"
echo "built: $(pwd)/$OUT"
