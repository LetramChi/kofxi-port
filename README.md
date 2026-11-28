# KOF XI Atomiswave for Windows x64

Open **kofxi_boot.exe** in the root of the game folder, next to **SDL3.dll**, **libc++.dll**, and **libunwind.dll**. The game uses Vulkan and boots into the original arcade flow. Player 2 can join by inserting a coin and pressing Start.

## Game Menu

**F2** or **Select + RB** opens the main menu and pauses the game. The main screen lists:

| Entry | Functions |
|---|---|
| Resume Game | Closes the menu and returns to the game. The cursor starts here, so **F2** then **Enter** resumes at once. |
| System | Display mode, scale, filter, textures, presentation (vsync), **GPU** (auto / integrated / dedicated), **overlay** on/off, FPS counter, and master volume. |
| Controllers | Choose P1 or P2 and keyboard or gamepad. Remap buttons (listed as Start, Coin, A–E, directions, Service, Test), adjust the deadzone, and reset bindings. The KEYBOARD page only accepts keys and the GAMEPAD page only accepts buttons and sticks. |
| Cheats | Game rules at the top (all bosses, duplicate characters, stage, win limit), then life, super and TAG per player, LDM with any character, CPU STOP, round time, TIME STOP, and JUDGEMENT. |
| Netplay | Play against another PC over the local network (beta). See **Netplay** below. |
| Reset Game | Restarts the ROM. Requires a second press to confirm. |
| Exit Game | Closes the game. Requires a second press to confirm. |

