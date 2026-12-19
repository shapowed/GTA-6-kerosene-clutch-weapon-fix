#!/bin/sh
# Builds ClutchNoGun.asi into dist/ (Windows x64 DLL) with Zig's clang.
# Needs: zig (or `pip install ziglang`), and a checkout of Kerosene (https://github.com/ACDevkit/Kerosene, MIT):
# KEROSENE=/path/to/Kerosene
set -e
KEROSENE=${KEROSENE:-../Kerosene}
ZIG=${ZIG:-"python3 -m ziglang"}
mkdir -p dist build
$ZIG dlltool -m i386:x86-64 -d "$KEROSENE/sdk/vicehook/ViceHook.def" -l build/libvicehook.a
$ZIG c++ -target x86_64-windows-gnu -shared -O2 -std=c++20 -I"$KEROSENE/include" -I"$KEROSENE/sdk/vicehook/inc" \
    clutch-no-gun/clutch_no_gun.cpp build/libvicehook.a -luser32 -o dist/ClutchNoGun.asi
echo "built dist/ClutchNoGun.asi"
