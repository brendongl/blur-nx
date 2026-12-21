# blur-nx for Switch 2: build notes

The native Switch 2 (kaiHEN) build. What it changes, its results and how to install it: [docs/switch2.md](../docs/switch2.md).

## Graphics route: drako3d

- blur-nx draws through reNut on **plume's deko3d back end**. deko3d emits Maxwell (GM20B) methods and shaders; the
  Switch 2 GPU is Ampere (T239). Stock deko3d cannot drive it.
- **[ouncebrew/drako3d](https://github.com/ouncebrew/drako3d)** is deko3d for the Switch 2 GPU with the same public API
  (`deko3d.h` becomes `drako3d.h`). **[ouncebrew/uam2](https://github.com/ouncebrew/uam2)** compiles GLSL/SPIR-V to
  Switch 2 DKSH on the PC, and its `libuam2rt` (SPIR-V to DKSH on the console) replaces uam's runtime compiler.
- The same renderer family already runs this way in **[RAM-1EL/murasama](https://github.com/RAM-1EL/murasama)** (Metal
  Gear Rising, a port of mgr-nx-deko, which is built on ChanseyIsTheBest's sa2-nx base like blur-nx). Its Switch 2
  layer is the model for this one.
- OunceVK (Vulkan) was the alternative (blur-nx's PC build has plume's Vulkan back end), but it needs the SPIR-V shader
  cache from a PC build and is slower; not pursued.

## Toolchain

ounce-devkit's package repository has no drako3d or uam2 package yet, so they are built from source.

| Piece | Source | Result |
|---|---|---|
| devkitPro for Switch 2 | [ouncebrew/ounce-devkit](https://github.com/ouncebrew/ounce-devkit) (its Docker image; copy its `/opt/devkitpro` out) | `DEVKITPRO` (devkitA64 GCC 16, libounce, portlibs/switch2) |
| drakotools | ouncebrew/drakotools (meson) | `drakodef`, `drakomme` |
| drako3d | ouncebrew/drako3d, `make` (GPU_ARCH=ampere) | `lib/libdrako3d.a` |
| uam2 (PC) | ouncebrew/uam2 + Mesa 26.3 (meson; `LIBCLANG_PATH` and `CLANG_PATH` to clang 21, `b_ndebug=true`) | `build/source/uam2` |
| libuam2rt | uam2 with `-Druntime=true`, a meson cross file for the ounce-devkit tree, Rust std sysroot built with rustc 1.97.1 (1.99 fails on libc's `AT_FDCWD`) | `libuam2rt.a` |
| console glslang and SPIRV-Tools | `switch2/shaderkit/build.sh switch2` (from murasama) | `out/shaderkit-switch2/prefix` |
| SPIRV-Cross (PC) | KhronosGroup SPIRV-Cross 41c2648c | `out/deko3d_tools/spirv-cross-build/spirv-cross` |
| rexglue (host code generator) | this repository's `sdk`, preset `linux-amd64`, clang 21 | `sdk/out/linux-amd64/Release/rexglue` |
| DXC | DirectXShaderCompiler **1.8.2407** for Linux (1.10 makes uam's register allocation fail on `rectangle_list_gs`) | `switch2/tools/dxc-linux.sh` wraps it |

## Source changes

- SDK: murasama's Switch 2 layer, ported. `REX_PLATFORM_SWITCH2`; one 3 GB guest arena from the heap
  (`memory_switch2.cpp`, `xmemory.cpp/.h`, the physical-view fold in the codegen template);
  `exception_handler_switch2.cpp`; six cores; audren audio; no apm, clkrst, ts, sysclk or saltynx service calls (a
  service-manager lookup of a missing service wedges kaiHEN); a 1080p window; boot marks (`<nro folder>/boot.txt`).
- Renderer: plume's drako3d branch (`PLUME_DEKO3D_DRAKO`), GPU-uncached command memory, push-bound host textures (uam2
  has no bindless), the renderer's guest pointers folded for physical memory, no vi vsync thread, libnx's gpfifo wrap
  off, and its own DKSH cache (`deko3d_shaders_sw2_f*.bin`).
- Build: `switch2/cmake/switch2-devkitA64.cmake`, `switch2/build.sh`, and an empty built-in shader table
  (`switch2/empty_shader_cache_switch.cpp`): every game shader and its numbers come from the web installer's
  `deko3d_glsl.bin` (version 2) beside the NRO, made from your own files. No game data is in the NRO.
- Checks: `switch2/check-elf.sh`, `switch2/nand-guard.sh` and `switch2/svc-audit.sh` run on every ELF before `elf2nro`.
- Test aid: `input_net_pads_port` (`sdk/src/input/switch/net_pads_switch.cpp`), four network controllers for players
  1-4, so split screen can be driven without four physical pads. Off by default.
