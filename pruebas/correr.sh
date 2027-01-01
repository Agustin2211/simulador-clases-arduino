#!/bin/bash
# Corre todas las pruebas. Uso: pruebas/correr.sh [ruta del programa]
# Termina con error si alguna falla, no corre o el programa informa un problema al cargar.
set -u
AQUI="$(cd "$(dirname "$0")" && pwd)"
PROG="${1:-$(ls "$AQUI"/../build_XX/executables/*/simulador 2>/dev/null | head -1)}"
[ -x "$PROG" ] || { echo "No encuentro el programa. Compilalo primero."; exit 2; }
TMP="$(mktemp -d)"; trap 'rm -rf "$TMP"' EXIT
export HOME="$TMP" XDG_DATA_HOME="$TMP/datos" XDG_CONFIG_HOME="$TMP/config" QT_QPA_PLATFORM="${QT_QPA_PLATFORM:-offscreen}"

correr() { timeout 120 "$PROG" -test "$1" > "$2" 2>&1; }

python3 "$AQUI/generar.py" "$TMP/circuitos" || exit 2
total=$(ls "$TMP/circuitos"/*.sim2 | wc -l)
correr "$TMP/circuitos" "$TMP/log"; rc=$?
corridas=$(grep -c '^Testing' "$TMP/log")
if [ $rc -ne 0 ] || [ "$corridas" -ne "$total" ] || grep -qE 'ERROR|No tests in' "$TMP/log"; then
    grep -E 'ERROR|failed|No tests|\.sim2' "$TMP/log"; echo "FALLÓ (código $rc, $corridas de $total)"; exit 1
fi

# Control: se falsea el último valor de cada tabla; tienen que fallar todas
cp -r "$TMP/circuitos" "$TMP/falsos"
python3 - "$TMP/falsos" <<'PY'
import pathlib, re, sys
for f in pathlib.Path(sys.argv[1]).glob("*.sim2"):
    s = f.read_text()
    f.write_text(re.sub(r'(Truth="[^"]*?)([0-9a-f]+),"', lambda m: f'{m[1]}{int(m[2], 16) ^ 1:x},"', s, count=1))
PY
correr "$TMP/falsos" "$TMP/log2"
fallas=$(grep -oE '^[0-9]+ Tests failed' "$TMP/log2" | cut -d' ' -f1)
[ "${fallas:-0}" -eq "$total" ] || { echo "FALLÓ: con valores falsos debían fallar $total y fallaron ${fallas:-0}"; exit 1; }
echo "BIEN: $total circuitos correctos. Control: con valores falsos fallan los $total."

python3 -B "$AQUI/explicar.py" "$PROG" "$TMP/explicar" || { echo "FALLÓ: herramientas para explicar"; exit 1; }
