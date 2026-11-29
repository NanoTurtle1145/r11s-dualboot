# Troubleshooting

## No menu, system boots straight away

- Check `/dual-boot.log` on the userdata partition: `menu rc=...` tells whether
  `/bootmenu` ran and what it returned.
- If the framebuffer is unavailable the menu falls back to a text menu; if that
  also fails, `init` uses the default from `/roots-choice`.

## UEFI boots but the GUI is black / KDE dies

Check memory first:

```
grep MemTotal /proc/meminfo
```

755 MB means the firmware memory map is the old one (missing high RAM
partition) - rebuild with `uefi/patches/PlatformMemoryMapLib.c.patch`.
3.3 GB is expected on a 6 GB R11s with the patched firmware.

`kwin_wayland: Atomic commit failed: EBUSY` right at startup is transient; if
the session freezes, reboot once.

## systemd-boot sits at its menu / nothing happens

- The kernel entry needs `devicetree /r11s/r11s.dtb`; without a DTB arm64 Linux
  hangs with no output.
- `timeout 1` in `/loader/loader.conf` keeps the boot fast; the real OS menu is
  the initramfs one (volume keys / power).

## Phone IP keeps changing

DHCP gives a new lease after some boots. Either add a DHCP reservation for the
Wi-Fi MAC, or use `scripts/find-phone.sh` which scans the subnet and checks the
kernel string (`sdm660`/`Nan5heng`).

## UEFI firmware crashes with "Synchronous Exception"

The stock edk2-msm r11s build crashes in two places that this repo patches:

1. `SetupAPSSCpuPerfLevels()` - PSCI perf level unsupported, exception handler
   crashes while dumping state.
2. `SimpleInit` GUI - crashes after the CPU perf fix.

If you build without the patches you will see exactly those crashes.

## Restore a working system

Boot TWRP and flash a known good boot image:

```
adb push boot-menu4.img /tmp/
adb shell dd if=/tmp/boot-menu4.img of=/dev/block/bootdevice/by-name/boot bs=1M
adb reboot
```
