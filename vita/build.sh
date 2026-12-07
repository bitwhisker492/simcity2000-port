#!/bin/sh
# Builds the PlayStation Vita package (build-vita/sc2k-vita.vpk).
# Needs VitaSDK (https://vitasdk.org) with $VITASDK set, plus cmake, make and git.
# First run: also builds SDL3 for the Vita and installs it into $VITASDK/arm-vita-eabi.
set -eu

: "${VITASDK:?VITASDK is not set: install VitaSDK first (https://vitasdk.org)}"
ROOT=$(cd "$(dirname "$0")/.." && pwd)
SDL_TAG=${SDL_TAG:-release-3.4.22}
JOBS=$(nproc 2>/dev/null || echo 4)

if [ ! -f "$VITASDK/arm-vita-eabi/lib/cmake/SDL3/SDL3Config.cmake" ]; then
    echo "== SDL3 ($SDL_TAG) for the Vita"
    rm -rf "$ROOT/build-sdl3" "$ROOT/.sdl3-src"
    git clone --depth 1 --branch "$SDL_TAG" https://github.com/libsdl-org/SDL.git "$ROOT/.sdl3-src"
    cmake -S "$ROOT/.sdl3-src" -B "$ROOT/build-sdl3" \
        -DCMAKE_TOOLCHAIN_FILE="$VITASDK/share/vita.toolchain.cmake" \
        -DCMAKE_INSTALL_PREFIX="$VITASDK/arm-vita-eabi" \
        -DCMAKE_BUILD_TYPE=Release -DSDL_TESTS=OFF -DSDL_EXAMPLES=OFF
    cmake --build "$ROOT/build-sdl3" -j "$JOBS"
    cmake --install "$ROOT/build-sdl3"
fi

echo "== SimCity 2000 port for the Vita"
cmake -S "$ROOT" -B "$ROOT/build-vita" \
    -DCMAKE_TOOLCHAIN_FILE="$VITASDK/share/vita.toolchain.cmake" \
    -DCMAKE_BUILD_TYPE=Release
cmake --build "$ROOT/build-vita" -j "$JOBS"
echo "== done: $ROOT/build-vita/sc2k-vita.vpk"
