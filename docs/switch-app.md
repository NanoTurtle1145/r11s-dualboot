# r11s-switch (boot-system switcher)

GTK3 app + CLI to change the next boot system without editing files by hand.

```
App:  "R11S 启动系统" in the application drawer
CLI:  r11s-switch status
      r11s-switch debian
      r11s-switch arch --reboot
```

## Why a root helper

`/roots-choice` lives on the userdata partition, which is **not** visible from
inside the Arch root (Arch is bind-mounted from `/roots/arch`). Mounting it
requires root, so the UI only writes a request file and a root systemd path unit
does the privileged part - no polkit password prompt on the phone.

```
r11s-switch (user)
  -> writes /var/lib/r11s/boot-request ("debian" / "arch" / "reboot:arch")
r11s-switch.path (systemd, root)
  -> triggers r11s-switch-request.service
    -> /usr/local/sbin/r11s-switch-apply
         find userdata (mounted / or by-partlabel / mmcblk1p69)
         write <userdata>/roots-choice
         mirror to /var/lib/r11s/current (readable from Arch)
         optional: systemctl reboot
```

## Install

```sh
./install.sh                 # into the running system
ROOT=/mnt/p69 ./install.sh   # offline into a mounted Debian rootfs
```

Installs:

```
/usr/local/sbin/r11s-switch-apply
/usr/local/bin/r11s-switch
/usr/share/applications/r11s-switch.desktop
/etc/systemd/system/r11s-switch.path
/etc/systemd/system/r11s-switch-request.service
/var/lib/r11s/            (mode 1777, request directory)
```

Units are enabled by `install.sh`.
