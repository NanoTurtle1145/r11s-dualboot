#!/bin/sh
# Install the R11S boot-system switcher into the current root (or $ROOT).
#   ./install.sh                 # current system
#   ROOT=/mnt/p69 ./install.sh   # offline install into a mounted rootfs
set -e
cd "$(dirname "$0")"
ROOT="${ROOT:-}"
install -Dm755 r11s-switch-apply "$ROOT/usr/local/sbin/r11s-switch-apply"
install -Dm755 r11s-switch       "$ROOT/usr/local/bin/r11s-switch"
install -Dm644 r11s-switch.desktop "$ROOT/usr/share/applications/r11s-switch.desktop"
install -Dm644 r11s-switch.path "$ROOT/etc/systemd/system/r11s-switch.path"
install -Dm644 r11s-switch-request.service "$ROOT/etc/systemd/system/r11s-switch-request.service"
mkdir -p "$ROOT/var/lib/r11s"
chmod 1777 "$ROOT/var/lib/r11s"
if [ -n "$ROOT" ]; then
	systemctl --root="$ROOT" enable r11s-switch.path 2>/dev/null || true
else
	systemctl daemon-reload 2>/dev/null || true
	systemctl enable --now r11s-switch.path 2>/dev/null || true
fi
echo "installed r11s-switch (root='${ROOT:-/}')"
