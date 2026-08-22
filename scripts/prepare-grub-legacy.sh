#!/usr/bin/env bash
# GRUB 0.97 boot sectors for feSO ISO (Multiboot + a.out kludge).
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
DEST="$ROOT/platform/grub/legacy"
MARKER="$DEST/stage2_eltorito"

if [ -f "$MARKER" ]; then
  exit 0
fi

mkdir -p "$DEST"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

wget -q "https://github.com/hllustosa/feso-operating-system/raw/master/GRUB/grub_files.tar.gz" \
  -O "$TMP/grub_files.tar.gz"
tar xzf "$TMP/grub_files.tar.gz" -C "$DEST"
echo "GRUB legacy instalado em platform/grub/legacy/"
