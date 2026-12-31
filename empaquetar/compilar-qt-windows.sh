#!/bin/bash
# Compila Qt 5.15 para Windows desde el código fuente de Ubuntu. Se hace una sola vez.
# Uso: empaquetar/compilar-qt-windows.sh <32|64> <carpeta de trabajo>
# Deja el resultado en <carpeta>/qt-win<32|64>. Necesita "deb-src" activado y:
#   sudo apt install g++-mingw-w64-i686-posix g++-mingw-w64-x86-64-posix libz-mingw-w64-dev nsis dpkg-dev
set -euo pipefail
case "${1:-}" in 32) T=i686-w64-mingw32 ;; 64) T=x86_64-w64-mingw32 ;; *) sed -n '3,5p' "$0"; exit 2 ;; esac
mkdir -p "$2/fuentes"; W="$(cd "$2" && pwd)"; F="$W/fuentes"; O="$W/obra-win$1"; P="$W/qt-win$1"; J="${JOBS:-$(nproc)}"
for m in qtbase qtsvg qtserialport qtmultimedia; do
    ls -d "$F/$m"-opensource-src-*/ >/dev/null 2>&1 || (cd "$F" && apt-get source "$m-opensource-src")
done
dir() { ls -d "$F/$1"-opensource-src-*/ | head -1; }
# Ubuntu quita estos dos encabezados de su paquete
WT="$(dir qtbase)src/3rdparty/wintab"; mkdir -p "$WT"
for h in wintab.h pktdef.h; do
    [ -s "$WT/$h" ] || curl -sSfL -o "$WT/$h" "https://raw.githubusercontent.com/qt/qtbase/v5.15.2/src/3rdparty/wintab/$h"
done
mkdir -p "$O/qtbase"; cd "$O/qtbase"
"$(dir qtbase)configure" -prefix "$P" -xplatform win32-g++ -device-option CROSS_COMPILE=$T- -release -shared \
    -opensource -confirm-license -nomake examples -nomake tests -no-opengl -no-openssl -no-dbus -no-icu \
    -no-feature-sql -qt-zlib -qt-libpng -qt-libjpeg -qt-pcre -qt-freetype -qt-harfbuzz -no-pch -no-direct2d -no-directwrite
make -j"$J"; make install
for m in qtsvg qtserialport qtmultimedia; do
    mkdir -p "$O/$m"; cd "$O/$m"; "$P/bin/qmake" "$(dir $m)"; make -j"$J"; make install
done
