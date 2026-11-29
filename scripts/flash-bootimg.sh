#!/bin/sh
# Flash an Android boot image to the R11S boot partition.
#   ./flash-bootimg.sh <image> twrp <adb-serial>
#   ./flash-bootimg.sh <image> ssh  <root@ip>
set -e
IMG="$1"; MODE="$2"; TARGET="$3"
[ -n "$IMG" ] && [ -n "$MODE" ] && [ -n "$TARGET" ] || {
	echo "usage: $0 <image> twrp <serial> | $0 <image> ssh root@ip"; exit 1; }
[ -f "$IMG" ] || { echo "no such image: $IMG"; exit 1; }
HASH=$(sha256sum "$IMG" | cut -d' ' -f1)
echo "image sha256: $HASH"
case "$MODE" in
twrp)
	adb -s "$TARGET" push "$IMG" /tmp/boot-flash.img
	adb -s "$TARGET" shell "dd if=/tmp/boot-flash.img of=/dev/block/bootdevice/by-name/boot bs=1M conv=fsync; sync"
	;;
ssh)
	scp "$IMG" "$TARGET":/tmp/boot-flash.img
	ssh "$TARGET" "dd if=/tmp/boot-flash.img of=/dev/mmcblk1p21 bs=1M conv=fsync; sync"
	;;
*) echo "mode must be twrp or ssh"; exit 1 ;;
esac
echo "flashed. reboot to test; recovery: flash boot-menu4.img the same way."
