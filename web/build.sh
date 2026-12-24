#!/bin/sh
# Builds docs/stella.js and docs/stella.wasm. Needs Emscripten. usage: web/build.sh stella-7.0-src.tar.xz [jobs]
set -e
src=$(cd "$(dirname "$1")" && pwd)/$(basename "$1"); jobs=${2:-4}
cd "$(dirname "$0")/.."
mkdir -p build
export EMCC_CFLAGS=-fwasm-exceptions  # Stella uses C++ exceptions
[ -d build/stella-7.0 ] || tar xf "$src" -C build
# our one change to Stella: a web page has no threads, so its background timer (for tidying its log and input after a reset) never starts
perl -pi -e 's/^  if \(!worker\.joinable\(\)\)$/  if (false)/' build/stella-7.0/src/common/TimerManager.cxx
core=build/stella-7.0/src/os/libretro
emmake make -C $core -j"$jobs" platform=emscripten
cp $core/stella_libretro_emscripten.bc build/stella.a
em++ -O3 -std=c++20 -I$core web/stella_web.cpp build/stella.a -o docs/stella.js \
  -sMODULARIZE -sEXPORT_NAME=createStella -sALLOW_MEMORY_GROWTH -sENVIRONMENT=web,node -sFILESYSTEM=1 \
  -sEXPORTED_FUNCTIONS=_web_load,_web_frame,_web_power,_web_pixels,_web_width,_web_height,_web_ram,_malloc,_free -sEXPORTED_RUNTIME_METHODS=HEAPU8
