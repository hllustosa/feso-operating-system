#!/usr/bin/env bash
set -euo pipefail

ISO="${1:-build/feso.iso}"
LOG="${2:-build/qemu.log}"
TIMEOUT="${3:-120}"

mkdir -p "$(dirname "$LOG")"
rm -f "$LOG"

timeout "$TIMEOUT" qemu-system-i386 \
    -cdrom "$ISO" \
    -m 128M \
    -serial stdio \
    -display none \
    -no-reboot \
    2>&1 | tee "$LOG" || true

if grep -q "TESTES_OK" "$LOG"; then
    echo "QEMU: testes de integracao passaram."
    exit 0
fi

echo "QEMU: TESTES_OK nao encontrado na serial."
exit 1
