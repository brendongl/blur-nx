# blur-nx 1.2.0 on Switch 1: four-player split screen at 30 fps

This fork's Switch 1 build is upstream blur-nx 1.0.2 by ChanseyIsTheBest with changes aimed at four-player split
screen on a docked Switch: a guarded CPU boost from inside the game, a profile-guided (PGO) and link-time-optimised
(LTO) build, render-thread work ported from pgr4-nx, buttons by letter and the whole game unlocked. Everything not
listed here is upstream's; [README.md](../README.md) and [dist/switch/README.txt](../dist/switch/README.txt) still apply.

No game data is included. You make the game files with upstream's web installer from your own disc and title update 2.

## What changed

| Change | Where | Default |
|---|---|---|
| Docked CPU boost to 1785 MHz, asked for by the game through `clkrst` | `sdk/src/ui/switch_docked_boost.cpp` | On (docked only, guarded) |
| PGO profile for the in-place copies, trained on four-player split screen, built with LTO | `pgo-inplace/`, `app/CMakeLists.txt` | Used by the release build |
| No late snap at a 30 fps cap: a frame that ended late is not held back to the next refresh | `app/src/renut_engine/display_sync.cpp` (`blur_display_no_late_snap_multi`) | On |
| Render thread: command-list ends and submits moved to the command stage (pgr4-nx port 573), the swap-chain image taken on the CPU (port 643), a relaxed readiness hint with prefetch and a held state lock (port 572) | `app/src/renut_engine/gpu/backend/`, `app/thirdparty/plume/` | On |
| Face buttons by letter (A confirms, B goes back) | `input_xbox_layout` | `false` (upstream: `true`, by position) |
| Everything unlocked | `app/src/blur_unlock.cpp` (`blur_unlock_all`) | `true` in a new `blur.toml` |
| Docked picture: 720p 3D image, bicubic upscale to 1080p, no SMAA | `app/blur_switch.toml`, `app/blur_switch_defaults.toml` | Upstream: 972p, bilinear, SMAA |

### The docked CPU boost

The game raises the CPU from the stock 1020 MHz to **1785 MHz** only while **all** of these hold, and puts back the
rates it read before as soon as one fails:

- TV mode, with the game in focus;
- the charger reports full power and the battery is at **50 %** or more;
- the SoC is under **70 °C**. At the limit the CPU steps down one rung at a time (1785, 1683, 1581, 1428, 1224 MHz,
  at most one step every 4 s) and climbs back after 20 s at least 3 °C below it. At 73 °C, or past the last rung, it
  returns to stock until 6 °C below the limit;
- the game is busy: the system core under 30 % idle turns the boost on, above 50 % idle for 10 s turns it off, so
  menus and loading screens stay at the stock clock.

There is no voltage, memory or system-wide change, and nothing persists after the game exits: the system restores its
own clocks. Handheld mode is never boosted.

To turn it **off**, put an empty file named `no-docked-boost.flag` in `sdmc:/switch/blur-nx/`. It is checked every 5
seconds, so it works while the game runs; delete it to turn the boost back on.

To tune it, write `sdmc:/switch/blur-nx/boost.txt` with any of `cpu=1785 gpu=0 temp=70 battery=50` (MHz, MHz, °C,
percent; 0 = stock). A `gpu` rate below the stock 768 MHz holds the GPU there while boosted, which cuts heat. `ladder=0`
uses a plain on/off heat guard and `load=0` boosts in menus too. State changes are logged in `logs/boost.log`.

### Settings in an existing install

`blur.toml` is written only when it is missing, so an install from 1.0.2 keeps its old values. To get the new defaults,
delete `switch/blur-nx/blur.toml` (the game writes a new one), or change these lines yourself:

```toml
banjo_renut_render_height_docked = 720
banjo_renut_smaa = false
input_xbox_layout = false
blur_unlock_all = true
```

`blur_unlock_all = true` completes the career in the save when the game opens it: fan level 25, every event won, every
rival beaten, every sticker counter at its goal. Progress past those values is kept. It changes your save, and upstream
1.0.2 already keeps a backup of each save in `switch/blur-nx/save_backup/`. Set it to `false` to play the career
yourself.

## Results

All on a Switch 1, docked, with a 720p 3D image and the bicubic upscale, measured from the game's own 10-second frame
rate windows. **The players were driven by scripted virtual controllers; no physical-controller test yet.**

| Race | Players | Frame rate |
|---|---|---|
| Amboy | 4 | 30.1-30.5 (locked) |
| Barcelona, Catalan Climb | 4 | 25.8-30.3 |
| Brighton, Coastal Cruise | 4 | 24.0-30.5 |
| Barcelona Oval (career) | 1 | 30.0-30.5 |
| Upstream 1.0.2, any four-player race | 4 | 13-15 |

