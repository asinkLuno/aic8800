#!/bin/bash
# Install AIC8800 firmware + udev rules, then (re)load the driver modules.
#
# Run: sudo bash tools/install-firmware.sh
set -eu

REPO_DIR="$(cd "$(dirname "$0")/.." && pwd)"
FW_SRC="$REPO_DIR/firmware"
FW_DIRS="aic8800DC aic8800D80"

[ "$(id -u)" -eq 0 ] || { echo "run me with sudo" >&2; exit 1; }

# ---------------------------------------------------------------- firmware
echo "== 1. firmware =="

missing=""
for d in $FW_DIRS; do
	[ -n "$(ls -A "$FW_SRC/$d" 2>/dev/null)" ] || missing="$missing $d"
done
if [ -n "$missing" ]; then
	echo "  missing firmware for:$missing -- fetching ..."
	sudo -u "${SUDO_USER:-$USER}" bash "$REPO_DIR/tools/fetch-firmware.sh" $missing
fi

for d in $FW_DIRS; do
	[ -d "$FW_SRC/$d" ] || continue
	echo "  /lib/firmware/$d ($(ls -1 "$FW_SRC/$d" | wc -l) files)"
	mkdir -p "/lib/firmware/$d"
	cp -f "$FW_SRC/$d"/* "/lib/firmware/$d"/
done

# ---------------------------------------------------------------- udev rule
echo "== 2. udev rule (auto-eject the driver CD so the dongle switches to WiFi mode) =="

cat > /etc/udev/rules.d/99-aic8800.rules <<'EOF'
# AIC8800 USB dongles first enumerate as a small read-only "driver CD"
# (a69c:57xx, product string "Aic MSC") and only become a Wi-Fi adapter after
# a SCSI START STOP UNIT. Observed transitions:
#
#   a69c:5722 "Aic MSC"  --eject-->  a69c:88de "AIC8800DC"     (DC/DW family)
#   a69c:5732 "Aic MSC"  --eject-->  a69c:8d80 -> a69c:8d81    (D80/D81 family)
#
# `eject -s` sends only the SCSI eject command. It exits non-zero because the
# device disappears mid-command -- that is the expected behaviour, ignore it.
ACTION=="add", SUBSYSTEM=="block", ENV{DEVTYPE}=="disk", KERNEL=="sd*", ATTRS{idVendor}=="a69c", ATTRS{idProduct}=="572[0-9a-f]", SYMLINK+="aicudisk", RUN+="/bin/sh -c '/usr/bin/eject -s /dev/%k || true'"
EOF

udevadm control --reload
# `udevadm trigger` defaults to --action=change, which does NOT match the
# ACTION=="add" rule above. --action=add makes an already plugged-in dongle
# switch without a physical replug.
udevadm trigger --action=add --subsystem-match=block

# ---------------------------------------------------------------- modules
echo "== 3. reload modules (in dependency order) =="
modprobe -r aic8800_fdrv 2>/dev/null || true
modprobe -r aic_load_fw 2>/dev/null || true
modprobe cfg80211 || true
modprobe aic_load_fw || true
modprobe aic8800_fdrv || true
lsmod | grep -iE "aic|cfg80211" || true

# ---------------------------------------------------------------- report
echo
echo "== 4. device state =="
lsusb | grep -i a69c || echo "  (no aic device plugged in)"
echo
ip -br link 2>/dev/null | grep -E "wlan|^lo" || true
echo
echo "Expect: a69c:88de (or a69c:8d81) and a wlan0 interface."
echo "If wlan0 is missing:"
echo "  journalctl --no-pager -k -n 80 | grep -iE 'aic|firmware|rwnx'"
echo "  sudo bash tools/try-switch.sh          # exhaustive mode-switch probe"
