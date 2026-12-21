# blur-nx 1.2.0 on Switch 2: the native build (kaiHEN)

This fork builds blur-nx as native **Nintendo Switch 2** homebrew with
[ounce-devkit](https://github.com/ouncebrew/ounce-devkit) (libounce in place of libnx) and
[drako3d](https://github.com/ouncebrew/drako3d) (deko3d's API for the Switch 2's Ampere GPU), run from the Homebrew Menu
under kaiHEN. Docked it renders the full 1080p with SMAA and the game's 4x MSAA, and holds 30 fps in four-player split
screen (Barcelona with every player firing power-ups: 29.9 fps on average; short dips on big explosions come from the
render thread, not the GPU, so a lower resolution does not remove them). Build notes and the toolchain:
[switch2/README.md](../switch2/README.md).

No game data is included. This fork's [web installer](https://brendongl.github.io/blur-nx-installer/) (choose
**Switch 2**) makes the package from your own disc and title update 2, with this release's `blur-nx-sw2.nro`.

> [!WARNING]
> **Never start a Switch 1 NRO on a Switch 2**, including upstream's `blur-nx.nro`. On kaiHEN it gives a black screen
> and HOME stops responding until the console is restarted by hand.

## Status (21 December 2026)

| | |
|---|---|
| Boot, menus, career | Work. The attract scene, menus and races render with every shader (none missing). |
| Single player | Barcelona Oval: 30.00 fps in every 10 s window, GPU about 10 ms a frame. |
| Four-player split screen | Amboy: 30.00 fps in every window, GPU 10.7-12.3 ms. Barcelona (Gracia, Catalan Climb): 29.89-30.00, GPU 11.3-12.5 ms. All four viewports render. |
| Buttons by letter, everything unlocked | Work: A/B confirm and back, Y joins split screen, X opens the lobby settings; all 14 split-screen locations open. |
| Controllers | **Only scripted network controllers were used** (the `input_net_pads_port` test aid). Physical controllers have not been tried. |
| Frame rate cap | 30 (as on Switch 1). |

## What is different on Switch 2

- **Memory.** kaiHEN homebrew may use only some SVCs; mapping process memory is not among them, so the guest's views of
  physical memory cannot be mirrors as on a Switch 1. The guest's 4 GB space is one 3 GB arena from the heap
  (`sdk/src/core/memory_switch2.cpp`, `sdk/src/system/xmemory.cpp`), and the views at 0xC0000000 and 0xE0000000 fold
  onto the physical range at arena + 0xA0000000 by address arithmetic (0xE0000000 adds 0x1000), in the generated code
  (`sdk/resources/templates/codegen/pch_h.inja`), in the SDK and in the renderer's guest pointers.
- **The physical-view fold in Blur's own natives.** The hand-written natives translated addresses as `base + address`
  outside Windows. On Switch 2 those addresses landed past the arena: the game's shader microcode read back as zeros
  and the screen stayed black. They now apply the fold (`banjo::hot::Raw`, `app/src/cpu/banjo_hot_common.h`), and an
  address that still escapes the arena ends the run with a log line instead of corrupting the heap.
- **Renderer.** plume's deko3d back end on drako3d (`PLUME_DEKO3D_DRAKO`), uam2's runtime compiler for the console's
  shaders, push-bound host textures (uam2 has no bindless), GPU-uncached command memory, and its own DKSH cache
  (`deko3d_shaders_sw2_f*.bin`) beside the Switch 1's.
- **Pushed constants off** (`banjo_deko3d_push_constants = false`, Switch 2 only, in the built-in settings). With them
  on, Blur's glare chain (the bright pass and the streak passes after it) lit the whole picture and smeared horizontal
  bands across the lower half of every race. Switch 1 keeps them on.
- **Heap figures** come from libounce's heap (`heapGetFreeSize()`, `app/src/renut_engine/gpu/heap_room.h`); newlib's
  break reads 0 room there, and the memory governor released textures all the time.
- **Shaders.** uam2rt's glslang resource limits are filled for both linked glslang layouts, so four post-process pixel
  shaders that failed now compile.
- **No clock, temperature or system-applet service calls** (apm, clkrst, ts, sysclk, saltynx): a lookup of a missing
  service wedges kaiHEN. So the Switch 1's docked CPU boost is not in this build, and needs no guard.
- **Switch 1's render-thread ports** (pgr4-nx 572, 573, 643) and the no-late-snap change are compiled in but off by
  default here, so the build runs as it was measured.
- **Defaults** written to a new `blur.toml`: docked 3D image at 1080 (the most the build renders: the docked height
  is capped at 1080 and the output is 1920x1080) with SMAA and `msaa_level = 4` (Switch 1: 720 without either). A
  `blur.toml` from an earlier build keeps its values: delete it to get these. Buttons by
  letter, `blur_unlock_all = true`, the bicubic upscale. 

## Installing

1. Open the [web installer](https://brendongl.github.io/blur-nx-installer/), choose **Switch 2**, give it your disc and
   title update 2, and press **Create blur-nx-sw2.zip**.
2. Extract the zip to the root of the SD card. It makes `switch/blur-nx/` (the game files, the same as for a Switch 1)
   and `switch/blur-nx-sw2/` (`blur-nx-sw2.nro` and `deko3d_glsl.bin`). The Homebrew Menu shows one NRO per folder,
   and the build in `blur-nx-sw2/` reads the game files of `../blur-nx/` by itself. It writes its own `blur.toml`,
   saves, logs and shader cache in its folder. The package has no Switch 1 NRO: do not put upstream's `blur-nx.nro`
   anywhere the Homebrew Menu would offer it on the Switch 2.
3. Start it from the Homebrew Menu under kaiHEN opened from a game (hold R while starting a game), so it has the
   game's full memory. The first menus and races compile the console's shaders (kept in
   `deko3d_shaders_sw2_f*.bin`), so they can stutter briefly the first time.

To build the NRO yourself instead, see below.

## Building

1. Build the toolchain in [switch2/README.md](../switch2/README.md): ounce-devkit's devkitPro tree, drako3d, uam2,
   libuam2rt, the console's glslang (`switch2/shaderkit/build.sh switch2`), SPIRV-Cross and DXC 1.8.2407.
2. Generate the game's code from your own `default.xex` and title update 2's `default.xexp`, as in
   [switch1.md](switch1.md#building) steps 1-3 (the generated code is the same for both builds).
3. Build:

   ```sh
   DEVKITPRO=/path/to/ounce-devkit/devkitpro DRAKO3D=/path/to/drako3d UAM2=/path/to/uam2 \
   UAM2RT_LIB=/path/to/libuam2rt.a PYTHON=/path/to/python3-with-xxhash-and-pillow \
   JOBS=3 bash switch2/build.sh
   ```

   Result: `app/out/switch2/renut.nro` (about 90 MB). `switch2/check-elf.sh`, `switch2/nand-guard.sh` and
   `switch2/svc-audit.sh` check the ELF before `elf2nro`: no linked function that writes to the console's NAND or system
   storage, no `cntvct_el0` read, and no SVC kaiHEN does not allow. The only SVC
   left outside the allowed set is libnx's `tmemUnmap`, which is never reached (no transfer memory is mapped).

Each generated file needs 2-3.5 GB of RAM to compile: keep `JOBS` at 3 on a 16 GB machine.

## Known limits

- No physical-controller test yet: every run used scripted network controllers.
- No docked CPU boost on Switch 2 (it is not needed: 30 fps holds with the GPU at 10-12.5 ms).
- Online play needs Xbox LIVE and is not supported, as upstream.

## Credits

[blur-nx](https://github.com/ChanseyIsTheBest/blur-nx) by ChanseyIsTheBest (everything this builds on) ·
[ounce-devkit](https://github.com/ouncebrew/ounce-devkit), [drako3d](https://github.com/ouncebrew/drako3d) and
[uam2](https://github.com/ouncebrew/uam2) by ouncebrew · [murasama](https://github.com/RAM-1EL/murasama) by RAM-1EL (the
Switch 2 layer for this renderer family, the shader kit) ·
[blursave-editor](https://github.com/ZR1Legend/blursave-editor) by ZR1Legend (the save layout behind
`blur_unlock_all`, MIT).
