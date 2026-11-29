# Dual-boot design

Both Debian and Arch live inside one ext4 `userdata` partition; no repartitioning.

## Partitions (OPPO R11s / PBEM00)

| Partition | Name | Size | Use |
|---|---|---|---|
| p21 | boot | 64 MB | boot.img: kernel + initramfs selector |
| p22 | bootbak | 64 MB | FAT32 ESP for the UEFI experiment |
| p23 | recovery | 64 MB | TWRP (never touched) |
| p69 | userdata | ~99 GB | ext4: Debian root at `/`, Arch at `/roots/arch` |

Files on userdata:

```
/roots/arch            Arch Linux ARM rootfs
/roots-choice          next default boot target ("debian" / "arch")
/arch-boot-attempts    consecutive failed Arch boots
/dual-boot.log         selector log
/touch.log             (experimental touch menu debug, may be absent)
```

## Boot flow (Android boot image path)

```
ABL -> p21 boot.img
        kernel: 7.2.3-sdm660-Nan5heng
        initramfs: busybox + /init + /bootmenu
  init:
    1. mount devtmpfs/proc/sys
    2. resolve userdata partition by PARTNAME (not by number)
    3. mount it on /newroot (3 retries, emergency USB-ACM shell on failure)
    4. read /newroot/roots-choice -> default
    5. run /bootmenu (framebuffer UI, volume keys switch, power confirms)
    6. fallback: if Arch failed twice, boot Debian
    7. Arch: bind-mount /newroot/roots/arch -> /subroot, switch_root there
       Debian: switch_root /newroot
    8. move /dev /proc /sys, exec switch_root ... /sbin/init
```

The kernel is shared by both systems; the same `/usr/lib/modules/7.2.3-...`
tree is installed in both rootfs.

## Safety

- `/arch-boot-attempts` is incremented before trying Arch and reset by
  `r11s-boot-confirm.service` after a successful Arch boot; two failures in a
  row make the selector fall back to Debian automatically.
- If `switch_root` fails the init script sleeps forever instead of exiting
  (exiting PID 1 would panic the kernel).
- `/dual-boot.log` records every mount/menu/choice step.

## Menu

`initramfs/bootmenu.c` draws a framebuffer UI:

```
R11S 双系统启动
音量键选择启动系统
   [ Debian ]
   [ Arch Linux ]
音量键切换 · 电源键确认启动
```

- volume up / down: select Debian / Arch
- power: boot the selection
- no timeout (the old 5 s auto-boot was removed on request)

Touch support was implemented but the RMI4 touch device is not reliably
available inside the initramfs, so the shipped build uses `-DDISABLE_TOUCH`.

## Build

```sh
cd initramfs
./build.sh --kernel /path/to/Image.gz+dtb --out boot-r11s-keys.img
```

`kernel` payload is `Image.gz` with the device tree appended, the same blob the
kernel build produces for an Android boot image. `boot-header.bin` is a known
good header (4096-byte page, v1) used as a template.

## Flashing

```sh
scripts/flash-bootimg.sh boot-r11s-keys.img twrp <adb-serial>
scripts/flash-bootimg.sh boot-r11s-keys.img ssh root@<phone-ip>
```
