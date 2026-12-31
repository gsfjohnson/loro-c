#!/bin/sh
# Merges the macOS Rust archive into one object that exports only `loro_*`.
# Run by cmake/PrelinkMacos.cmake, which says why.
#
# usage: prelink-macos.sh <llvm-objcopy> <folder of its libLLVM> <in.a> <out.a>
set -eu
objcopy=$1
llvm_lib=$2
in=$3
out=$4

mkdir -p "$(dirname "$out")"
tmp=$(mktemp -d "$out.XXXXXX")
trap 'rm -rf "$tmp"' EXIT

arch=$(lipo -archs "$in")
sdk=$(xcrun --sdk macosx --show-sdk-version)
# The newest version stamped on any member: loro's own objects follow
# MACOSX_DEPLOYMENT_TARGET, while Rust's prebuilt std keeps its own, older one.
min=$(otool -l "$in" | awk '
    $1 == "cmd" { cmd = $2 }
    $1 == "minos" || ($1 == "version" && cmd == "LC_VERSION_MIN_MACOSX") { print $2 }
' | sort -t. -k1,1n -k2,2n | tail -1)

# The unwind tables name this symbol, and the linker of Xcode 14 and older cannot find it
# once it is local. So it stays exported, under a name no other Rust library has.
DYLD_FALLBACK_LIBRARY_PATH="$llvm_lib" "$objcopy" \
    --redefine-sym _rust_eh_personality=_loro_rust_eh_personality "$in" "$tmp/renamed.a"

xcrun ld -r -arch "$arch" -platform_version macos "$min" "$sdk" \
    -force_load "$tmp/renamed.a" -exported_symbol '_loro_*' -o "$tmp/loro_c_api.o"
xcrun libtool -static -o "$tmp/out.a" "$tmp/loro_c_api.o"
mv -f "$tmp/out.a" "$out"
