#!/bin/bash
# blur-nx for the Switch 2 (kaiHEN): renut.nro through Renut's deko3d back end on drako3d, on Linux.
#
#   switch2/build.sh            configure (first time) and build app/out/switch2/renut.nro
#
# Needs (paths through the environment, defaults below):
#   DEVKITPRO   ounce-devkit's devkitPro tree (devkitA64, libounce, portlibs/switch2)
#   DRAKO3D     a drako3d checkout built with `make` (GPU_ARCH=ampere): lib/libdrako3d.a, include/drako3d.h
#   UAM2        uam2 (the PC shader compiler for drako3d, ouncebrew/uam2) for the host shaders
#   PYTHON      a Python 3 with xxhash and Pillow (default python3)
#   UAM2RT_LIB  libuam2rt.a (ouncebrew/uam2 built with -Druntime=true for the console), its uam2rt.h in ../include
# and, made once in this tree:
#   switch2/shaderkit/build.sh switch2     glslang + SPIRV-Tools for the console (out/shaderkit-switch2/prefix)
#   out/deko3d_tools/spirv-cross-build/spirv-cross   SPIRV-Cross for the PC
#   the code generation (rexglue codegen app/renut_manifest.toml, then tools/post_codegen.py), from your own game.
#
# The NRO is a release-shaders build (BANJO_RENUT_RELEASE_SHADERS): no game shader in it. It reads the web
# installer's deko3d_glsl.bin (version 2) beside it, made from your own files, and keeps its own Switch 2 DKSH
# cache (deko3d_shaders_sw2_f*.bin), apart from the Switch 1 NRO's deko3d_shaders.bin.
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/.." && pwd)
: "${DEVKITPRO:=/opt/devkitpro}"
: "${DRAKO3D:?set DRAKO3D to a built drako3d checkout}"
: "${UAM2:?set UAM2 to the uam2 executable}"
: "${UAM2RT_LIB:?set UAM2RT_LIB to libuam2rt.a}"
BUILD_DIR=${BUILD_DIR:-$ROOT/app/out/switch2}
JOBS=${JOBS:-3}  # the generated shards take up to ~3.5 GB each in cc1plus
export DEVKITPRO

if [ ! -f "$BUILD_DIR/CMakeCache.txt" ]; then
    cmake -S "$ROOT/app" -B "$BUILD_DIR" -G Ninja -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_TOOLCHAIN_FILE="$ROOT/switch2/cmake/switch2-devkitA64.cmake" \
        -DREXSDK_DIR="$ROOT/sdk" -DREXGLUE_BUILD_HOST_TOOLS=OFF \
        -DPYTHON_EXECUTABLE="${PYTHON:-$(command -v python3)}" -DPython3_EXECUTABLE="${PYTHON:-$(command -v python3)}" \
        -DBANJO_RENUT_RELEASE_SHADERS=ON -DRENUT_NXVIDEO=OFF \
        -DPLUME_DRAKO3D_LIB="$DRAKO3D/lib/libdrako3d.a" -DPLUME_DRAKO3D_INCLUDE="$DRAKO3D/include" \
        -DPLUME_UAM2RT_LIB="$UAM2RT_LIB" -DBANJO_DEKO3D_UAM="$UAM2" \
        -DBANJO_GLSLANG_VALIDATOR="${GLSLANG_VALIDATOR:-$(command -v glslangValidator)}" \
        ${CMAKE_EXTRA:-}
fi
cmake --build "$BUILD_DIR" -j "$JOBS" "$@"
ls -la "$BUILD_DIR"/renut.nro
