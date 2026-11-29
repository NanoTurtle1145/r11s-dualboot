# R11S UEFI (edk2-msm) port

Builds a bootable UEFI firmware image for the OPPO R11s from
[edk2-msm](https://github.com/edk2-porting/edk2-msm) with the fixes needed to
get Linux + a usable GUI.

## Patches

`patches/` contains diffs against `edk2-porting/edk2-msm` master:

| File | Fix |
|---|---|
| `r11s.dsc.patch` | remove `-DENABLE_SIMPLE_INIT` (the SimpleInit GUI crashes the firmware on this board) |
| `sdm660.fdf.patch` | don't embed `SimpleInitMain.inf` when SimpleInit is disabled |
| `MsPlatformDevicesLib.c.patch` | skip `SetupAPSSCpuPerfLevels()`: the PSCI/OSM perf-level call returns `EFI_INVALID_PARAMETER` and the exception handler crashes |
| `PlatformMemoryMapLib.c.patch` | add the high RAM partition unconditionally: the `Mem4G` tag is skipped on 6 GB boards, leaving Linux with only ~1.1 GB |

Result on a 6 GB R11s: `MemTotal` goes from 755 MB to ~3.3 GB and Plasma no
longer gets OOM-killed.

## Build

1. Fork `edk2-porting/edk2-msm`, apply the patches (`git am`/`patch -p1`).
2. Copy `workflow/main.yml` to `.github/workflows/main.yml`.
3. Push, then run the **msm-Build** workflow manually (artifacts: `boot-r11s.img`).

CI notes:
- Ubuntu's GCC 15 defaults to C23, which breaks EDK2 BaseTools (`Pccts`);
  the workflow wraps `cc`/`gcc` with `-std=gnu11`.
- Only `r11s` is built; other devices are not touched.

## ESP layout (p22, FAT32)

```
/EFI/BOOT/BOOTAA64.EFI      systemd-boot (arm64)
/loader/loader.conf         default r11s / timeout 1 / editor no
/loader/entries/r11s.conf   devicetree + linux + initrd + cmdline
/r11s/Image                 kernel built with CONFIG_EFI_STUB=y
/r11s/initrd.img            volume-key menu initramfs (see initramfs/)
/r11s/r11s.dtb              sdm660-oppo-r11s.dtb from the kernel tree
```

`r11s.conf`:

```
title R11S Linux (Debian/Arch menu)
devicetree /r11s/r11s.dtb
linux /r11s/Image
initrd /r11s/initrd.img
options console=tty0 console=ttyMSM0,115200n8 earlycon=msm_serial_dm,0xc170000 \
  loglevel=7 panic=10 fbcon=rotate:2 log_buf_len=8M \
  video=efifb:off video=simplefb:off
```

The `devicetree` line is required: arm64 Linux needs a DTB and systemd-boot
does not otherwise pass one. Without it the kernel hangs silently.

## Boot chain

```
ABL -> p21 (UEFI boot.img) -> systemd-boot (ESP p22) -> kernel + DTB
    -> initramfs menu (volume keys, power = boot) -> Debian / Arch
```

systemd-boot has no input driver for the phone's volume keys, so its timeout is
set to 1 s; OS selection happens in the initramfs menu instead.

## Recovery

Keep a working `boot-menu4.img` around. From TWRP:

```
adb push boot-menu4.img /tmp/
adb shell dd if=/tmp/boot-menu4.img of=/dev/block/bootdevice/by-name/boot bs=1M
```

`scripts/flash-bootimg.sh <image> twrp <serial>` does the same automatically.
