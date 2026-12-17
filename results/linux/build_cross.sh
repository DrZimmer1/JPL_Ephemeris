#!/bin/sh
# Сборка с установленными GCC 14 cross и распакованными целевыми заголовками CPython.
set -eu
root=$(cd "$1" && pwd)
headers=$(cd "$2" && pwd) # py-i386/usr/include и py-arm64/usr/include внутри
work=$(mkdir -p "$3" && cd "$3" && pwd)
cd "$root"
for spec in 'i686-linux-gnu i386 i686 i386-linux-gnu' 'aarch64-linux-gnu arm64 aarch64 aarch64-linux-gnu'; do
    set -- $spec
    triplet=$1; arch=$2; processor=$3; tag=$4
    build="$work/build-$arch"; out="$work/$arch"
    mkdir -p "$out"
    # ----------------------------------------------------------------------
    # Общая библиотека и C consumer через штатный CMake.
    cmake -S . -B "$build" -DCMAKE_SYSTEM_NAME=Linux \
        -DCMAKE_SYSTEM_PROCESSOR="$processor" \
        -DCMAKE_C_COMPILER="$triplet-gcc-14" -DCMAKE_CXX_COMPILER="$triplet-g++-14" \
        -DCMAKE_BUILD_TYPE=Release -DJPL_BUILD_PYTHON=OFF -DBUILD_TESTING=ON
    cmake --build "$build" --parallel 4
    # ----------------------------------------------------------------------
    # CPython: только целевые заголовки, без линковки с host libpython.
    "$triplet-g++-14" -std=c++17 -O3 -fPIC -shared -ffp-contract=off \
        -DJPL_BUILD_SHARED -Iinclude -I"$headers/py-$arch/usr/include/python3.13" \
        -I"$headers/py-$arch/usr/include" bindings/python/module.cpp src/jpl_c.cpp \
        "$build/libjpl_core.a" -pthread -o "$out/_jpl_ephemeris.cpython-313-$tag.so"
    "$triplet-g++-14" -std=c++17 -O3 -ffp-contract=off -Iinclude \
        tests/acceptance/android/native_acceptance.cpp -L"$build" -ljpl_ephemeris \
        -Wl,-rpath,'$ORIGIN' -o "$out/native_acceptance"
    cp -L "$build/libjpl_ephemeris.so.1" "$out/libjpl_ephemeris.so.1"
    cp "$out/libjpl_ephemeris.so.1" "$out/libjpl_ephemeris.so"
    cp bindings/python/jpl_ephemeris.py include/jpl_c.h "$out/"
    cp "$build/c_abi_smoke" "$out/"
done
