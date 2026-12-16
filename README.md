# KOF XI Atomiswave — PC port

Native port of The King of Fighters XI (Atomiswave), recompiled with DreamRecomp, with rollback netplay (GekkoNet).

<!-- docs/img/hero.png: see docs/img/SCREENSHOTS.md -->

| Platform | Status |
|---|---|
| Windows x64 | Available |
| macOS (Apple Silicon, macOS 26 or later) | Available |
| Steam Deck and Linux x86-64 (AppImage) | Available |

You need your own **kofxi.zip**, the Atomiswave set of the game (the same one Flycast and MAME use). The port does not include the game's data.

## Quick start

Download the latest version from the [Releases](https://github.com/LetramChi/kofxi-port/releases/latest) page.

- **Windows:** unzip `KOFXI_<version>_Windows_x64.zip` and open **KOFXI.exe**. The first time it asks for your kofxi.zip and prepares the game in a few seconds.
- **Mac:** unzip `KOFXI_<version>_macOS_arm64.zip`, copy kofxi.zip into **roms** and double-click **KOF_XI.command**. The first time, allow it in **System Settings → Privacy & Security**.
- **Steam Deck / Linux:** put `KOFXI_<version>_Linux_x86_64.AppImage` in a folder of its own, copy kofxi.zip into a **roms** folder next to it, make the AppImage executable and open it. **Add to Steam** to play in Game Mode.

**F1** (or the **Guide** button on a gamepad) opens the menu. Step-by-step instructions for each system are in the [Manual](docs/MANUAL.md#getting-started).

## Features

| | |
|---|---|
| **Netplay** | Rollback netcode on a LAN or over the internet with a 6-character match code, no VPN or open ports. Spectators (beta). Windows, Mac and Linux play together. [More](docs/MANUAL.md#netplay) |
| **Training** | Frame meter, hitboxes (with projectiles), slow motion, pause and frame step, combo damage and stun. [More](docs/MANUAL.md#training) |
| **Practice** | Dummy with guard, stance and reversals, 4 recording slots, training point, and **TAKE OVER** from any moment of a replay. [More](docs/MANUAL.md#practice) |
| **Replays** | Every fight saved by itself (optional), with rewind, frame step, speed and NEXT KO. They keep working with newer versions. [More](docs/MANUAL.md#replays) |
| **Picture** | 16:9 window with the game in the middle and side panels for names, teams and input history; SHARP, SHARP+, SMOOTH and CRT looks; low input lag and run-ahead. [More](docs/MANUAL.md#picture-and-window) |
| **Controls** | Keyboard and gamepads, quick remap, controller test, the official arcade button layout. [More](docs/MANUAL.md#keys-and-controls) |
| **Updates** | **UPDATE GAME** downloads and installs new versions by itself on Windows. [More](docs/MANUAL.md#updating) |

## Documentation

- [Manual](docs/MANUAL.md): installing, the menu, keys, training, practice, replays, netplay, files and troubleshooting.
- [Building](docs/BUILDING.md): building from the source on Windows, macOS and Linux, and packaging a release.
- [Changelog](CHANGELOG.md): what changed in each version.

The source code is in [`source/`](source/), and each release also attaches it as `kofxi-port-source-<version>.zip`. Licenses of the components are in [`licenses/`](licenses/).

## Reporting problems

Open an [issue](https://github.com/LetramChi/kofxi-port/issues) with what you were doing and the files `logs/startup.log` and `logs/last_session.log` from the game folder (and `logs/crash.dmp` if the game closed by itself). For a netplay desync, attach the session files from `logs/red` of both PCs. See [Troubleshooting](docs/MANUAL.md#troubleshooting).
