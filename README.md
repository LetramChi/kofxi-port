# KOF XI Atomiswave for Windows x64

Open **kofxi_boot.exe** in the root of the game folder, next to **SDL3.dll**, **libc++.dll**, and **libunwind.dll**. The game uses Vulkan and boots into the original arcade flow. Player 2 can join by inserting a coin and pressing Start.

## Game Menu

**F2** or **Select + RB** opens the main menu and pauses the game. The main screen lists:

| Entry | Functions |
|---|---|
| Resume Game | Closes the menu and returns to the game. The cursor starts here, so **F2** then **Enter** resumes at once. |
| System | Display mode, scale, filter, textures, presentation (vsync), **Input Lag** (low / classic), **Run-Ahead** (off / 1 / 2 frames, offline only), **GPU** (auto / integrated / dedicated), **overlay** on/off, FPS counter, and master volume. |
| Controllers | Choose P1 or P2 and keyboard or gamepad. Remap buttons (listed as Start, Coin, A–E, directions, Service, Test), adjust the deadzone, and reset bindings. The KEYBOARD page only accepts keys and the GAMEPAD page only accepts buttons and sticks. |
| Cheats | Game rules at the top (all bosses, duplicate characters, stage, win limit), then life, super and TAG per player, LDM with any character, CPU STOP, round time, TIME STOP, and JUDGEMENT. |
| Netplay | Play against another PC over the local network (beta). See **Netplay** below. |
| Reset Game | Restarts the ROM. Requires a second press to confirm. |
| Exit Game | Closes the game. Requires a second press to confirm. |

