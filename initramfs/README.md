# initramfs (volume-key boot menu)

Contents:

| File | Purpose |
|---|---|
| `init` | PID 1 script: mounts userdata, runs menu, switch_root |
| `bootmenu.c` | framebuffer menu, volume keys + power, no timeout (`-DDISABLE_TOUCH`) |
| `gen_menu_assets.py` | renders the Chinese labels into 1bpp masks (needs Pillow + Noto CJK) |
| `menu_assets.h` | generated masks (checked in so a build does not need Pillow) |
| `busybox-aarch64` | static busybox for the initramfs |
| `boot-header.bin` | known-good 4096-byte Android boot header template |
| `build.sh` / `pack-bootimg.py` | compile menu, pack initramfs + boot image |

```sh
./build.sh --kernel /path/to/Image.gz+dtb --out boot-r11s-keys.img
```

The menu is drawn rotated 180 deg to match `fbcon=rotate:2`.

Touch support exists in `bootmenu.c` behind `ENABLE_TOUCH`; it was disabled
because the RMI4 device is not reliable in the initramfs (no touch events seen
on this board at that stage).
