#!/usr/bin/env bash
# Executa clang-tidy nos fontes C++ do feSO.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
CLANG_TIDY="${CLANG_TIDY:-clang-tidy}"
FIX="${FIX:-0}"

if ! command -v "$CLANG_TIDY" >/dev/null 2>&1; then
  echo "Erro: $CLANG_TIDY nao encontrado. Instale clang-tidy ou use o Dev Container."
  exit 1
fi

mapfile -t FILES < <(
  find "$ROOT"/arch "$ROOT"/hal "$ROOT"/kernel "$ROOT"/lib "$ROOT"/drivers "$ROOT"/apps "$ROOT"/tests/host \
    -type f -name '*.cpp' 2>/dev/null | sort
)

if [ "${#FILES[@]}" -eq 0 ]; then
  echo "Nenhum arquivo .cpp encontrado."
  exit 0
fi

TIDY_ARGS=(--config-file="$ROOT/.clang-tidy")
if [ "$FIX" = "1" ]; then
  TIDY_ARGS+=(--fix --fix-errors)
fi

COMPILER_ARGS=(
  -std=c++11
  -Wall
  -Wextra
  -ffreestanding
  -fno-exceptions
  -fno-rtti
  -fno-builtin
  -I"$ROOT"
  -I"$ROOT/hal"
  -I"$ROOT/kernel/include"
  -I"$ROOT/lib/include"
  -I"$ROOT/arch/x86/cpu"
  -I"$ROOT/arch/x86/interrupt"
  -I"$ROOT/arch/x86/boot"
  -I"$ROOT/kernel/adaptadores"
)

FAILED=0
for f in "${FILES[@]}"; do
  rel="${f#"$ROOT"/}"
  echo "==> $rel"
  if ! "$CLANG_TIDY" "${TIDY_ARGS[@]}" "$f" -- "${COMPILER_ARGS[@]}"; then
    FAILED=1
  fi
done

if [ "$FAILED" -ne 0 ]; then
  echo "Lint falhou."
  exit 1
fi

echo "Lint OK (${#FILES[@]} arquivos)."
