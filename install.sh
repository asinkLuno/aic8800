#!/bin/bash
# Build + install the AIC8800 driver, firmware and udev rules.
#
# Usage:  sudo bash install.sh
set -eu
cd "$(dirname "$0")"

# Build as the invoking user, otherwise the tree ends up with root-owned
# build artifacts (which then breaks the next unprivileged `make`).
if [ "$(id -u)" -eq 0 ] && [ -n "${SUDO_USER:-}" ]; then
	BUILD() { su -s /bin/bash "$SUDO_USER" -c "cd '$PWD' && make $*"; }
else
	BUILD() { make "$@"; }
fi

echo "== building =="
BUILD

echo "== installing modules =="
sudo make install

echo "== installing firmware + udev rules =="
sudo bash tools/install-firmware.sh

echo
echo "Note: the dongle enumerates as a small read-only 'driver CD' first; the"
echo "installed udev rule ejects it automatically so the chip re-enumerates as"
echo "a Wi-Fi adapter. A physical replug is only needed if no wlan0 appeared."
