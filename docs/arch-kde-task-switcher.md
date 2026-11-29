# Arch: Plasma Mobile task switcher fix

On Plasma Mobile 6.8.3 with Qt 6.12 the task switcher effect fails to load:

```
kwin_wayland: Failed to load ".../mobiletaskswitcher/contents/ui/main.qml":
  TaskList.qml:129: Type annotations on default parameters are not supported.
```

`TaskList.qml` uses a typed parameter with a default value, which Qt 6.12's QML
engine rejects; the whole effect then fails and the swipe-up task switcher does
nothing.

Fix (survives until the next plasma-mobile package update):

```sh
f=/usr/share/kwin/effects/mobiletaskswitcher/contents/ui/TaskList.qml
sudo sed -i 's/function setTaskOffsetValue(value: int, immediately/function setTaskOffsetValue(value, immediately/' "$f"
systemctl --user restart plasma-kwin_wayland.service
```

Note: restarting KWin from an SSH session can leave the session at
`Atomic commit failed: EBUSY`; reboot the phone instead if the screen freezes.
