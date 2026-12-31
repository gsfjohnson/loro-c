#!/bin/sh
# Fails if the macOS archive exports anything but `loro_*` (see cmake/PrelinkMacos.cmake).
# usage: check_macos_exports.sh <libloro_c_api.a>
# --no-llvm-bc: Apple's nm cannot read the bitcode that a newer Rust embeds.
exports=$(nm --no-llvm-bc -gU "$1" | awk 'NF == 3 { print $3 }')
if [ -z "$exports" ]; then
    echo "no exported symbols found in $1"
    exit 1
fi
other=$(echo "$exports" | grep -v '^_loro_')
if [ -n "$other" ]; then
    echo "exported, but not loro_*:"
    echo "$other" | head -20
    exit 1
fi
