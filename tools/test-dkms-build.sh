#!/bin/bash
# Test: the source copy install.sh produces builds standalone for a kernel
# that is installed but not running (the DKMS MAKE[] invocation).
set -eu
REPO="$(cd "$(dirname "$0")/.." && pwd)"
TARGET_KVER="${1:?usage: test-dkms-build.sh <kver>}"
T="$(mktemp -d)"
trap 'rm -rf "$T"' EXIT

cd "$REPO"
tar -c --exclude=./.* --exclude=firmware --exclude='*.pdf' \
       --exclude='*.o' --exclude='*.ko' --exclude='*.cmd' \
       --exclude='*.mod' --exclude='*.mod.c' --exclude='*.order' --exclude='*.symvers' \
       . | tar -x -C "$T"

stray=$(find "$T" \( -name '*.o' -o -name '*.ko' -o -name '.*' -o -name '*.pdf' \) | wc -l)
[ "$stray" -eq 0 ] || { echo "FAIL: $stray stray artifacts in source copy"; find "$T" \( -name '*.o' -o -name '*.ko' -o -name '.*' \) | head; exit 1; }
[ -f "$T/dkms.conf" ] || { echo "FAIL: dkms.conf not copied"; exit 1; }
echo "ok: source copy is clean ($(find "$T" -type f | wc -l) files)"

cd "$T"
echo "== make KVER=$TARGET_KVER =="
make "KVER=$TARGET_KVER" 2>&1 | grep -E "LD \[M\]|error|Error" || true
for m in aic_load_fw/aic_load_fw.ko aic8800_fdrv/aic8800_fdrv.ko; do
	[ -f "$m" ] || { echo "FAIL: $m not built"; exit 1; }
	echo "ok: $m built for $(modinfo -F vermagic "$m" | cut -d' ' -f1)"
done

make clean >/dev/null 2>&1
left=$(find . -name '*.ko' | wc -l)
[ "$left" -eq 0 ] || { echo "FAIL: $left .ko left after clean"; exit 1; }
echo "ok: clean"
