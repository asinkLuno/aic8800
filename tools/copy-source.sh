#!/bin/bash
# Copy the driver sources (and nothing else) into a directory.
# Used by install.sh to stage the DKMS tree and by the tests to build a copy.
#
# Usage: tools/copy-source.sh <dest-dir>
set -eu
[ $# -eq 1 ] || { echo "usage: $0 <dest-dir>" >&2; exit 1; }
mkdir -p "$1"
tar -c --exclude=./.* --exclude=firmware --exclude='*.pdf' \
       --exclude='*.o' --exclude='*.ko' --exclude='*.cmd' --exclude='*.d' \
       --exclude='*.mod' --exclude='*.mod.c' --exclude='*.order' --exclude='*.symvers' \
       -C "$(dirname "$0")/.." . | tar -x -C "$1"
