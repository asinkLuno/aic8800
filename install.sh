#!/bin/bash
# Install the AIC8800 driver as a DKMS package, so every kernel upgrade
# rebuilds it automatically, plus firmware, udev rule and boot-time load.
#
# Usage:  sudo bash install.sh
set -eu
cd "$(dirname "$0")"
. ./dkms.conf

[ "$(id -u)" -eq 0 ] || { echo "run me with sudo" >&2; exit 1; }
command -v dkms >/dev/null || { echo "dkms is required: pacman -S --needed dkms" >&2; exit 1; }

SRC="/usr/src/$PACKAGE_NAME-$PACKAGE_VERSION"

# ---------------------------------------------------------------- DKMS
echo "== 1. DKMS $PACKAGE_NAME/$PACKAGE_VERSION =="

rm -rf "$SRC"
mkdir -p "$SRC"
# Source only: no git history, build artifacts, firmware blobs or docs.
tar -c --exclude=./.* --exclude=firmware --exclude='*.pdf' \
       --exclude='*.mod' --exclude='*.mod.c' --exclude='*.order' --exclude='*.symvers' \
       . | tar -x -C "$SRC"

# Idempotent: a previous registration of this version is replaced wholesale.
dkms remove "$PACKAGE_NAME/$PACKAGE_VERSION" --all 2>/dev/null || true
dkms add "$PACKAGE_NAME/$PACKAGE_VERSION"
dkms build "$PACKAGE_NAME/$PACKAGE_VERSION"

# Install for the running kernel and for any other kernel that has its
# build headers (typically the one just installed by pacman, not yet booted).
for k in /lib/modules/*/build; do
	dkms install "$PACKAGE_NAME/$PACKAGE_VERSION" -k "$(basename "$(dirname "$k")")"
done
dkms status "$PACKAGE_NAME/$PACKAGE_VERSION"

# ---------------------------------------------------------------- firmware + udev + modules-load.d
echo
echo "== 2. firmware, udev rule, boot-time module load =="
bash tools/install-firmware.sh
