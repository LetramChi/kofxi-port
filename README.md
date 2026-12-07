# KOF XI Atomiswave — PC port

Native port of The King of Fighters XI (Atomiswave), recompiled with DreamRecomp, with rollback netplay (GekkoNet).

| Platform | Status |
|---|---|
| Windows x64 | Available |
| macOS (Apple Silicon, macOS 26 or later) | Beta |

**Download:** the ready-to-play ZIP of each version is on the [Releases](https://github.com/LetramChi/kofxi-port/releases/latest) page. Unzip it, then follow **Preparation** below with your own `kofxi.zip`. To update an existing installation, replacing **kofxi_boot.exe** is enough. Those steps are for Windows; on a Mac see **macOS and Linux** below.

On Windows, open **kofxi_boot.exe** in the root of the game folder, next to **SDL3.dll**, **libc++.dll**, and **libunwind.dll**. The game uses Vulkan and boots into the original arcade flow. Player 2 can join by inserting a coin and pressing Start.

## Game Menu

**F2** or **Select + RB** opens the main menu and pauses the game. The version appears at the top right (for example **V9.12**). The game checks GitHub once at startup; when a newer version is published, the main menu shows **UPDATE GAME** (see **Updating** below). Set `KOFXI_UPDATE_CHECK=0` to skip the check. The main screen lists:

| Entry | Functions |
|---|---|
| Resume Game | Closes the menu and returns to the game. The cursor starts here, so **F2** then **Enter** resumes at once. |
| System | Display mode, **Window** (16:9 or 4:3), scale, filter (**SHARP**, **SHARP+** or **SMOOTH**), textures, presentation (vsync), **Input Lag** (low / classic), **Run-Ahead** (off / 1 frame, offline only), **GPU** (auto / integrated / dedicated), master volume, and **Board Test** (the Atomiswave TEST menu; second press to confirm; leaving it restarts the game; offline only). |
| Controllers | Choose P1 or P2. **Device** starts on that player's gamepad when one is connected (P1 uses the first gamepad, P2 the second) and on the keyboard otherwise; the keyboard is always the last option. Below Trigger Ramp are **Test Controller** and **Quick Remap** (the cursor starts on Quick Remap, so **Enter** maps A–E, Start and Coin one by one). Then the buttons (Start, Coin, A–E, directions, Service, Test), deadzone and reset. The KEYBOARD page only accepts keys and the GAMEPAD page only accepts buttons and sticks. If P2 takes a key P1 was using, it is removed from P1. |
| On-screen Info | What you see on screen in every mode: **Frame Art**, **Players** (names and score), **P2 Name**, **Team Names**, **Input History** and **FPS + Stats**. See **Window, frame art and info panels**. |
| Training | Offline only (hidden in netplay). **Frame Meter**, **Hitboxes**, **Join P2**, **Control** (swap sides), **Dummy >** and **Recording >** (see **Training** below), then **CPU STOP** (the CPU stands still, as a dummy), life, super and TAG per player, and **TIME STOP**. While watching a replay it also offers **TAKE OVER**. |
| Cheats | Game rules: all bosses, duplicate characters, LDM with any character, stage, win limit, round time and JUDGEMENT, and **SELECT TIME** (infinite time in character, leader and order select). Offline only. |
| Netplay | Play against another PC on the local network or over the internet, or watch a match as a spectator (beta). **Netplay Info** holds what only matters online: stats detail, spectator count and the live-match notice. See **Netplay** below. |
| Replays | Every fight you play is saved by itself (**Save Replays** turns it off). Pick one to watch it. **Replay Info** shows or hides the notice while watching. See **Replays** below. |
| Update to V9.x | Only when a newer version is published. Downloads and installs it, then restarts. See **Updating** below. |
| Reset Game | Restarts the ROM. Requires a second press to confirm. |
| Exit Game | Closes the game. Requires a second press to confirm. |

Navigate with the arrow keys or D-pad. **Enter** or the bottom gamepad button opens a section. **Esc** or the right button returns to the main menu, with the cursor on the section you left. From the main screen, **Esc** resumes the game. **F2** also closes the menu; the next **F2** reopens it on the page you left (Resume Game first if you closed it from the main screen). While binding a button, **Esc** cancels the capture (on the KEYBOARD page the gamepad's right button also cancels) and **Del** leaves the row unbound ("--"), for example to disable Service or Test. Del cannot be bound to a control. **Select** inserts a coin when released; it is never used by the training tools.

The menu uses a dark card over the game (85% opaque) with the orange title bar. Changes in Controllers and options in every section are saved to **config/kofxi.toml**. Scale and GPU take effect on the next launch. If **config/kofxi.toml** is missing, the game creates it again with the factory settings (all cheats off). Buttons still held when a menu closes do not reach the game until you release them.

### Keys

All function keys, F1 to F12:

| Key | Function |
|---|---|
| F1 | Not used. |
| F2 | Main menu (**Select + RB** on a gamepad). In netplay the game keeps running while the menu is open. |
| F3, F4 | Not used. Board TEST and SERVICE have no key by default (see below). |
| F5 | **Training Rec/Play** (gamepad: right stick click). Bindable in **Controllers**. |
| F6 | **Training Point** (gamepad: left stick click). Bindable in **Controllers**. |
| F7 | Player names: off, name, or name + score, in turn (same as **F2 → On-screen Info → Players**). Offline too. |
| F8 | Show or hide the frame art (same as **F2 → On-screen Info → Frame Art**). |
| F9 | Mute or unmute without changing the saved volume. |
| F10 | FPS counter at the bottom right. In netplay it also shows or hides the network stats on the same line (ping, input delay, rollback). Saved as **F2 → On-screen Info → FPS + Stats**. |
| F11 | Fullscreen or windowed (also **Alt + Enter**). **Ctrl + F11** captures the presented frame. |
| F12 | Screenshot. |

Other keys: **Esc** goes back in menus, **Enter** confirms. While playing, **Esc** twice within 2 seconds closes the game (the first press only shows PRESS ESC AGAIN TO EXIT). The function keys are fixed, except F5 and F6, which are the default bindings of the two training buttons.

### Default buttons

Since 9.11 the factory buttons follow the official arcade layout, in two rows: **A C E** on top and **B D** below (A light punch, C heavy punch, E blowback; B light kick, D heavy kick).

| | Top row | Bottom row |
|---|---|---|
| Game | A · C · E | B · D |
| Keyboard | A · S · D | Z · X |
| Gamepad | X · Y · RB | A · B |

An existing installation keeps the buttons saved in its **config/kofxi.toml**. To go back to the factory layout, use **Controllers → Reset this device**.

**Board TEST and SERVICE.** Since 9.9.1 they have no key or button by default: a stray press in the middle of a fight opened the board menu and restarted the game. Use **F2 → System → Board Test**, or bind them in **Controllers** (rows SERVICE and TEST). Installations from 9.9 or older keep their old keys (F3, F4, F5, 9 and the stick clicks); clear them in Controllers with **Del** if you want.

## Updating

When a newer version is published, **F2** shows **UPDATE GAME** (TO V9.x) on the main screen. Press it twice (the second press confirms): the game downloads the new kit from this repository's release, checks it against the `SHA256.txt` published with it, replaces the program files and restarts by itself. The progress shows at the bottom of the menu; you can close the menu and keep playing meanwhile. Your settings (`config`), saves, replays, logs, game data and overlay are never touched. The previous files stay as `*.old` until the next start, and if anything fails half way the update is undone and the game stays as it was. If it cannot update (no internet, an antivirus blocks it, or a release without the Windows zip), the entry becomes **DOWNLOAD PAGE** and opens the release page in your browser. Updating is not available during netplay. Versions older than 9.9.1 do not have it: update those by hand once.

## Netplay (LAN and internet, beta)

Two PCs can play a versus match with rollback netcode ([GekkoNet](https://github.com/HeatXD/GekkoNet)), on the same home network or over the internet with a match code, without a VPN and without opening ports. Both PCs need **the same version**: the same compatibility version and the same game data prepared from the same ROM. If either differs, the connection is refused with a message. Internet play has been tested between a home connection and a phone hotspot.

**Before you play.** Map your controls on each PC in **F2 → Controllers** as **player 1** (**Quick Remap** is the fastest way) and close the screen to save them, or use the quick remap in **Test Controller** (below). In netplay every player uses the player 1 controls of their own PC, even the one who appears as player 2. Controls are not sent to the other PC.

**Your name.** The first row of **F2 → Netplay** is **NAME**, up to 24 characters (letters, digits, space, `-`, `.` and `|`, for example `SDX | LETRAM`). It starts as the computer name. Type it on the keyboard or paste it with **Ctrl+V**; with a gamepad press the bottom button on the row, change each letter with Up/Down, move with Left/Right and press the button again to finish. Letters are shown in capitals because the game font has no lowercase.

**Connecting from the menu.**

1. On the host PC: **F2 → Netplay**, set **Mode** to **HOST (PLAYER 1)** and choose **WAIT FOR PLAYER 2**.
2. On the other PC: **F2 → Netplay**, set **Mode** to **JOIN (PLAYER 2)**. The page searches the local network and lists the games waiting there with the host's name and IP: choose one and press Enter. The IP is always shown because two players may use the same name. A game marked **OTHER VERSION** has a different compatibility version or game data and cannot be joined.
3. If no game is listed, type the host's IP in **Host IP / Code** and choose **CONNECT**. To find it, run `ipconfig` in PowerShell on the host and look for the IPv4 address (for example `192.168.1.20`). On the keyboard, type the digits and dots, or press **Ctrl+V** to paste a copied IP. On a gamepad, press the bottom button on Host IP / Code, change each character with Up/Down, move with Left/Right and press the bottom button again to finish. The last hosts you connected to appear under **RECENT**, with their name and IP.
4. The host sends its save memories to the guest and both games restart in netplay mode at the versus character select. The host is player 1 and the guest is player 2.

**Playing over the internet.**

1. The host chooses **WAIT FOR PLAYER 2** as usual. A moment later the page shows **INTERNET CODE: ABC-D23**, six letters and digits. Send it to the other player by chat. The local network list keeps working at the same time.
2. The guest sets **Mode** to **JOIN (PLAYER 2)**, types the code in **Host IP / Code** (with or without the dash) and chooses **CONNECT**. The code never contains 0, O, 1 or I.
3. Both games send packets to every address of the other one at the same time (home network, internet IPv4 and IPv6) and keep the first that answers, usually in 1 to 3 seconds. Then the session starts exactly as on a LAN.

The code is copied to the host's clipboard (**(COPIED)** appears next to it), ready to paste into a chat; the guest pastes it with **Ctrl+V** in HOST IP / CODE, or enters it with the D-pad (every letter of the code is reachable). The code only works while the host is waiting. The match server is a small free service on Cloudflare (`server/kofxi-match` in the source): it only exchanges the two PCs' addresses, and the match itself goes directly between both PCs. Over the internet the menu shows **INTERNET** instead of the other player's IP, so nobody's public IP appears on a stream; the session log still records it. If the guest cannot connect within 25 seconds, the routers on both sides block direct connections (strict NAT, common on some mobile networks); a relay for those cases is planned. Ping depends on both connections: a wired connection gives the lowest, and a phone hotspot adds 30 to 50 ms. **Input Delay AUTO** adapts to it. To use another match server, or none, set `net_server = 'https://...'` or `net_server = 'off'` in the `[jugador]` section of config/kofxi.toml.

On Windows, the first time, Windows Firewall may ask for permission: allow **private networks**, and **public networks** too for internet play (a phone hotspot is usually a public network). Netplay uses UDP port **7000** on both PCs. If they cannot see each other, both PCs must be on the same network (the first three numbers of the IP must match, for example `192.168.1.x`).

| Option | Meaning |
|---|---|
| Input Delay | Frames of input delay, 0–6 or **AUTO** (default). Only the host chooses it. AUTO measures the ping before starting: on a home network (ping under 20 ms) it picks **1**, and rollback corrects the few inputs that arrive late; over longer distances it adds one frame for every 16 ms of one-way delay. |
| Your Input Delay | During a session: your own input delay, 0–6. It changes only your side (the other player keeps theirs) and is applied at once; the line at the bottom right shows **DELAY YOU x / RIVAL y**. Best changed between rounds. |
| Max Rollback | Most frames the game may rewind to correct a late input, 4–8 (default 6). Only the host chooses it. |
| Netplay Info | What only matters online: **Stats Detail** (simple or full), **Spectator Count** and **Live Info** (the notice while you watch a match). Players, input history and FPS + stats are in **F2 → On-screen Info**. Saved to config/kofxi.toml. Available before, while waiting and during a session. |
| Test Controller | Shows the stick and the A–D, E, Start and Coin buttons exactly as netplay sends them. Available before connecting, while the host waits and during a session. **Hold Start for 2 seconds** for a quick remap: press, one by one, A LP, B LK, C HP, D HK, E, Start and Coin. A key goes to your keyboard and a button or stick to your gamepad; if it was on another control it is removed there. **Esc** skips one, **Del** clears the key. It is saved when you finish. Hold Esc to go back. |
| Leave Netplay | Ends the session and restarts the game offline with your own save memories. Requires a second press. |

**Starting a session.** The first session between two PCs boots the game by itself to the character select (about 7 seconds) and saves that point to **saves/netplay.state** on both PCs. Later sessions load it in a fraction of a second. The file is checked with a fingerprint on both PCs and rebuilt automatically when it does not match, for example after updating the EXE. Every session starts with exactly **2 credits**, which both players use to enter, so the character select opens with 0 credits and nobody's team picked, whatever credits each PC had left from offline play.

**All characters.** In netplay every hidden character is available on both PCs, even if the host's save does not have them yet: the five the game unlocks with play time (Gai, Hayate, Adelheid, Silber, Jyazu) and the bosses Shion and Magaki. Offline the same is the **All Bosses** cheat. Your own save is not changed.

**Arcade rules.** As in an arcade or Fightcade, the winner keeps playing against the CPU. The loser rejoins with **Coin** and **Start**. There is no automatic rematch and no free play.

**During a session.** Each player's name and score stay visible on every screen: in the side panels when the window has room for them (see **Window, frame art and info panels**), otherwise at the top, under their **CHALLENGER**, on every screen (character select, fight, winner, continue) and against the CPU too: P1 on the left in red, P2 on the right in blue (for example `P1 SDX | LETRAM  1`). The score counts **versus fights only** (both sides human), one per full match, and starts at 0 on every connection; wins against the CPU do not count. **F7** goes through off, name, and name + score.

A grey line at the bottom right, between CREDIT(S) and the P2 power gauge, shows the FPS, the ping, the input delay and the last rollback (for example `60 FPS 1.00X   32MS D2 RB0`). **F10** shows or hides it. With **Stats detail: full** (F2 → Netplay → Netplay Info) a second line shows the jitter and the average and maximum rollback; in a fight it sits at the bottom left so it does not cover the power gauges. **F2 does not pause in netplay**: the game keeps running for both players and your controls are released while the menu is open. Cheats, board TEST and SERVICE are disabled. Use **F2 → Netplay → Leave Netplay** to go back to offline play.

**Starting a session.** While the game goes to character select and while it waits for the other player, a large notice in the middle of the screen says so (**GOING TO CHARACTER SELECT**, **WAITING FOR THE OTHER PLAYER**) with the rival's name.

**Disconnections.** A large notice appears when the connection becomes unstable (**CONNECTION UNSTABLE, RECONNECTING**), when it recovers (**CONNECTION RESTORED**) and when the session ends (**<NAME> LEFT THE MATCH**, **<NAME> CLOSED THE GAME** or **CONNECTION LOST**). After the session ends, **Enter** or **A** continues offline and **F2** opens the menu. **DESYNC DETECTED** appears if the two games ever drift apart. A short pause on your own PC (for example loading a window) is not reported as a network problem.

**Watching a match (spectator, beta).** A third PC can watch a netplay match live, without playing and without slowing it down. Up to 8 people can watch the same match.

1. On the watching PC: **F2 → Netplay**, set **Mode** to **WATCH (BETA)**.
2. Type the host's IP (same network) or the same internet code the guest used in **Host IP / Code**, and choose **WATCH THE MATCH**. During the session the host's Netplay page shows **CODE TO WATCH: ABC-D23** and how many are watching.
3. The game downloads the match (a few seconds on the same network, 10 to 40 seconds over the internet) and plays it about 2 seconds behind, checking every frame against the host. **Esc** in the game stops watching.

The watcher needs the same version and game data as the players. A notice tells the players when someone starts watching, and **Spectator Count** in **F2 → Netplay → Netplay Info** shows how many are watching. Watching over the internet is new in 9.10 and still being tested; if it fails, the notice says why (for example, **NO ANSWER FROM THE HOST**). Watching on the same network was tested first.

**Windows Defender (Windows only).** Some versions of Defender report `kofxi_boot.exe` as `Trojan:Win32/Bearfoos.B!ml` and delete it. The `!ml` suffix means a machine-learning guess, not a known virus: the EXE is not signed and opens network sockets. If it happens, restore the file from **Protection history** and add the game folder as an exclusion in **Virus & threat protection → Manage settings → Exclusions**.

**Save memories.** The guest plays with a copy of the host's save memories in **saves_red**. Your own **saves** folder is never changed by netplay, and nothing played online is saved.

**Reports.** Each session writes a log, the confirmed inputs and a per-frame memory trace to **logs/red** with the date and time in the name (about 1 MB every 10 minutes); the newest 20 sessions are kept. The log records both players' names and IPs, each fight's teams, every versus win and the final score. If you get a desync, send the `.log`, `.inputs` and `.trace` files from both PCs.

## Replays

Every fight is saved by itself to the **replays** folder, offline (versus or against the CPU) and in netplay, on both PCs. A replay keeps the game as it was when the fight started and the buttons of both players, so it is small: about 4–8 MB each. The newest 50 are kept; older ones are deleted.

**F2 → Replays** lists them, newest first, with the date, the type (**NET**, **VS** or **CPU**) and the two names; the teams of the selected one appear at the bottom. **Left/Right** change the page. **Enter** plays it. When the replay ends, or when you leave it, you are back on the list with the same replay selected, so you can pick another; the game you were playing waits behind the menu exactly where it was. The first row, **SAVE REPLAYS**, turns recording on or off (on by default; off saves nothing, offline or in netplay).

| While watching | Key or button |
|---|---|
| Pause / continue | **Enter** or **Start** |
| One frame forward (paused) | **Right**, **Z** or **A** |
| Speed x1, x2, x4 | **Up** / **Down** |
| Next round | **W**, **S**, **RT** or **Y** |
| Back to the list | **Esc**, **X** or **B** |

The buttons of each side appear at the sides of the screen, below the combo counter: the direction as on a number pad (**5** neutral, **6** forward to the right, **2** down, **3** down-right...), then **A** to **E**, and in grey how many frames each change lasted. Your save memories are never written while a replay plays. The replay checks itself frame by frame; if it ever drifts from what was recorded (for example a replay made with an older version), **OUT OF SYNC** appears with the time. A fight is not saved if a cheat changes during it. Setting `KOFXI_NO_REPLAYS=1` also turns recording off.

**Checking replays.** `Verificar_Repeticiones.cmd` (in the game folder) plays every replay in the **replays** folder at full speed and writes the result to `logs/verificacion-replays.txt`: **IGUAL** (same) when the replay matches what was recorded frame by frame, or **PROBLEMA** with where it drifts. It takes a few seconds per fight; **Esc** stops it. The same check runs with `kofxi_boot.exe --verificar-replays [folder]`.

## Preparation

No Python needed. Open **kofxi_boot.exe**: the first time it asks for your **kofxi.zip** (the Atomiswave set, the same one Flycast and MAME use), checks it and prepares the game in a few seconds, then starts. If **kofxi.zip** is already in **roms** or next to the EXE, or you drag it onto the EXE, it does not ask. This happens only once.

To bring your Flycast unlocks, put **kofxi.zip.nvmem** and **kofxi.zip.nvmem2** next to your kofxi.zip or in **nvram** before the first start. For `nvmem2` the BIOS **awbios.zip** (or **bios0.ic23**) must be in that same folder. An existing profile in **saves** is never overwritten.

## macOS and Linux

### Ready-to-play ZIP for Mac

For Macs with Apple Silicon and macOS 26 or later, without installing anything else:

1. Download `KOFXI_<version>_macOS_arm64.zip` from the release and unzip it.
2. Allow the folder (once for each download, see below): open **Terminal**, type `xattr -dr com.apple.quarantine ` with a space at the end, drag the game folder onto the window and press **Enter**.
3. Copy your **kofxi.zip** into **roms** (or choose it when asked).
4. Double-click **KOF_XI.command**.

**Why step 2.** The game is not signed with an Apple developer account, so macOS blocks every downloaded program file: the launcher, the game and each library in **lib**. That command removes the download mark from the whole folder; only run it on a ZIP downloaded from this repository's releases. Without it, you have to open **System Settings → Privacy & Security** and choose **Open Anyway** once for each blocked file, opening **KOF_XI.command** again each time.

To update, download the new ZIP and copy your **roms**, **data**, **config**, **saves** and **replays** folders into it.

### Building from the source

On Linux, and on Macs the ZIP does not cover, you build the game yourself from this repository: the build translates the program from your own ROM. The Windows files at the top of the repository are not used there.

1. Download the repository (green **Code** button → **Download ZIP**, or `git clone`) for the same version as the other players: the **v9.x** tag of the release.
2. Copy your **kofxi.zip** into **roms**.
3. Run `./jugar.sh` in Terminal. The first time it builds the ROM preparer, prepares the data, builds the game (several minutes) and starts it. Afterwards it starts at once. On macOS you can double-click **KOF_XI.command** instead, which opens Terminal for you.

| Script | Does |
|---|---|
| `./jugar.sh [kofxi.zip]` | Prepares and builds the first time, then plays. |
| `./preparar.sh [kofxi.zip]` | Only prepares the data from your ROM (`data/` and `config/extracted/`). |
| `./compilar.sh [--limpio]` | Only builds (`--limpio` starts from scratch). The build goes to **build/unix**. |
| `./jugar_red.sh` | Netplay from the command line, without the menu (for tests). |

**Requirements.** macOS: Xcode command line tools (`xcode-select --install`) and [Homebrew](https://brew.sh); the scripts offer to install the missing packages (`cmake ninja sdl3 vulkan-headers vulkan-loader molten-vk shaderc python`). Linux: a C++20 compiler (clang preferred), CMake 3.24+, Ninja, Python 3.11+, SDL3, the Vulkan loader and headers, `glslc` and libcurl; the script prints the install command for Ubuntu/Debian, Arch and Fedora.

On a Mac keyboard the function keys may need **Fn** (for example **Fn + F2**), and macOS uses F11 for the desktop: use **Option + Enter** for fullscreen. **UPDATE GAME** is not available on macOS and Linux: download the new version and run `./compilar.sh` again (your `data`, `config`, `saves` and `replays` stay).

**Making the Mac ZIP (for releases).** On a Mac with Apple Silicon that has already prepared its data, check out the release tag and run `source/scripts/empaquetar-mac.sh`. It builds a clean copy of the current commit and leaves the ZIP and `SHA256_macOS.txt` in **dist**; attach both to the release. Keep the Windows `SHA256.txt` unchanged: the Windows updater reads its first hash. The ZIP has no ROM or game data, but `kofxi_boot` contains the translated game code, as any build does.

### Netplay between Windows, macOS and Linux

Since 9.11 the game identifies itself with a **compatibility version**: the version number plus a fingerprint of the source code, for example `9.11+1a2b3c4d`, shown in the netplay log. The official Windows EXE and a Mac or Linux build made from the same release have the same one, so they can play together, as long as both prepared their data from the same ROM. If either differs, the connection is refused and the message shows this PC's version. Everything else works as described in **Netplay**: the menu, the internet code, input delay, rollback and spectators.

- **Start the game from Terminal on macOS** (`./jugar.sh` or **KOF_XI.command**). macOS 15 and later can block an app's access to the local network until you allow it; programs started from Terminal are not affected. Playing over the internet with the code works either way.
- macOS asks once whether the game may accept incoming connections: allow it, as with Windows Firewall.
- A matching version does not prove the two machines simulate exactly the same: the memory comparison every 2 seconds still shows **DESYNC DETECTED** if they ever drift apart. Checking replays (`Verificar_Repeticiones.cmd` on Windows, `./kofxi_boot --verificar-replays` on macOS and Linux) with replays recorded on another system is the quickest way to confirm they match.

Status: the macOS build (Apple M2 Pro, macOS 26) replayed a session recorded on Windows and matched it at every checkpoint. A Linux x86-64 build (Ubuntu 24.04, clang) compiles with these scripts and shows the same compatibility version as the Windows EXE, but has not been played yet. A live match Mac against Windows and the netplay menu on macOS are still being tested.

### Windows kit that builds on your PC

From the **Actions** tab (**Compilar → Run workflow**) GitHub can publish a pre-release named `kit-N` with `KOFXI-kit-<version>.zip`: sources, build tools and the ROM preparer, without game data. Extract it to a short path, put your `kofxi.zip` in `roms`, open `Preparar.cmd`, then `kofxi_boot.exe`. Most players should use the normal release instead.

## Which files to keep

| Location | Purpose |
|---|---|
| `config/kofxi.toml` | Desktop, controls, game, and cheat configuration. The small `game` and `binary` blocks tell the executable which program to load and where to boot. |
| `config/extracted/kofxi_payload.bin` and `data/` | Prepared program and cartridge used by the EXE. If they are missing, the EXE asks for kofxi.zip again. |
| `cache/` | Shader pipelines saved by the game. It can be deleted; it is rebuilt while playing. |
| `replays/` | Saved fights (**.kxr**). They can be copied to another PC with the same version, or deleted. |
| `saves/` | Active port save memories, including `console.bin` and `aw_bios_flash.bin`. Keep this folder to preserve your profile. |
| `saves_red/` | Copy of the host's save memories for the last netplay session. Created by netplay; it can be deleted. |
| `overlays/` | PNG bezels/frames. The configuration selects one by its path. |
| `logs/` | Last session report and startup messages (`startup.log`, and `startup-anterior.log` from the time before). Netplay sessions are kept in `logs/red`. |
| `Verificar_Repeticiones.cmd` | Checks every saved replay against this version (see **Replays**). |
| `sources/` | Build instructions in `BUILD.md`. The source code is in the repository's `source/` folder, and each release also attaches it as `kofxi-port-source.zip`. |
| `tests/RESULTS.md` | Results for this release (the repository also has the menu screenshots). |

Once the game has started, verify your unlocks. You can archive **roms/kofxi.zip**, the BIOS, and the original **nvram** copies outside the kit. If you use Flycast or other games with those files, keep the copy they use.

## Training

**F2 → Training** gathers the practice tools. They work offline and while watching a replay, never in netplay. Two bindable buttons control them during the fight: **Training Rec/Play** (F5, right stick click) and **Training Point** (F6, left stick click); Select (coin) is not used.

**Frame Meter** (off by default). Two rows of cells at the bottom of the game, one per player, like the frame meter of modern fighting games: each cell is one frame (1/60 s) coloured by what the character is doing.

| Colour | Meaning |
|---|---|
| Teal | Startup (the attack cannot hit yet) |
| Red | Active (the attack box can hit) |
| Blue | Recovery |
| Yellow | Hit stun |
| Orange | Block stun |
| Grey blue | Jump, run, dash or roll |
| Dark grey | Neutral (can act) |
| Purple | Any other action |

The number inside each segment is its length in frames. While both characters are frozen by the hit stop (the pause on contact), the meter does not advance; if only one is still frozen, its cell is darker. Above P1 and below P2 the last attack of each player shows **STARTUP** (the frame of the first active frame, as in KOF frame data tables), **ACTIVE** and **RECOVERY**, and on the right the advantage **ON HIT** or **ON BLOCK** (green in your favour, red against). The meter starts when either player leaves neutral and stops after 20 frames with both idle; it stays on screen until the next attack. Kyo's normals were checked against the KOF XI frame data on [wiki.hardedge.org](https://wiki.hardedge.org/index.php?title=Kyo_Kusanagi(KOFXI)) (startup, active frames and advantage on hit and on block match).

**Frame log.** `Registrar_Cuadros.cmd` (or `kofxi_boot.exe --registrar-cuadros`) opens the game and writes, for every fight offline or every replay you watch, a frame-by-frame CSV of both characters, a summary of every attack and a raw memory dump to **logs/cuadros**. It is a research tool for the frame meter and future training features; send those files if the meter shows something odd.

**Hitboxes** (off by default) draws the collision boxes of both characters over the game.

**Join P2** inserts a coin and presses Start on the P2 side, so a second player (or the dummy) joins without touching the coin button. **Control → Swap** makes you play the P2 character with the P1 controller.

### Dummy

**F2 → Training → Dummy** turns the CPU (or any side) into a practice dummy.

| Row | Options |
|---|---|
| Dummy | Off, P1, P2 or both. |
| Guard | No, Always, After 1st hit (to check whether a combo is real: if the dummy blocks the second hit, there was a gap), Random. When the dummy blocks after the first hit, the screen shows the gap in frames. |
| Guard Type | Stand or crouch guard. |
| Stance | Stand, crouch, jump, jump forward, jump back. Holding a direction on that side's controller overrides it. |
| Reversal | Off, after block, after hit, on wakeup, or all: the dummy plays the selected recording slot as soon as it can act. |
| Rev Timing | Shift the reversal by frames when the automatic timing is early or late. |

After a reversal the screen shows **REVERSAL F#** (the frame it came out), **MISSED**, or, when the reversal is an airborne move such as the backdash (airborne from frame 1 in XI) and the attack still connects, **AIR RESET** or **HIT ON GROUND**. Reversal on wakeup is reliable; **after block it is still experimental** and may come out late on some moves — logs from the frame log help us tune it.

### Recording

**F2 → Training → Recording** has 4 slots. Each slot is saved in **saves/training** and survives restarts.

| Row | Options |
|---|---|
| Slot | 1 to 4, with the length of each recording. |
| Rec Type | Normal (records from GO) or Reversal (records the inputs you hold *before* GO, like the KOF XIII button-hold trick, so the input lands in the reversal window). |
| Countdown | 0 to 5 seconds: 3, 2, 1, GO before recording starts, so there is no gap after you press the button. |
| Align | Auto (aligns the playback on your last press) or GO (plays exactly as recorded). |
| Playback | Once, repeat, random slot or random repeat. |
| Record / Play / Clear Slot | The same as the training button below, from the menu. |

The **Training Rec/Play** button (F5, right stick click): a tap plays the slot (another tap stops it). A double tap arms the recording (**REC** on screen, you control the dummy's side); a tap starts it (with the countdown, if set) and another tap stops and saves it. A double tap while recording cancels without saving.

### Battle point and TAKE OVER

The **Training Point** button (F6, left stick click): hold it for half a second to save the current moment of the fight, tap it to go back to that moment. Practise the same situation as many times as you want.

While watching a replay, **Training → TAKE OVER** (or a tap of Training Point) lets you take control of P1 or P2 from that moment, like the replay takeover of SF6. **Other Side** chooses who plays the opponent: the replay itself, the dummy, or a second controller. Then **Retry** (tap Training Point) goes back to the takeover point, and **Back to Replay** (hold Training Point) continues the replay where it was.

## Window, frame art and info panels

**F2 → System → Window** chooses the shape of the picture, windowed and in fullscreen:

- **16:9** (default): a 1280 x 720 window with the 4:3 game in the middle and the frame art at the sides.
- **4:3**: only the game, without frame art. In fullscreen on a wide monitor the sides stay black.

Dragging the window border resizes it by hand without changing the setting. **On-screen Info → Frame Art** (or **F8**) shows or hides the PNG frame.

**Info panels.** When there is room at each side of the game (about 120 pixels or more), the information goes into **side panels**: over the frame art in 16:9, or over the black bars in 4:3 fullscreen. P1 is on the left and P2 on the right. Text grows with the space available, so on a 3:2 laptop screen it is smaller than on a 16:9 monitor. Each section is turned on or off in **F2 → On-screen Info** (the netplay-only ones in **F2 → Netplay → Netplay Info**, and the replay notice in **F2 → Replays**):

| Section | Shows |
|---|---|
| Players | **OFF**, **NAME** or **NAME + SCORE** (**F7** goes through them). Offline, P1 uses the **Name** from Netplay and P2 the **P2 Name** on this page; without a name it reads PLAYER 1 / PLAYER 2. Against the CPU your name goes on your side and the other says CPU. Offline the score is not counted yet. |
| P2 Name | Name of player 2 offline. Type it on the keyboard, or press Enter and use the arrows on a gamepad. |
| Team Names | The three characters of each side during a fight. The leader has a green **L** badge and its name in green, like its gauge in the game. |
| Input History | One row per change: the direction as on a number pad, an arrow, boxes for A–E, **ST** and **CO**, and how many frames it lasted. Since 9.11 it is visible at all times (character select, game menus and fights) and starts empty at each fight; it works offline, in netplay, in replays and while watching a match. In netplay it shows only confirmed inputs, a few frames behind (the rollback window), never predicted ones. The CPU side has no buttons, so it shows no history during the fight. |
| FPS + Stats | The FPS line (**F10**) and, in netplay, ping, input delay and rollback. |
| Stats Detail, Spectator Count, Live Info | Netplay only (**F2 → Netplay → Netplay Info**): jitter and rollback average, how many people are watching, and the notice while you watch a match. **Replay Info** in **F2 → Replays** is the same notice for replays. |

If every section is off, the panel is not drawn and only the frame art remains. Without side room (4:3 window, a 5:4 monitor or a very small window) names, ping and spectators go over the game as before, without Team Names and without the input history of your own fight; replays still show the input history over the game. Menus, the combo damage and large notices always go over the game.

**Combo damage.** From the second hit, the damage of the current combo appears in a box above HIT COMBO, for example **45 DMG**, in the game's own units (112 is one character's full life). It is always on, offline and in netplay.

**Console and fullscreen.** Edit the **[escritorio]** section of the TOML while the game is closed:

~~~toml
[escritorio]
mostrar_consola = false
pantalla_completa = false
mostrar_overlay = true
archivo_overlay = "overlays/kofxi.png"
~~~

Setting **mostrar_consola** to **true** enables the console on the next launch. You can also use **--console** or **--no-console** for a single session. **F2 → System → Display Mode** chooses **Windowed** or **Fullscreen**; **F11** and **Alt+Enter** toggle the same modes, and both save your choice to **pantalla_completa**. Put your own 1920 x 1080 frame at `overlays/kofxi.png`, or set **archivo_overlay** to another file.

**If the game closes by itself.** It writes `logs/crash.dmp` and a note in `logs/startup.log`. Send both files along with what you were doing.

The long **[functions]** list and **symbols.tsv** are located in the sources under **recomp/games/kofxi/**. The translator uses those addresses and names to build the EXE. The distributed port uses the already-compiled code. The optional **--launch-menu** parameter opens the same menu before playing.

## Performance with Vulkan

In **F2 → System → Scale**, **1x** uses the internal 640 x 480 resolution even when playing in fullscreen. The port scales the image to fit the monitor. **Filter → SHARP+** keeps pixels square and only softens the edge between them when the scale is not a whole number (at whole-number scales it looks exactly like SHARP); **SMOOTH** blurs the whole image. Menus, the side panels, the FPS line and the combo damage are drawn at the window's resolution, so they stay crisp with any filter. Shader pipelines are kept in **cache/** after the first run, so new effects do not stutter the next time. You can check the FPS and relative game speed with **F10**.

**System → Input Lag.** **LOW** (default) shows each frame as soon as the game finishes it and reads the controls just before the next one. In tests the time the program adds between reading the controls and handing the picture to the screen dropped from about 17 ms (**CLASSIC**, the previous order) to 5–7 ms, on both test PCs and in netplay. CLASSIC is kept for comparison. Every 30 s **startup.log** writes a `latencia:` line with the average and the peak.

**System → Run-Ahead** (offline only; it switches itself off in netplay). KOF XI draws the result of a button press two frames after it reads it; this port already shows each drawing at once, without the extra frame the board's double buffering adds. **1 FRAME** removes one more frame (16 ms): every frame the game is saved, run one frame further with the same input (silently), that frame is shown and the game goes back. It costs emulating one extra frame per frame (no extra drawing). Off by default. In scenes where the game itself skips frames (transitions, loading between rounds) the normal frames are shown, so the picture never freezes. If the PC cannot keep up (more than 20% of frames over 16.7 ms in 2 s), it switches itself off and comes back after 30 s without trouble; startup.log records each change. **2 FRAMES** is disabled since 9.8: it caused stutters between rounds and will return when that is fixed; a saved value of 2 becomes 1. Measured work per frame (limit 16.7 ms): 4.6–5.7 ms without run-ahead and 5–10 ms with 1 on the two test PCs.

On laptops with two GPUs, **System → GPU** chooses the integrated or dedicated one (the `KOFXI_GPU` environment variable, `integrada` or `dedicada`, overrides it for one session). At 640 x 480 the game is limited by the CPU, not the GPU: an integrated Radeon 680M runs it as fast as an RTX 3070 Ti. Results for this release are in **tests/RESULTS.md**.
