#!/bin/bash
# Compila el programa y los chips de Arduino para Windows, desde Linux.
# Uso: empaquetar/compilar-windows.sh <32|64> <carpeta de Qt para Windows>
set -euo pipefail
[ -x "${2:-}/bin/qmake" ] || { sed -n '3p' "$0"; exit 2; }
R="$(cd "$(dirname "$0")/.." && pwd)"; Q="$(cd "$2" && pwd)/bin/qmake"; J="${JOBS:-$(nproc)}"
mkdir -p "$R/build_win$1" "$R/plugins/avr/build_win$1" "$R/resources/qm"
cd "$R/build_win$1"; "$Q" ../build_XX/SimulIDE_Build.pro; make -j"$J"
cd "$R/plugins/avr/build_win$1"; "$Q" ../avr.pro; make -j"$J"
