# R11S dual-boot (Debian + Arch Linux ARM)

[![build](https://github.com/NanoTurtle1145/r11s-dualboot/actions/workflows/build.yml/badge.svg)](https://github.com/NanoTurtle1145/r11s-dualboot/actions/workflows/build.yml)

Everything needed to run **Debian 13 (trixie)** and **Arch Linux ARM** on one
OPPO R11s / R11st (PBEM00, Snapdragon 660), pick the system at boot, and (optionally)
boot through a UEFI firmware built from edk2-msm.

No repartitioning: both rootfs live inside the 99 GB `userdata` partition.

## Status

| Component | State |
|---|---|
| Kernel | 7.2.3-sdm660-Nan5heng (mainline, EFI_STUB + RMI4 + DRM/MSM) |
| Debian rootfs | `/` of userdata, working (Plasma/GDM, audio, GPU FD512) |
| Arch rootfs | `/roots/arch`, working (Plasma Mobile, KDE apps) |
| Boot selector | initramfs framebuffer menu, volume keys + power, no timeout |
| Fallback | 2 failed Arch boots -> boot Debian automatically |
| UEFI (edk2-msm) | working: MemTotal ~3.3 GB, Plasma runs (patches in `uefi/`) |
| Switch app | GTK3 + CLI installed in both systems (`switch-app/`) |

## Layout

```
initramfs/    boot menu source, init, busybox, build + packing scripts
uefi/         patches for edk2-msm, CI workflow, ESP layout
switch-app/   r11s-switch (GUI/CLI) + root apply helper + systemd units
scripts/      flash-bootimg.sh, find-phone.sh
docs/         design, UEFI details, switch app, troubleshooting
```

## Prebuilt images

[Release v0.1.0](https://github.com/NanoTurtle1145/r11s-dualboot/releases/tag/v0.1.0):

| Asset | Where it goes |
|---|---|
| `boot-r11s-keys.img` | p21 `boot` — kernel + volume-key menu (no touch) |
| `boot-r11s.img` | p21 `boot` — UEFI firmware (needs ESP on p22) |
| `boot-menu4.img` | p21 `boot` — previous known-good menu image (recovery) |

## Boot chain

Android boot image path:

```
ABL -> p21 boot.img (kernel + initramfs)
    -> /init (busybox) mounts userdata
    -> /bootmenu: volume keys, power confirms
    -> switch_root into Debian (/) or Arch (/roots/arch)
```

UEFI path:

```
ABL -> p21 UEFI boot.img -> systemd-boot (ESP p22, timeout 1s)
    -> kernel + r11s.dtb -> initramfs menu -> Debian / Arch
```

## Quick start

### 1. Boot menu image

```sh
cd initramfs
./build.sh --kernel /path/to/Image.gz+dtb --out boot-r11s-keys.img
../scripts/flash-bootimg.sh boot-r11s-keys.img twrp <adb-serial>
```

The kernel payload is the mainline kernel's `Image.gz` with the R11s device
tree appended; the menu is drawn on `/dev/fb0` and rotated 180 deg to match
`fbcon=rotate:2`.

### 2. UEFI (optional)

See `uefi/README.md`: apply the four patches to a fork of edk2-msm, run the
provided GitHub Actions workflow, flash `boot-r11s.img` to p21, and put the ESP
files on p22.

### 3. Switch app

```sh
cd switch-app
./install.sh                 # current system
ROOT=/mnt/p69 ./install.sh   # other rootfs
```

Then use the **R11S 启动系统** app or:

```sh
r11s-switch arch --reboot
```

## Safety

- Keep a known-good boot image (e.g. `boot-menu4.img`) on the host and in
  `/root` on the phone; TWRP on p23 can always restore it.
- The selector logs to `/dual-boot.log` and falls back to Debian after two
  failed Arch boots.

## References

- edk2-msm: https://github.com/edk2-porting/edk2-msm
- TWRP for R11s (p23, untouched)