Navigate with the arrow keys or D-pad. **Enter** or the bottom gamepad button opens a section. **Esc** or the right button returns to the main menu, with the cursor on the section you left. From the main screen, **Esc** resumes the game. **F2** also closes the menu. While binding a button, **Esc** cancels the capture (on the KEYBOARD page the gamepad's right button also cancels) and **Del** leaves the row unbound ("--"), for example to disable Service or Test. Del cannot be bound to a control. You can reserve **Start + Select** to exit from RetroFE or CoinOPS. **Select** on its own still inserts a coin upon release.

Changes in Controllers and options in System and Cheats are saved to **config/kofxi.toml**. Scale and GPU take effect on the next launch.

### Keys

| Key | Function |
|---|---|
| F2 | Main menu (Select + RB on a gamepad). |
| F3 | Board TEST (P1): opens the Atomiswave system menu. Leaving it restarts the game, as on the real board. |
| F4 / F5 | Board SERVICE / TEST for P2. P1 SERVICE is on **9**. |
| F8 | Show or hide the overlay (fullscreen only). |
| F9 | Mute without changing the saved volume. |
| F10 | FPS counter. In netplay it also shows or hides the ping line. |
| F11 / Alt + Enter | Fullscreen or windowed. **Ctrl + F11** captures the presented frame. |
| F12 | Screenshot. |

Board keys are defaults and can be remapped in Controllers. F1, F6 and F7 are free.

## Netplay (LAN, beta)

Two PCs on the same home network can play a versus match with rollback netcode ([GekkoNet](https://github.com/HeatXD/GekkoNet)). Both PCs need **the same version**: the same `kofxi_boot.exe` and the same game data prepared from the same ROM. If either differs, the connection is refused with a message. So far netplay has been tested on a home LAN only, not over the internet.

**Before you play.** Map your controls on each PC in **F2 → Controllers** as **player 1** and close the screen to save them. In netplay every player uses the player 1 controls of their own PC, even the one who appears as player 2. Controls are not sent to the other PC.

**Connecting from the menu.**

1. On the host PC: **F2 → Netplay**, set **Mode** to **HOST (PLAYER 1)** and choose **WAIT FOR PLAYER 2**.
2. On the other PC: **F2 → Netplay**, set **Mode** to **JOIN (PLAYER 2)**. The page searches the local network and lists the games waiting there (**GAMES ON YOUR NETWORK**): choose one and press Enter. A game marked **OTHER VERSION** has a different EXE or game data and cannot be joined.
3. If no game is listed, type the host's IP in **Host IP** and choose **CONNECT**. To find it, run `ipconfig` in PowerShell on the host and look for the IPv4 address (for example `192.168.1.20`). On the keyboard, type the digits and dots, or press **Ctrl+V** to paste a copied IP. On a gamepad, press the bottom button on Host IP, change each character with Up/Down, move with Left/Right and press the bottom button again to finish. The last IPs you connected to appear under **RECENT**.
4. The host sends its save memories to the guest and both games restart in netplay mode at the versus character select. The host is player 1 and the guest is player 2.

The first time, Windows Firewall may ask for permission: allow **private networks**. Netplay uses UDP port **7000** on both PCs. If they cannot see each other, both PCs must be on the same network (the first three numbers of the IP must match, for example `192.168.1.x`).

| Option | Meaning |
|---|---|
| Input Delay | Frames of input delay, 0–6 or **AUTO** (default 2). Only the host chooses it. AUTO measures the ping before starting and picks the delay from it. 2 hides the latency of a home network so rollback is almost never needed. |
| Max Rollback | Most frames the game may rewind to correct a late input, 4–8 (default 6). Only the host chooses it. |
| Test Controller | Shows the stick and the A–D, E, Start and Coin buttons exactly as netplay sends them, to check the mapping before a session. Hold Esc to go back. |
| Leave Netplay | Ends the session and restarts the game offline with your own save memories. Requires a second press. |

**Starting a session.** The first session between two PCs boots the game by itself to the character select (about 7 seconds) and saves that point to **saves/netplay.state** on both PCs. Later sessions load it in a fraction of a second. The file is checked with a fingerprint on both PCs and rebuilt automatically when it does not match, for example after updating the EXE. Every session starts with exactly **2 credits**, which both players use to enter, so the character select opens with 0 credits and nobody's team picked, whatever credits each PC had left from offline play.

**Arcade rules.** As in an arcade or Fightcade, the winner keeps playing against the CPU. The loser rejoins with **Coin** and **Start**. There is no automatic rematch and no free play.

**During a session.** The top left corner shows the FPS and the bottom right corner shows your player, the ping, the input delay and the last rollback (for example `P1 32MS D2 RB0`). **F10** shows or hides both. **F2 does not pause in netplay**: the game keeps running for both players and your controls are released while the menu is open. Cheats, board TEST and SERVICE are disabled. Use **F2 → Netplay → Leave Netplay** to go back to offline play.

**Disconnections.** A large notice appears when the connection becomes unstable (**CONNECTION UNSTABLE, RECONNECTING**), when it recovers (**CONNECTION RESTORED**) and when the session ends (**OPPONENT LEFT THE MATCH**, **OPPONENT CLOSED THE GAME** or **CONNECTION LOST**). After the session ends, **Enter** or **A** continues offline and **F2** opens the menu. **DESYNC DETECTED** appears if the two games ever drift apart. A short pause on your own PC (for example loading a window) is not reported as a network problem.

**Windows Defender.** Some versions of Defender report `kofxi_boot.exe` as `Trojan:Win32/Bearfoos.B!ml` and delete it. The `!ml` suffix means a machine-learning guess, not a known virus: the EXE is not signed and opens network sockets. If it happens, restore the file from **Protection history** and add the game folder as an exclusion in **Virus & threat protection → Manage settings → Exclusions**.

**Save memories.** The guest plays with a copy of the host's save memories in **saves_red**. Your own **saves** folder is never changed by netplay, and nothing played online is saved.

**Script alternative.** **jugar_red.ps1** starts the same session from PowerShell and prints the connection messages:

~~~powershell
powershell -ExecutionPolicy Bypass -File .\jugar_red.ps1 -Anfitrion              # host, player 1
powershell -ExecutionPolicy Bypass -File .\jugar_red.ps1 -Invitado 192.168.1.20  # guest, player 2
~~~

**Reports.** Each session writes a log, the confirmed inputs and a per-frame memory trace to **logs/red** with the date and time in the name (about 1 MB every 10 minutes). If you get a desync, send the `.log`, `.inputs` and `.trace` files from both PCs. **diagnostics/repetir_sesion.ps1** replays a recorded session offline to check it.

## Preparation

With Python **3.11 or later**, place **kofxi.zip** in **roms** or next to the EXE and run **Prepare_KOF_XI.cmd**. You can also drag and drop the ZIP onto the CMD or select it in the file dialog. Once the installation is prepared, simply open the EXE.

If you are importing Flycast unlocks, place the **kofxi.zip.nvmem** and **kofxi.zip.nvmem2** memory files in **nvram** before preparing the game. They are also searched for next to the cartridge and in an `nvram` folder alongside an external `roms` folder. To import `nvmem2`, the preparer requires the corresponding BIOS in **awbios.zip** or **bios0.ic23**, or included in the set. You can specify exact paths from the root of the kit:

~~~powershell
py -3 tools/prepare.py --roms "D:/Arcade/roms/kofxi.zip" --guardados "D:/Arcade/nvram" --bios "D:/Arcade/roms/awbios.zip"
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

On laptops with two GPUs, **System → GPU** chooses the integrated or dedicated one (the `KOFXI_GPU` environment variable, `integrada` or `dedicada`, overrides it for one session). At 640 x 480 the game is limited by the CPU, not the GPU: an integrated Radeon 680M runs it as fast as an RTX 3070 Ti. Results for this release are in **tests/RESULTS.md**.
