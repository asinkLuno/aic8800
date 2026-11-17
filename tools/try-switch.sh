#!/bin/bash
# Try every known way to kick an AIC8800 "Zero-CD"/MSC dongle into Wi-Fi mode.
# Run:  sudo bash tools/try-switch.sh
# Log:  /tmp/aic-switch.log
set -u

LOG=/tmp/aic-switch.log
exec > >(tee "$LOG") 2>&1

VID=a69c
step=0

state() {
	step=$((step+1))
	echo
	echo "################################################################"
	echo "## STEP $step: $*"
	echo "################################################################"
}

show_usb() {
	local ids
	ids=$(lsusb -d "$VID:" 2>/dev/null)
	if [ -z "$ids" ]; then
		echo "  !! no $VID device on the bus (it disconnected)"
	else
		echo "$ids" | sed 's/^/  /'
	fi
	lsblk -o NAME,SIZE,RM,MODEL 2>/dev/null | grep -iE "aic|flash" | sed 's/^/  blk: /'
}

wait_and_show() {
	local i
	for i in 1 2 3 4 5 6 7 8 9 10; do
		sleep 0.5
		[ -n "$(lsusb -d "$VID:" 2>/dev/null)" ] || break
	done
	sleep 1
	show_usb
}

DISK=$(lsblk -no NAME,MODEL 2>/dev/null | awk 'tolower($0) ~ /flash/ {print "/dev/"$1; exit}')
[ -z "${DISK:-}" ] && DISK=/dev/sda

echo "target disk : $DISK"
echo "kernel      : $(uname -r)"
echo "modules     : $(lsmod | awk '/aic|cfg80211/{printf "%s ", $1}')"
echo
echo "--- initial state ---"
show_usb
DPID=$(lsusb -d "$VID:" | sed -nE 's/.*ID '"$VID"':([0-9a-f]{4}).*/\1/p' | head -1)
echo "  pid in storage mode: $DPID"
[ -z "$DPID" ] && { echo "no device, abort"; exit 1; }

# ------------------------------------------------------------------
state "udev rule dry-run (shows whether ATTRS matching works)"
udevadm test --action=add /sys/class/block/$(basename "$DISK") 2>&1 \
	| grep -iE "ATTRS|RUN|eject|aic|5722|matched|rule" | tail -30

# ------------------------------------------------------------------
state "eject $DISK (standard SCSI START STOP UNIT, LoEj=1)"
eject -v "$DISK"
echo "  rc=$?"
wait_and_show

# ------------------------------------------------------------------
state "sg_raw 1b 00 00 00 02 00  (LoEj only)"
sg_raw -v "$DISK" 1b 00 00 00 02 00
echo "  rc=$?"
wait_and_show

# ------------------------------------------------------------------
state "sg_raw 1b 00 00 00 03 00  (LoEj + Start)"
sg_raw -v "$DISK" 1b 00 00 00 03 00
echo "  rc=$?"
wait_and_show

# ------------------------------------------------------------------
state "usb_modeswitch -K (SCSI eject through the bulk pipe)"
usb_modeswitch -v "$VID" -p "$DPID" -K -W
echo "  rc=$?"
wait_and_show

# ------------------------------------------------------------------
state "usb_modeswitch default CBW eject message"
usb_modeswitch -v "$VID" -p "$DPID" -W \
	-M "5553424312345678000000000000061b000000020000000000000000000000"
echo "  rc=$?"
wait_and_show

# ------------------------------------------------------------------
state "usb_modeswitch -K then chip reset (-R)"
usb_modeswitch -v "$VID" -p "$DPID" -K -R -W
echo "  rc=$?"
wait_and_show

# ------------------------------------------------------------------
state "unbind usb-storage from the interface, then eject"
IFACE=$(for d in /sys/bus/usb/devices/*/; do
	[ -e "$d/idVendor" ] || continue
	[ "$(cat "$d/idVendor")" = "$VID" ] || continue
	for i in "$d"*/; do [ -e "$i/uevent" ] && basename "$i"; done
done | head -1)
echo "  interface: ${IFACE:-none}"
if [ -n "${IFACE:-}" ] && [ -e "/sys/bus/usb/drivers/usb-storage/$IFACE" ]; then
	echo "$IFACE" > /sys/bus/usb/drivers/usb-storage/unbind && echo "  unbound ok"
	sleep 1
	# re-add a fake sd node? eject needs the block device; try usb_modeswitch instead
	usb_modeswitch -v "$VID" -p "$DPID" -K -W
	sleep 2
	echo "$IFACE" > /sys/bus/usb/drivers/usb-storage/bind 2>/dev/null && echo "  rebound"
	wait_and_show
fi

# ------------------------------------------------------------------
state "final state"
show_usb
echo
echo "--- kernel log, last 80 lines ---"
journalctl --no-pager -k -n 80 2>/dev/null | sed 's/^/  /'

echo
echo "log saved to $LOG"
