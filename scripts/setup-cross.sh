#!/usr/bin/env bash
# Extrai o cross-compiler localmente (sem sudo).
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
TARBALL=$(ls "$ROOT"/i386-elf-*.tar.xz 2>/dev/null | head -1)

mkdir -p "$ROOT/build/cross"

if [ -n "$TARBALL" ]; then
  tar -xf "$TARBALL" -C "$ROOT/build/cross" --strip-components=1
  echo "Cross-compiler instalado em build/cross/bin/"
elif [ -x /opt/cross/bin/i386-elf-g++ ]; then
  echo "Cross-compiler ja disponivel em /opt/cross/bin/"
else
  echo "Cross-compiler nao encontrado."
  echo "Use o Dev Container (.devcontainer/) ou baixe i386-elf-gcc."
  exit 1
fi
