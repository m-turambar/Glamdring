#!/usr/bin/env bash
# Equivalente Linux de build_all.bat. Sin argumentos compila F767, G031 y G070;
# o pasa los targets deseados, p. ej. ./build_all.sh G031
set -e
cd "$(dirname "$0")"
targets=("$@")
[ ${#targets[@]} -eq 0 ] && targets=(F767 G031 G070)
for t in "${targets[@]}"; do
    make --silent -j"$(nproc)" --directory="build/$t"
done