Navigate with the arrow keys or D-pad. **Enter** or the bottom gamepad button opens a section. **Esc** or the right button returns to the main menu, with the cursor on the section you left. From the main screen, **Esc** resumes the game. **F2** also closes the menu. While binding a button, **Esc** cancels the capture (on the KEYBOARD page the gamepad's right button also cancels) and **Del** leaves the row unbound ("--"), for example to disable Service or Test. Del cannot be bound to a control. You can reserve **Start + Select** to exit from RetroFE or CoinOPS. **Select** on its own still inserts a coin upon release.

Changes in Controllers and options in System and Cheats are saved to **config/kofxi.toml**. Scale and GPU take effect on the next launch.

### Keys

All function keys, F1 to F12:

| Key | Function |
|---|---|
| F1 | Not used. |
| F2 | Main menu (**Select + RB** on a gamepad). In netplay the game keeps running while the menu is open. |
| F3 | Board TEST (P1): opens the Atomiswave system menu. Leaving it restarts the game, as on the real board. Disabled in netplay. |
| F4 | Board SERVICE for P2. Disabled in netplay. |
| F5 | Board TEST for P2. Disabled in netplay. |
| F6 | Not used. |
| F7 | Netplay: show or hide the player names and score (same as **F2 → Netplay → Overlay → Player names**). |
| F8 | Show or hide the overlay artwork (fullscreen only). |
| F9 | Mute or unmute without changing the saved volume. |
| F10 | FPS counter at the bottom right. In netplay it also shows or hides the network stats on the same line (ping, input delay, rollback). Saved as **F2 → Netplay → Overlay → FPS + stats**. |
| F11 | Fullscreen or windowed (also **Alt + Enter**). **Ctrl + F11** captures the presented frame. |
| F12 | Screenshot. |

Other keys: **9** is P1 SERVICE, **Esc** goes back in menus, **Enter** confirms. Board keys (F3, F4, F5 and 9) are defaults and can be remapped in Controllers; the other function keys are fixed.

## Netplay (LAN, beta)

Two PCs on the same home network can play a versus match with rollback netcode ([GekkoNet](https://github.com/HeatXD/GekkoNet)). Both PCs need **the same version**: the same `kofxi_boot.exe` and the same game data prepared from the same ROM. If either differs, the connection is refused with a message. So far netplay has been tested on a home LAN only, not over the internet.

**Before you play.** Map your controls on each PC in **F2 → Controllers** as **player 1** and close the screen to save them, or use the quick remap in **Test Controller** (below). In netplay every player uses the player 1 controls of their own PC, even the one who appears as player 2. Controls are not sent to the other PC.

**Your name.** The first row of **F2 → Netplay** is **NAME**, up to 24 characters (letters, digits, space, `-`, `.` and `|`, for example `SDX | LETRAM`). It starts as the computer name. Type it on the keyboard or paste it with **Ctrl+V**; with a gamepad press the bottom button on the row, change each letter with Up/Down, move with Left/Right and press the button again to finish. Letters are shown in capitals because the game font has no lowercase.

**Connecting from the menu.**

1. On the host PC: **F2 → Netplay**, set **Mode** to **HOST (PLAYER 1)** and choose **WAIT FOR PLAYER 2**.
2. On the other PC: **F2 → Netplay**, set **Mode** to **JOIN (PLAYER 2)**. The page searches the local network and lists the games waiting there with the host's name and IP: choose one and press Enter. The IP is always shown because two players may use the same name. A game marked **OTHER VERSION** has a different EXE or game data and cannot be joined.
3. If no game is listed, type the host's IP in **Host IP** and choose **CONNECT**. To find it, run `ipconfig` in PowerShell on the host and look for the IPv4 address (for example `192.168.1.20`). On the keyboard, type the digits and dots, or press **Ctrl+V** to paste a copied IP. On a gamepad, press the bottom button on Host IP, change each character with Up/Down, move with Left/Right and press the bottom button again to finish. The last hosts you connected to appear under **RECENT**, with their name and IP.
4. The host sends its save memories to the guest and both games restart in netplay mode at the versus character select. The host is player 1 and the guest is player 2.

The first time, Windows Firewall may ask for permission: allow **private networks**. Netplay uses UDP port **7000** on both PCs. If they cannot see each other, both PCs must be on the same network (the first three numbers of the IP must match, for example `192.168.1.x`).

| Option | Meaning |
|---|---|
| Input Delay | Frames of input delay, 0–6 or **AUTO** (default). Only the host chooses it. AUTO measures the ping before starting: on a home network (ping under 20 ms) it picks **1**, and rollback corrects the few inputs that arrive late; over longer distances it adds one frame for every 16 ms of one-way delay. |
| Max Rollback | Most frames the game may rewind to correct a late input, 4–8 (default 6). Only the host chooses it. |
| Overlay | Player names **(F7)**, score, FPS + stats **(F10)** and stats detail (simple or full). Saved to config/kofxi.toml. Available before, while waiting and during a session. |
| Test Controller | Shows the stick and the A–D, E, Start and Coin buttons exactly as netplay sends them. Available before connecting, while the host waits and during a session. **Hold Start for 2 seconds** for a quick remap: press, one by one, A LP, B LK, C HP, D HK, E, Start and Coin. A key goes to your keyboard and a button or stick to your gamepad; if it was on another control it is removed there. **Esc** skips one, **Del** clears the key. It is saved when you finish. Hold Esc to go back. |
| Leave Netplay | Ends the session and restarts the game offline with your own save memories. Requires a second press. |

**Starting a session.** The first session between two PCs boots the game by itself to the character select (about 7 seconds) and saves that point to **saves/netplay.state** on both PCs. Later sessions load it in a fraction of a second. The file is checked with a fingerprint on both PCs and rebuilt automatically when it does not match, for example after updating the EXE. Every session starts with exactly **2 credits**, which both players use to enter, so the character select opens with 0 credits and nobody's team picked, whatever credits each PC had left from offline play.

**Arcade rules.** As in an arcade or Fightcade, the winner keeps playing against the CPU. The loser rejoins with **Coin** and **Start**. There is no automatic rematch and no free play.

**During a session.** In a fight, each player's name and score appear under their **CHALLENGER**: P1 on the left in red, P2 on the right in blue (for example `P1 SDX | LETRAM  1`). On the other screens (character select, order select, winner, continue) they move to the **CREDIT(S)** row, P1 on the left and P2 on the right. Against the CPU, the side still playing shows its score under CHALLENGER, so its name moves to the CREDIT(S) row on its side; the other player's name stays at the top. The score counts **versus fights only** (both sides human), one per full match, and starts at 0 on every connection; wins against the CPU do not count. **F7** shows or hides the names and score.

A grey line at the bottom right, between CREDIT(S) and the P2 power gauge, shows the FPS, the ping, the input delay and the last rollback (for example `60 FPS 1.00X   32MS D2 RB0`). **F10** shows or hides it. With **Stats detail: full** (F2 → Netplay → Overlay) a second line shows the jitter and the average and maximum rollback; in a fight it sits at the bottom left so it does not cover the power gauges. **F2 does not pause in netplay**: the game keeps running for both players and your controls are released while the menu is open. Cheats, board TEST and SERVICE are disabled. Use **F2 → Netplay → Leave Netplay** to go back to offline play.

**Disconnections.** A large notice appears when the connection becomes unstable (**CONNECTION UNSTABLE, RECONNECTING**), when it recovers (**CONNECTION RESTORED**) and when the session ends (**<NAME> LEFT THE MATCH**, **<NAME> CLOSED THE GAME** or **CONNECTION LOST**). After the session ends, **Enter** or **A** continues offline and **F2** opens the menu. **DESYNC DETECTED** appears if the two games ever drift apart. A short pause on your own PC (for example loading a window) is not reported as a network problem.

**Windows Defender.** Some versions of Defender report `kofxi_boot.exe` as `Trojan:Win32/Bearfoos.B!ml` and delete it. The `!ml` suffix means a machine-learning guess, not a known virus: the EXE is not signed and opens network sockets. If it happens, restore the file from **Protection history** and add the game folder as an exclusion in **Virus & threat protection → Manage settings → Exclusions**.

**Save memories.** The guest plays with a copy of the host's save memories in **saves_red**. Your own **saves** folder is never changed by netplay, and nothing played online is saved.

**Script alternative.** **jugar_red.ps1** starts the same session from PowerShell and prints the connection messages:

~~~powershell
powershell -ExecutionPolicy Bypass -File .\jugar_red.ps1 -Anfitrion              # host, player 1
powershell -ExecutionPolicy Bypass -File .\jugar_red.ps1 -Invitado 192.168.1.20  # guest, player 2
~~~

**Reports.** Each session writes a log, the confirmed inputs and a per-frame memory trace to **logs/red** with the date and time in the name (about 1 MB every 10 minutes). The log records both players' names and IPs, each fight's teams, every versus win and the final score. If you get a desync, send the `.log`, `.inputs` and `.trace` files from both PCs. **diagnostics/repetir_sesion.ps1** replays a recorded session offline to check it.

## Preparation

With Python **3.11 or later**, place **kofxi.zip** in **roms** or next to the EXE and run **Prepare_KOF_XI.cmd**. You can also drag and drop the ZIP onto the CMD or select it in the file dialog. Once the installation is prepared, simply open the EXE.

If you are importing Flycast unlocks, place the **kofxi.zip.nvmem** and **kofxi.zip.nvmem2** memory files in **nvram** before preparing the game. They are also searched for next to the cartridge and in an `nvram` folder alongside an external `roms` folder. To import `nvmem2`, the preparer requires the corresponding BIOS in **awbios.zip** or **bios0.ic23**, or included in the set. You can specify exact paths from the root of the kit:

~~~powershell
py -3 tools/prepare.py --roms "D:/Arcade/roms/kofxi.zip" --guardados "D:/Arcade/nvram" --bios "D:/Arcade/roms/awbios.zip"
~~~

## macOS and Linux

The Windows files stay as they are. On macOS and Linux the same kit builds a native `kofxi_boot` from `sources/` on your machine, because the build translates the program from your own ROM. Tested on macOS 26 (Apple M2 Pro). **The Linux path has not been compiled or tested yet.**

~~~sh
./jugar.sh /path/to/kofxi.zip   # first run: prepares the data, builds (a few minutes) and plays
./jugar.sh                      # afterwards
~~~

On macOS you can also double-click **KOF_XI.command**. Without a path, and with no ROM in **roms**, a file dialog asks for it.

| Windows | macOS / Linux |
|---|---|
| `Prepare_KOF_XI.cmd` | `./preparar.sh [kofxi.zip]` |
| `kofxi_boot.exe` | `./jugar.sh` |
| `jugar_red.ps1 -Anfitrion` | `./jugar_red.sh --anfitrion` |
| `jugar_red.ps1 -Invitado <IP>` | `./jugar_red.sh --invitado <IP>` |
| `diagnostics/repetir_sesion.ps1` | `./diagnostics/repetir_sesion.sh <file.inputs>` |
| (shipped already built) | `./compilar.sh [--limpio]` |

**Requirements.** macOS: Xcode command line tools and [Homebrew](https://brew.sh); the scripts offer to install the missing packages (`cmake ninja sdl3 vulkan-headers vulkan-loader molten-vk shaderc gpatch python`). Linux: a C++20 compiler (clang preferred), CMake 3.24+, Ninja, GNU patch, Python 3.11+, SDL3, the Vulkan loader and headers, and `glslc`.

On a Mac keyboard the function keys may need **Fn** (for example **Fn + F2**); macOS also uses F11 for the desktop, so use **Option + Enter** for fullscreen.

The port changes are in **unix/port.patch**, applied to a copy of the sources under **build/unix**.

### Netplay between a Mac or Linux PC and Windows

The other side uses this same kit version on Windows, unchanged, with data prepared from the same ROM. A macOS or Linux build can never be byte-identical to `kofxi_boot.exe`, so in the connection check it presents the fingerprint of the **kofxi_boot.exe** in the kit folder. That declares compatibility; it does not prove it. The memory comparison every 120 frames still reports **DESYNC DETECTED** if the two games drift apart. The scripts refuse netplay if that EXE is not the one this port was made for.

What was checked: the macOS build replayed a 3,276-frame session recorded on Windows x64 with an earlier build and matched its RAM, VRAM, CPU and sound memory hashes at all 7 checkpoints; two macOS instances played with simulated latency without differences. **A live session against a Windows PC is still pending.** The F2 → Netplay menu has not been tried on macOS; use the script first.

**Playing far apart.** Netplay needs the host to be reachable on UDP port 7000.

- Easiest: install [Tailscale](https://tailscale.com) on both PCs, put them on the same tailnet (or share the host machine with the other account), and use the host's `100.x.y.z` address.
- Alternative: forward UDP 7000 on the host's router to the host PC and give the guest the public IP. This does not work behind carrier-grade NAT.

Both sides should raise the input delay, and the host chooses the rollback limit. Start with delay 3 and rollback 8; with a ping above about 200 ms try delay 4 or 5.

~~~sh
./jugar_red.sh --anfitrion --retraso 3 --ventana 8     # Mac hosts
~~~

~~~powershell
powershell -ExecutionPolicy Bypass -File .\jugar_red.ps1 -Invitado 100.64.0.10 -Retraso 3   # Windows joins
~~~

## Which files to keep

| Location | Purpose |
|---|---|
| `config/kofxi.toml` | Desktop, controls, game, and cheat configuration. The small `game` and `binary` blocks tell the executable which program to load and where to boot. |
| `config/extracted/kofxi_payload.bin` and `data/` | Prepared program and cartridge used by the EXE. |
| `saves/` | Active port save memories, including `console.bin` and `aw_bios_flash.bin`. Keep this folder to preserve your profile. |
| `saves_red/` | Copy of the host's save memories for the last netplay session. Created by netplay; it can be deleted. |
| `overlays/` | PNG bezels/frames. The configuration selects one by its path. |
| `logs/` | Last session report and startup messages. Netplay sessions are kept in `logs/red`. |
| `sources/` | Buildable source code, recompiler data, and instructions in `BUILD.md`. |
| `diagnostics/` and `tests/` | Combat test using a copy of the profile, results for this release, and menu screenshots. |

After the preparer displays **Preparacion completada** (Preparation complete), launch the game and verify your unlocks. You can archive **roms/kofxi.zip**, the BIOS, and the original **nvram** copies outside the kit. If you use Flycast or other games with those files, keep the copy they use.

## Console, fullscreen, and overlay

Edit the **[escritorio]** section of the TOML while the game is closed:

~~~toml
[escritorio]
mostrar_consola = false
pantalla_completa = false
mostrar_overlay = true
archivo_overlay = "overlays/kofxi.png"
~~~

Setting **mostrar_consola** to **true** enables the console on the next launch. You can also use **--console** or **--no-console** for a single session. **F2 → System → Display Mode** lets you choose **Windowed** or **Fullscreen** during gameplay using the arrow keys or Enter. **F11** and **Alt+Enter** toggle the same modes. Both the menu and shortcuts save your choice to **pantalla_completa** for the next session. **F8** shows or hides the PNG during that session in fullscreen mode. You can place your own frame at `overlays/kofxi.png` or specify the name of another file, including the **overlays/kofxipng** template.

The long **[functions]** list and **symbols.tsv** are located in the sources under **recomp/games/kofxi/**. The translator uses those addresses and names to build the EXE. The distributed port uses the already-compiled code. The optional **--launch-menu** parameter opens the same menu before playing.

## Performance with Vulkan

In **F2 → System → Scale**, **1x** uses the internal 640 x 480 resolution even when playing in fullscreen. The port scales the image to fit the monitor. You can check the FPS and relative game speed with **F10**.

**System → Input Lag.** **LOW** (default) shows each frame as soon as the game finishes it and reads the controls just before the next one. In tests the time the program adds between reading the controls and handing the picture to the screen dropped from about 17 ms (**CLASSIC**, the previous order) to 5–7 ms, on both test PCs and in netplay. CLASSIC is kept for comparison. Every 30 s **startup.log** writes a `latencia:` line with the average and the peak.

**System → Run-Ahead** (offline only; it switches itself off in netplay). KOF XI draws the result of a button press two frames after it reads it; this port already shows each drawing at once, without the extra frame the board's double buffering adds. Run-ahead removes those two frames too: every frame the game is saved, run 1 or 2 frames further with the same input (silently), the last one is shown and the game goes back. **1 FRAME** removes 16 ms, **2 FRAMES** 33 ms; a few moves that respond one frame earlier skip their first animation frame with 2. It costs emulating 1 or 2 extra frames per frame (no extra drawing). Off by default. If the PC cannot keep up (more than 20% of frames over 16.7 ms in 2 s), it lowers itself one step and goes back up after 30 s without trouble; startup.log records each change. Measured work per frame (limit 16.7 ms): 4.6–5.7 ms without run-ahead, 6–10 ms with 1 and 7–12 ms with 2 on the two test PCs.

On laptops with two GPUs, **System → GPU** chooses the integrated or dedicated one (the `KOFXI_GPU` environment variable, `integrada` or `dedicada`, overrides it for one session). At 640 x 480 the game is limited by the CPU, not the GPU: an integrated Radeon 680M runs it as fast as an RTX 3070 Ti. Results for this release are in **tests/RESULTS.md**.
