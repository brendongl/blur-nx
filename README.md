<p align=center><img src="tools/switch/icon/blur_icon.jpg" alt="Blur" width="256" height="256"></p>

<h1 align=center>Blur: Nintendo Switch port</h1>

<p align=center><b>blur-nx 1.2.0 (Switch 1 and Switch 2)</b> · <a href="https://brendongl.github.io/blur-nx-installer/">web installer</a> · <a href="https://github.com/brendongl/blur-nx/releases/tag/v1.2.0">release</a> · upstream: <a href="https://github.com/ChanseyIsTheBest/blur-nx">ChanseyIsTheBest/blur-nx</a></p>

> [!TIP]
> **Install it with the web installer: https://brendongl.github.io/blur-nx-installer/**
>
> Pick **Switch 1** or **Switch 2** on the page, then give it your own disc and title update 2. It makes the package in
> your browser and takes the matching NRO from the [v1.2.0 release](https://github.com/brendongl/blur-nx/releases/tag/v1.2.0)
> (`blur-nx.nro` for Switch 1, `blur-nx-sw2.nro` for Switch 2). **Never start the Switch 1 NRO on a Switch 2.**

An unofficial port of the Xbox 360 game **Blur** (Bizarre Creations, 2010), made by static recompilation with
[ReXGlue](https://github.com/rexglue/rexglue-sdk) and drawn by [reNut](https://github.com/masterspike52/reNut)'s
renderer on deko3d. No emulator. Built on
[renut_nx_ultimate_base](https://github.com/ChanseyIsTheBest/renut_nx_ultimate_base); there is a PC build too.

This repository contains no game files. You need your own copy of the game: the Xbox 360 disc and its title update 2.

> [!IMPORTANT]
> **No game data is included, and none ever will be.** You need your own Xbox 360 disc of Blur and its title update 2.
> The web installer and the build read your files on your own computer; what they produce is yours alone and must not
> be shared.

> [!NOTE]
> **This fork (branch `sw1-sw2`)** is ChanseyIsTheBest's blur-nx 1.0.2 with four-player split screen at 30 fps as the
> goal, on **Switch 1** and as a native **Switch 2** (kaiHEN) build:
> - **Switch 1** ([docs/switch1.md](docs/switch1.md)): a guarded docked CPU boost to 1785 MHz (70 °C heat guard, 50 %
>   battery floor, off with `no-docked-boost.flag`), a PGO + LTO build and render-thread ports from pgr4-nx. Four
>   players: 24-30.5 fps (Amboy locked at 30) where 1.0.2 ran at 13-15.
> - **Switch 2** ([docs/switch2.md](docs/switch2.md)): built with ounce-devkit and drako3d; 30 fps in four-player split
>   screen at 1080p with SMAA and 4x MSAA.
> - **Both:** face buttons by letter (`input_xbox_layout = false`), everything unlocked (`blur_unlock_all = true`, with
>   blursave-editor's save layout), a bicubic upscale.
>
> Tested with scripted virtual controllers only, not yet with physical ones. Everything else here is upstream blur-nx
> by ChanseyIsTheBest.

## Playing it on the Switch

1. Open the web installer: **https://brendongl.github.io/blur-nx-installer/** (this fork's, with a Switch 1 / Switch 2
   choice; upstream's Switch 1 page is https://chanseyisthebest.github.io/blur-nx-installer/).
2. Choose your console, give it your disc image or extracted folder, then title update 2 (its Xbox 360 package or
   extracted folder), and press **Create blur-nx.zip** (Switch 1) or **Create blur-nx-sw2.zip** (Switch 2). It all
   runs in your browser.
3. If you have an older blur-nx, delete its `switch/blur-nx/game_root` folder. Extract the zip to the root of your SD
   card.
4. **Switch 1:** in **Sphaira**, find Blur, press **X**, choose **Install Forwarder**, set **Address Space** to
   **39-bit**, choose **Create Forwarder**, and start the game from the Home Screen.
   **Switch 2:** open kaiHEN's Homebrew Menu from a game (hold **R** while starting a game) and start
   **Blur (Switch 2)** (`switch/blur-nx-sw2/blur-nx-sw2.nro`). Never start a Switch 1 NRO on a Switch 2: it hangs HOME
   until the console is restarted by hand. More in [docs/switch2.md](docs/switch2.md).

Features:

- Plays on the console: menus, career and races with all the game's effects (motion blur, bloom, glow, reflections).
- 30 fps most of the time at stock clocks.
- Four CPU cores when started from the forwarder.
- Game menu (hold **A+B+X+Y+L+R**): settings, the game's achievements and each player's controls.
- Options in `switch/blur-nx/blur.toml`: language, frame rate cap, handheld and docked resolutions, SMAA, MSAA,
  four-core mode, button layout and the menu's look. Everything else is built into the NRO (`app/blur_switch.toml`).
- Smaller game files (1.0.1): the installer packs the level files (LZ4 and ZXC), re-encodes the movies to H.265 for
  the Switch's video decoder and the streamed music to Opus (Chrome or Edge): 5.4 GB to about 4.2 GB.
- Saves are safe from a crash: a save is set aside while the game writes it again and comes back by itself if the
  game closes in between, and a copy of each is kept in `switch/blur-nx/save_backup/` (1.0.2).
- No log in normal play; a crash writes `switch/blur-nx/logs/rex/rex_crash.log`.

Known issues:

- Split-screen multiplayer is not tested.
- Online play needs Xbox LIVE and is not supported.

Bug reports: add `log_level = "info"` at the top of `switch/blur-nx/blur.toml`, play until the problem happens and
send the `switch/blur-nx/logs/` folder. The player's guide (SD layout, settings, game menu) is
[dist/switch/README.txt](dist/switch/README.txt).

## Building

See [docs/building.md](docs/building.md) (the base's guide). More:

- [docs/blur-notes.md](docs/blur-notes.md): this game (decisions, code generation, game fixes, the renderer)
- [docs/progress-log.md](docs/progress-log.md): the work in order
- [docs/hand-and-machine-optimising-guide.md](docs/hand-and-machine-optimising-guide.md), [docs/optimising-functions.md](docs/optimising-functions.md): the hot-function method
- [docs/off-by-default.md](docs/off-by-default.md): the base's fixes that are off, and why
- [docs/base-README.md](docs/base-README.md), [docs/ultimate-fixes.md](docs/ultimate-fixes.md): the base this port is built on

## Credits and license

- **reNut** by masterspike52: the renderer. Its author permits reuse in these ports.
- **renut_nx_ultimate_base** and the ports its fixes come from (katamari-nx, banjo-nx, sa2-nx, rr6-nx, sasrt-nx,
  kameo-nx and the others); **banjo-nx** for the renderer's adaptation and the method docs.
- **ReXGlue** for the recompiler and SDK; **NetherSX2_nx** by NaGaa95 (the four-core layout, MIT), **battd_nx** (the
  GPU arena), **bejeweled3-nx** and the **Zuma** ports (the hot-function method).

[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) has the full list and each project's license. GPL-3.0 where the sources are ([LICENSE](LICENSE)).

Blur is a trademark of Activision Publishing, Inc.; the icon artwork is © Activision. This project is not affiliated
with or endorsed by Activision, Bizarre Creations, Microsoft or Nintendo.
