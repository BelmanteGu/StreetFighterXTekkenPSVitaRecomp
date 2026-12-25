#!/bin/bash
# Runs Nativ's Android toolchain setup reusing the NDK, SDK and JDK already on this machine
# (symlinked into ~/toolchains/ativ-android); builds only SDL3, zlib and FFmpeg, for arm64-v8a.
set -euo pipefail
A=$(cd "$(dirname "$0")/../nativ/runtime/platform/android" && pwd)
T=$(mktemp); trap 'rm -f "$T"' EXIT
sed -e '/^fetch "https:\/\/dl.google.com\//d' -e '/^fetch "https:\/\/github.com\/adoptium\//d' \
    -e 's/^ABIS=.*/ABIS="arm64-v8a"/' -e 's/^NDK=r30 .*/NDK=r28c/' \
    -e "s|^HERE=.*|HERE=$A|" "$A/setup-toolchain.sh" > "$T"
bash "$T"
