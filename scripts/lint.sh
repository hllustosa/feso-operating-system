#!/usr/bin/env bash
# Executa clang-tidy nos fontes C++ do feSO.
# Frontend alinhado ao kernel i386; erros que o g++ -fpermissive aceita nao
# fazem o lint falhar — so achados reais das checks do .clang-tidy.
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

# Espelha o Makefile do kernel (alvo 32-bit + includes). -Dvolatile= evita o
# conflito C++ "metodo em objeto volatile" que o GCC -fpermissive engole.
KERNEL_ARGS=(
  --target=i386-pc-none-elf
  -std=c++11
  -w
  -O0
  -ffreestanding
  -fno-exceptions
  -fno-rtti
  -fno-builtin
  -Dvolatile=
  -include "$ROOT/scripts/lint_compat.hpp"
  -I"$ROOT"
  -I"$ROOT/hal"
  -I"$ROOT/kernel/include"
  -I"$ROOT/lib/include"
  -I"$ROOT/arch/x86/cpu"
  -I"$ROOT/arch/x86/interrupt"
  -I"$ROOT/arch/x86/boot"
  -I"$ROOT/kernel/adaptadores"
  -I"$ROOT/drivers/Console/include"
  -I"$ROOT/drivers/Fat/include"
  -I"$ROOT/drivers/Iso9660/include"
  -I"$ROOT/apps/Editor/include"
  -I"$ROOT/apps/Egauss/include"
)

HOST_ARGS=(
  -std=c++11
  -w
  -I"$ROOT"
  -I"$ROOT/lib/include"
)

# Retorna 1 so se houver warning/error de check do tidy (nao clang-diagnostic-*).
tidy_tem_achado_real() {
  local out="$1"
  echo "$out" | grep -E '(warning|error):' | grep -E '\[[-a-z0-9]+\]' \
    | grep -v 'clang-diagnostic-' >/dev/null 2>&1
}

FAILED=0
for f in "${FILES[@]}"; do
  rel="${f#"$ROOT"/}"
  echo "==> $rel"

  if [[ "$rel" == tests/host/* ]]; then
    ARGS=("${HOST_ARGS[@]}")
  else
    ARGS=("${KERNEL_ARGS[@]}")
  fi

  set +e
  OUT="$("$CLANG_TIDY" "${TIDY_ARGS[@]}" "$f" -- "${ARGS[@]}" 2>&1)"
  set -e
  printf '%s\n' "$OUT"

  if tidy_tem_achado_real "$OUT"; then
    FAILED=1
  fi
done

if [ "$FAILED" -ne 0 ]; then
  echo "Lint falhou."
  exit 1
fi

echo "Lint OK (${#FILES[@]} arquivos)."
