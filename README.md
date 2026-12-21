# KOF XI Atomiswave — PC port

A native PC port of **The King of Fighters XI** (Atomiswave, 2005): the arcade game recompiled to run on Windows, Mac and the Steam Deck, with rollback netplay, training tools and replays. It is not an emulator: the game's own code runs as a native program, with the same fight logic as the arcade board.

<!-- docs/img/hero.png: see docs/img/SCREENSHOTS.md -->

| Platform | Download |
|---|---|
| Windows 10 / 11 (x64) | `KOFXI_<version>_Windows_x64.zip` |
| Mac (Apple Silicon, macOS 26 or later) | `KOFXI_<version>_macOS_arm64.zip` |
| Steam Deck and Linux x86-64 | `KOFXI_<version>_Linux_x86_64.AppImage` |

All three play together online. You need your own **kofxi.zip**, the Atomiswave set of the game (the same one Flycast and MAME use): the port does not include the game's data.

## Quick start

Download the latest version from [Releases](https://github.com/LetramChi/kofxi-port/releases/latest).

- **Windows:** unzip it and open **KOFXI.exe**. The first time it asks for your kofxi.zip and prepares the game in a few seconds.
- **Mac:** unzip it, copy kofxi.zip into **roms** and double-click **KOF_XI.command**. The first time, allow it in **System Settings → Privacy & Security**.
- **Steam Deck / Linux:** put the AppImage in a folder of its own with a **roms** folder next to it holding kofxi.zip, make it executable and open it. **Add to Steam** to play in Game Mode.

**F1** (or **Guide** on a gamepad) opens the menu. Step by step for each system: [Manual → Getting started](docs/MANUAL.md#getting-started).

## Features

| | |
|---|---|
| **Netplay** | Rollback netcode on your network or over the internet with a 6-character match code: no VPN and no ports to open. **Create Match**, **Join Match** or **Watch a Match** (spectators, beta). Sets **FT3, FT5, FT10** or casual, with a SET OVER screen and **NEW SET** without leaving the session; **BACK TO SELECT** if someone picked the wrong character. Quick chat, your record against each opponent, a session summary, and text files for OBS. Everyone plays with the same board settings. [More](docs/MANUAL.md#netplay) |
| **Training** | Frame meter, hitboxes (with projectiles), slow motion, pause and frame step, combo damage and stun. [More](docs/MANUAL.md#training) |
| **Practice** | Dummy with guard, stance and reversals, 4 recording slots, a training point, and **TAKE OVER** from any moment of a replay. [More](docs/MANUAL.md#practice) |
| **Replays** | Every fight saved by itself (optional), netplay sets grouped together, with rewind, frame step, speed and NEXT KO. Replays from older versions keep working. [More](docs/MANUAL.md#replays) |
| **Picture** | 16:9 with the game in the middle and side panels (names, teams, input history), or 4:3 with only the game; SHARP, SHARP+, SMOOTH and CRT looks. [More](docs/MANUAL.md#picture-and-window) |
| **Latency** | The controls are read right before each frame (5–7 ms on this PC side), with optional run-ahead offline; an on-screen **LATENCY** readout in colour. [More](docs/MANUAL.md#performance) |
| **Controls** | Keyboard and gamepads for each player, quick remap, controller test, opposite directions (SOCD) for leverless controllers, and gamepads that keep their side when they reconnect. [More](docs/MANUAL.md#keys-and-controls) |
| **Arcade board** | Free play or coins, the board's TEST menu, and the board's settings (area, language, difficulty, blood) as on the real machine. [More](docs/MANUAL.md#the-menu-f1) |
| **Updates** | A notice when a new version is out; **UPDATE NOW** installs it by itself on Windows and with the AppImage. [More](docs/MANUAL.md#updating) |

## Documentation

- [Manual](docs/MANUAL.md): installing, the menu, keys, picture, training, practice, replays, netplay, updating, files and troubleshooting.
- [Building](docs/BUILDING.md): building from the source on Windows, macOS and Linux, and packaging a release.
- [Changelog](CHANGELOG.md): what changed in each version.

The source code is in [`source/`](source/), and each release attaches it as `kofxi-port-source-<version>.zip`. Licenses of the components are in [`licenses/`](licenses/).

## Reporting problems

In the game, **F1 → System → Report a Problem** makes the report and opens the issue page for you. Or open an [issue](https://github.com/LetramChi/kofxi-port/issues) saying what you were doing, with `logs/startup.log` and `logs/last_session.log` from the game folder (and `logs/crash.dmp` if the game closed by itself). For a netplay desync, attach the session files from `logs/red` of both PCs. See [Troubleshooting](docs/MANUAL.md#troubleshooting).

## Credits

Built on DreamRecomp (the recompiler and runtime), GekkoNet (rollback netcode), SDL3 and Vulkan. The King of Fighters XI is © SNK; this project is not affiliated with SNK or SEGA.
