#!/bin/bash
# Download the AIC8800 firmware blobs into firmware/ (they are NOT in git).
#
# The vendor driver tarball ships these as plain .bin files next to the source.
# This repo only tracks source, so they are fetched on demand.
#
# Usage: bash tools/fetch-firmware.sh [aic8800DC|aic8800D80 ...]
set -eu

UPSTREAM_REPO="hoanhxlyn/aic8800-nix"   # public mirror of the vendor package
UPSTREAM_REF="main"

REPO_DIR="$(cd "$(dirname "$0")/.." && pwd)"
DEST="$REPO_DIR/firmware"

[ $# -gt 0 ] || set -- aic8800DC aic8800D80

command -v gh >/dev/null || { echo "gh is required (pacman -S --needed github-cli)" >&2; exit 1; }
command -v python3 >/dev/null || { echo "python3 is required" >&2; exit 1; }

TREE="$(mktemp)"
trap 'rm -f "$TREE" "$TREE.list"' EXIT
echo "fetching file list from $UPSTREAM_REPO@$UPSTREAM_REF ..."
gh api "repos/$UPSTREAM_REPO/git/trees/$UPSTREAM_REF?recursive=1" > "$TREE"

for dir in "$@"; do
	echo
	echo "== $dir =="
	mkdir -p "$DEST/$dir"

	python3 - "$TREE" "$dir" > "$TREE.list" <<'PY'
import json, sys
tree = json.load(open(sys.argv[1]))
dir_ = sys.argv[2]
for t in tree.get("tree", []):
    p = t.get("path", "")
    if t.get("type") == "blob" and p.startswith("fw/%s/" % dir_):
        print(p.split("/", 2)[2])
PY

	if [ ! -s "$TREE.list" ]; then
		echo "  !! upstream has no fw/$dir -- skipped" >&2
		continue
	fi

	while read -r f; do
		gh api "repos/$UPSTREAM_REPO/contents/fw/$dir/$f?ref=$UPSTREAM_REF" \
			--jq '.content' | base64 -d > "$DEST/$dir/$f"
		printf '  %-38s %8s bytes\n' "$f" "$(stat -c%s "$DEST/$dir/$f")"
	done < "$TREE.list"
done

echo
echo "firmware ready in $DEST"
echo "install it with: sudo bash tools/install-firmware.sh"
