#!/bin/bash
# Arma paquete/simulador_<versión>_amd64.deb con lo ya compilado.
set -euo pipefail
RAIZ="$(cd "$(dirname "$0")/.." && pwd)"; VERSION="${1:-0.3.0}"
PROG="$(ls "$RAIZ"/build_XX/executables/*/simulador)"
AVR="$RAIZ/plugins/avr/build/bin/libavr.so"
T="$(mktemp -d)"; trap 'rm -rf "$T"' EXIT; chmod 755 "$T"
P="$T/simulador"; L="$P/usr/lib/simulador"; S="$P/usr/share"
install -Dsm755 "$PROG" "$L/simulador"
install -Dsm644 "$AVR" "$L/componentes/AVR/libavr.so"
mkdir -p "$P/usr/bin" "$P/DEBIAN"; ln -s ../lib/simulador/simulador "$P/usr/bin/simulador"
install -Dm644 "$RAIZ/empaquetar/simulador.desktop" "$S/applications/simulador.desktop"
install -Dm644 "$RAIZ/empaquetar/simulador.xml" "$S/mime/packages/simulador.xml"
install -Dm644 "$RAIZ/resources/icons/simulide.png" "$S/pixmaps/simulador.png"
mkdir -p "$S/doc/simulador" "$S/simulador/ejemplos"; cp "$RAIZ"/ejemplos/* "$S/simulador/ejemplos/"
cp "$RAIZ/COPYING" "$RAIZ/copyright.txt" "$RAIZ/resources/fonts/Lexend-OFL.txt" "$S/doc/simulador/"
cp "$RAIZ/empaquetar/LEEME" "$S/doc/simulador/LEEME"
find "$S" -type f -exec chmod 644 {} +; find "$P" -type d -exec chmod 755 {} +

mkdir -p "$T/debian"; printf 'Source: simulador\n\nPackage: simulador\nArchitecture: amd64\n' > "$T/debian/control"
DEPS="$(cd "$T" && dpkg-shlibdeps -O --ignore-missing-info "$L/simulador" "$L/componentes/AVR/libavr.so" 2>/dev/null | sed -n 's/^shlibs:Depends=//p')"
[ -n "$DEPS" ] || { echo "No pude calcular las dependencias"; exit 1; }
cat > "$P/DEBIAN/control" <<C
Package: simulador
Version: $VERSION
Architecture: amd64
Maintainer: Simulador para clases <noreply@example.com>
Installed-Size: $(du -sk "$P/usr" | cut -f1)
Depends: $DEPS, libqt5multimedia5-plugins, qttranslations5-l10n
Section: electronics
Priority: optional
Description: Simulador de circuitos para clases
 Compuertas, flip-flops y Arduino. Basado en SimulIDE (AGPL-3.0).
C
mkdir -p "$RAIZ/paquete"
dpkg-deb --root-owner-group --build "$P" "$RAIZ/paquete/simulador_${VERSION}_amd64.deb"
