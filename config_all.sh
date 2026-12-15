#!/usr/bin/env bash
# Equivalente Linux de config_all.bat (requiere arm-none-eabi-gcc, newlib y cmake >= 3.21)
# En Debian/Raspberry Pi OS: sudo apt install gcc-arm-none-eabi libnewlib-arm-none-eabi cmake make
set -e
cd "$(dirname "$0")"
for t in F767 G031 G070; do
    mkdir -p "build/$t"
    cmake -S "$t" -B "build/$t" -G "Unix Makefiles"
done
