#!/bin/bash
# Arma paquete/Simulador-<versión>-Windows.exe con lo ya compilado para 32 y 64 bits.
# Uso: empaquetar/crear-instalador-windows.sh <Qt de 32 bits> <Qt de 64 bits> [versión]
set -euo pipefail
R="$(cd "$(dirname "$0")/.." && pwd)"; V="${3:-0.3.0}"
T="$(mktemp -d)"; trap 'rm -rf "$T"' EXIT
armar() { # bits, Qt, compilador
    local D="$T/win$1" Q="$2" C="$3" nuevas=1
    mkdir -p "$D/componentes/AVR" "$D/translations" "$D/licencias"
    cp "$R"/build_win$1/executables/*/simulador.exe "$D/"
    cp "$R/plugins/avr/build_win$1/bin/avr.dll" "$D/componentes/AVR/"
    for p in platforms/qwindows styles/qwindowsvistastyle imageformats/qsvg imageformats/qjpeg imageformats/qgif \
             iconengines/qsvgicon audio/qtaudio_windows; do
        mkdir -p "$D/$(dirname $p)"; cp "$Q/plugins/$p.dll" "$D/$p.dll"
    done
    printf '[Paths]\nPrefix = .\nPlugins = .\nTranslations = translations\n' > "$D/qt.conf"
    cp /usr/share/qt5/translations/qtbase_{es,en}.qm "$D/translations/"
    # Bibliotecas que necesita cada archivo, hasta que no falte ninguna. Las que no están acá son de Windows.
    local origen=("$Q/bin" "$(dirname "$($C-g++-posix -print-file-name=libstdc++-6.dll)")" "/usr/$C/lib")
    while [ $nuevas = 1 ]; do nuevas=0
        for dll in $(find "$D" -name '*.dll' -o -name '*.exe' | xargs "$C-objdump" -p | sed -n 's/^\s*DLL Name: //p' | sort -u); do
            [ -e "$D/$dll" ] && continue
            for o in "${origen[@]}"; do [ -e "$o/$dll" ] && { cp "$o/$dll" "$D/"; nuevas=1; break; }; done
        done
    done
    find "$D" -name '*.dll' -o -name '*.exe' | xargs "$C-strip" --strip-unneeded
    cp -r "$R/ejemplos" "$D/ejemplos"
    cp "$R/COPYING" "$R/copyright.txt" "$R/resources/fonts/Lexend-OFL.txt" "$D/licencias/"
    cp /usr/share/common-licenses/LGPL-3 "$D/licencias/Qt-LGPL-3.txt"; cp /usr/share/common-licenses/GPL-3 "$D/licencias/GPL-3.txt"
    sed 's/$/\r/' "$R/empaquetar/LEEME-windows.txt" > "$D/LEEME.txt"
}
armar 32 "$1" i686-w64-mingw32
armar 64 "$2" x86_64-w64-mingw32
mkdir -p "$R/paquete"
makensis -V2 -INPUTCHARSET UTF8 -DVERSION="$V" -DORIGEN="$T" -DICONO="$R/resources/icons/simulide.ico" \
    -DSALIDA="$R/paquete/Simulador-$V-Windows.exe" "$R/empaquetar/instalador.nsi"
ls -l "$R/paquete/Simulador-$V-Windows.exe"
