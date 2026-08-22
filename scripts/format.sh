#!/usr/bin/env bash
# Formata ou verifica formatação de arquivos C/C++ com clang-format.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
CLANG_FORMAT="${CLANG_FORMAT:-clang-format}"
MODE="${1:-apply}"

if ! command -v "$CLANG_FORMAT" >/dev/null 2>&1; then
  echo "Erro: $CLANG_FORMAT nao encontrado. Instale clang-format ou use o Dev Container."
  exit 1
fi

mapfile -t FILES < <(
  find "$ROOT"/arch "$ROOT"/hal "$ROOT"/kernel "$ROOT"/lib "$ROOT"/drivers "$ROOT"/apps "$ROOT"/tests/host \
    -type f \( -name '*.cpp' -o -name '*.h' -o -name '*.hpp' \) \
    ! -name 'catch2.hpp' 2>/dev/null | sort
)

if [ "${#FILES[@]}" -eq 0 ]; then
  echo "Nenhum arquivo C++ encontrado."
  exit 0
fi

case "$MODE" in
  apply)
    "$CLANG_FORMAT" -i "${FILES[@]}"
    echo "Formatados ${#FILES[@]} arquivos."
    ;;
  check)
    FAILED=0
    for f in "${FILES[@]}"; do
      if "$CLANG_FORMAT" --dry-run --Werror "$f" >/dev/null 2>&1; then
        continue
      fi
      if ! diff -u "$f" <("$CLANG_FORMAT" "$f") >/dev/null 2>&1; then
        echo "Formato incorreto: ${f#"$ROOT"/}"
        FAILED=1
      fi
    done
    if [ "$FAILED" -ne 0 ]; then
      echo "Execute 'make format' para corrigir."
      exit 1
    fi
    echo "Formatacao OK (${#FILES[@]} arquivos)."
    ;;
  *)
    echo "Uso: $0 [apply|check]"
    exit 1
    ;;
esac