The heavy sections of Barcelona and Brighton are CPU-bound (game and render threads), not GPU-bound. On Amboy a 7.5
minute drive stayed at 1785 MHz with the SoC peaking at 68.7 °C.

Picture options measured on four-player Amboy: bicubic costs about 0.75 ms of GPU a frame and holds 30; SMAA at 720p
costs about 2.6 ms and is best left for one-player play; 864p is too heavy for four players.

## Installing

1. Open this fork's [web installer](https://brendongl.github.io/blur-nx-installer/), choose **Switch 1**, and make
   the package from your own disc and title update 2. It takes this fork's `blur-nx.nro` from the
   [v1.2.0 release](https://github.com/brendongl/blur-nx/releases/tag/v1.2.0).
2. Copy it to your SD card, as in the [README](../README.md#playing-it-on-the-switch). To update an install made with
   upstream's installer, replacing `switch/blur-nx/blur-nx.nro` with the release's is enough (keep `deko3d_shaders.bin`
   and the rest).
3. Start it from the forwarder upstream describes (Sphaira, **39-bit** address space), which gives the game four CPU
   cores. To build the NRO yourself instead, see below.

## Building

The release build is a Linux build with the ounce-devkit toolchain (devkitA64 GCC 16, libnx and deko3d), PGO and LTO.
Windows builds as upstream describes in [building.md](building.md) were not tried with these changes.

1. **Host code generator.** In `sdk/`: `cmake --preset linux-amd64 -DCMAKE_C_COMPILER=clang-21
   -DCMAKE_CXX_COMPILER=clang++-21 -DBLUR_HOST_NO_WAYLAND=ON -DSDL_X11_XTEST=OFF`, then
   `cmake --build --preset linux-amd64-release --target rexglue`.
2. **Your game.** Make `app/assets` point at a folder holding your `default.xex` and title update 2's `default.xexp`
   (the web installer's `game_root` has both).
3. **Code generation.** In `app/`: `../sdk/out/linux-amd64/Release/rexglue codegen renut_manifest.toml`, then from the
   root `python3 tools/post_codegen.py`. The output in `app/generated/` is derived from your game: never share it.
4. **Shader tools.** uam and SPIRV-Cross as in [building.md](building.md), and **DXC 1.8.2407** for Linux in
   `app/thirdparty/reblue-XenosRecomp/thirdparty/dxc-bin/{bin,lib}/x64/` (`dxc-linux`, `libdxcompiler.so`,
   `libdxil.so`). DXC 1.10 makes uam's register allocation fail on one host shader.
5. **Configure and build** (`DEVKITPRO` set to the devkitPro tree):

   ```sh
   cmake -S app -B app/out/switch1 -G Ninja -DCMAKE_BUILD_TYPE=Release \
     -DCMAKE_TOOLCHAIN_FILE=$PWD/tools/switch/cmake/switch-devkitA64.cmake -DREXSDK_DIR=$PWD/sdk \
     -DBANJO_RENUT_RELEASE_SHADERS=ON -DSASRT_HOT_IN_PLACE=ON -DBANJO_PGO=use \
     -DBANJO_SWITCH_LTO=ON -DBANJO_SWITCH_LTO_JOBS=2 \
     -DBANJO_DEKO3D_SPIRV_CROSS=/path/to/spirv-cross -DBANJO_DEKO3D_UAM=/path/to/uam \
     -DBANJO_GLSLANG_VALIDATOR=$(command -v glslangValidator)
   cmake --build app/out/switch1 -j 3
   ```

   Result: `app/out/switch1/renut.nro` (about 86 MB), to be copied as `blur-nx.nro`. Each generated file needs 2-3.5 GB
   of RAM to compile and the LTO link peaks near 8 GB, so keep `-j` low on a 16 GB machine.

`BANJO_RENUT_RELEASE_SHADERS=ON` builds an empty built-in shader table: the shaders come from the installer's
`deko3d_glsl.bin` beside the NRO. The profile in `pgo-inplace/` matches this tree; a change to code inlined into
`render/draw.cpp` needs a new profile (`BANJO_PGO=generate`, play, then `tools/pgo_merge.py`; see [building.md](building.md)).

## Known limits

- Only scripted virtual controllers were used in the tests. Four physical controllers have not been tried.
- Barcelona and Brighton dip to about 24-26 fps in their heaviest sections with four players.
- The boost needs a dock on a full-power charger; on weaker power it stays at stock clocks.
- Upstream's known issues still apply: online play needs Xbox LIVE and is not supported.
