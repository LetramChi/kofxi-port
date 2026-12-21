# KOF XI Atomiswave PC port — Manual

How to install, play and use every feature of the port. For building it yourself see [BUILDING.md](BUILDING.md); for what changed in each version see [CHANGELOG.md](../CHANGELOG.md).

1. [Getting started](#getting-started)
2. [The menu (F1)](#the-menu-f1)
3. [Keys and controls](#keys-and-controls)
4. [Picture and window](#picture-and-window)
5. [Training](#training)
6. [Practice](#practice)
7. [Replays](#replays)
8. [Netplay](#netplay)
9. [Updating](#updating)
10. [Files and folders](#files-and-folders)
11. [Troubleshooting](#troubleshooting)

## Getting started

You need your own **kofxi.zip**, the Atomiswave set of The King of Fighters XI (the same one Flycast and MAME use). The port does not include the game's data.

### Windows

1. Download `KOFXI_<version>_Windows_x64.zip` from the [Releases](https://github.com/LetramChi/kofxi-port/releases/latest) page and unzip it to a folder you can write to (not *Program Files*).
2. Open **KOFXI.exe**. The first time it asks for your **kofxi.zip** (the Atomiswave set, the same one Flycast and MAME use), checks it and prepares the game in a few seconds, then starts. If **kofxi.zip** is already in **roms** or next to the EXE, or you drag it onto the EXE, it does not ask. This happens only once. No Python is needed.

**KOFXI.exe** sits in the root of the game folder, next to **SDL3.dll**, **libc++.dll** and **libunwind.dll**, and carries the same icon as the KOF XI PS2 port. Since 0.9.16 the kit no longer includes **kofxi_boot.exe**: point shortcuts and front ends (RetroFE, CoinOPS, Playnite) to **KOFXI.exe**. Updating from an older version moves the old **kofxi_boot.exe** to the **backup** folder. The game uses Vulkan and boots into the original arcade flow. Player 2 joins by inserting a coin and pressing Start.

**Flycast unlocks.** To bring them over, put **kofxi.zip.nvmem** and **kofxi.zip.nvmem2** next to your kofxi.zip or in **nvram** before the first start. For `nvmem2` the BIOS **awbios.zip** (or **bios0.ic23**) must be in that same folder. An existing profile in **saves** is never overwritten. Once the game has started, check your unlocks. Then you can archive **roms/kofxi.zip**, the BIOS and the original **nvram** copies outside the game folder (if Flycast or other games use those files, keep the copy they use).

### Mac (Apple Silicon)

For Macs with Apple Silicon and macOS 26 or later, without installing anything else:

1. Download `KOFXI_<version>_macOS_arm64.zip` from the release and unzip it.
2. Copy your **kofxi.zip** into **roms** (or choose it when asked).
3. Double-click **KOF_XI.command**.

The game is not signed with an Apple developer account, so the first time macOS blocks it: open **System Settings → Privacy & Security**, choose **Open Anyway** and open **KOF_XI.command** again. The launcher then allows the rest of the folder. If macOS keeps blocking other files (for example the libraries in **lib**), open **Terminal**, type `xattr -dr com.apple.quarantine ` with a space at the end, drag the game folder onto the window and press **Enter**. Only do this with a ZIP downloaded from this repository's releases.

To update, download the new ZIP and copy your **roms**, **data**, **config**, **saves** and **replays** folders into it.

On a Mac keyboard the function keys may need **Fn** (for example **Fn + F1**), and macOS uses F11 for the desktop: use **Option + Enter** for fullscreen.

### Steam Deck and Linux (AppImage)

For the Steam Deck and other Linux PCs (x86-64 with Vulkan; SteamOS 3.6 or later, or a distribution with glibc 2.38 or later), without building anything:

1. In **Desktop Mode**, make a folder for the game, for example **Home → Games → KOFXI**, and put `KOFXI_<version>_Linux_x86_64.AppImage` from the release in it.
2. Make a **roms** folder inside and copy your **kofxi.zip** into it (or choose it when asked).
3. Right-click the AppImage → **Properties → Permissions** → tick **Is executable**.
4. Double-click it once in Desktop Mode: the first time it prepares the data from your ROM (a few seconds) and starts the game.
5. To play in **Game Mode**: right-click the AppImage → **Add to Steam**. In Game Mode, open its controller settings and use the **Gamepad** layout.

Everything the game writes (**data**, **config**, **saves**, **replays**, **logs**) stays in that folder, next to the AppImage, as on Windows. If the folder cannot be written, the game uses `~/.local/share/kofxi`. To update, replace the AppImage with the new one; your folders stay. `--preparar` prepares the data again (for example after changing the ROM). The AppImage brings its own SDL3; Vulkan, the audio and libcurl are the system's. Its netplay compatibility version is the same as the Windows EXE of the same release.

### Other systems

On other Linux PCs, and on Macs the ZIP does not cover, the game is built from this repository with `./jugar.sh`: see [BUILDING.md](BUILDING.md).

## The menu (F1)

**F1** (or the **Guide** button on a gamepad: Xbox, PS or Home) opens the menu and pauses the game. **F1 → Controls → Menu Button** adds a chord for controllers without Guide or where Windows takes it: **SELECT + RB** (the default before 0.9.17) or **SELECT + START** (as in the PS2 port); Guide always works. On a Steam Deck the Steam button belongs to Steam, so there the default is **SELECT + START** (since 0.9.18). On Windows the Xbox Game Bar may open with Guide instead: turn it off in **Settings → Gaming → Xbox Game Bar**, or use a chord. It is laid out like the menu of the KOF XI PS2 port: on the left the actions and the categories, on the right the options of the highlighted category with their values, and at the bottom what the highlighted line does and the keys to use. The version appears at the top right (for example **V0.9.16**). The game checks GitHub once at startup; when a newer version is published, the left column shows **UPDATE GAME** (see [Updating](#updating)). Set `KOFXI_UPDATE_CHECK=0` to skip the check.

| Left column | What is on the right |
|---|---|
| Resume | Back to the game. The cursor starts here, so **F1** then **Enter** resumes at once. |
| Video | **Full Screen** (F11), **Window Shape** (16:9 or 4:3), **Overlay Beside the Picture**, **Overlay Image**, **P1 / P2 Labels**, **Resolution** (1x, 2x, 3x; at the next start), **Picture Look** (F2: **SHARP**, **SHARP+**, **SMOOTH** or **CRT**) and **Textures**. See [Picture and window](#picture-and-window). |
| On-screen Info | What the port shows over the game in every mode: **Players** (names and score), **P2 Name**, **Team Names**, **Input History** (F3) and **FPS + Stats**. The combo damage is always shown. |
| Training | Tools to look at the game in any mode, offline and in replays (hidden in netplay), as in the KOF XI PS2 port: **Frame Meter** (F6), **Meter Position**, **Hitboxes** (F7), **Boxes With Picture**, **Speed**, **Pause** (F10) and **One Frame On** (F12). See [Training](#training). |
| Practice | Offline only (hidden in netplay). **Join P2**, **Control** (swap sides), **Dummy** and **Recording** (see [Practice](#practice)), then **CPU STOP** (the CPU stands still) and life, super and TAG per player. While watching a replay it also offers **TAKE OVER**. |
| Game | The rules of the match (before 9.13, **Cheats**): **ARCADE BOARD** (since 0.9.25: the board's own settings, saved in its backup as its TEST menu does: **FREE PLAY**, off by default, no coins and Start plays; **ATTRACT SOUND**; **AUDIO** stereo or mono, applied on the next start; and, to read only, **CREDITS**, **COINS IN** and **GAMES PLAYED** from the board's bookkeeping; offline only), all bosses, duplicate characters, LDM with any character, stage, win limit, round time, **TIME STOP** (the round clock stands still), **SELECT TIME** (infinite time in character, leader and order select) and JUDGEMENT. Offline only. |
| Controls | Since 0.9.27 laid out as in the PS2 port. **Player** (1 or 2) and **Device** (that player's gamepad or the keyboard) choose who the next rows are for: **Change Keys** (the buttons: Start, Coin, A–E, directions, Service, Test, and reset), **Quick Remap** (maps A–E, Start and Coin one by one) and **Test Controller** (what the controller sends). Then **Dead Zone** (how far a stick must move to count; all gamepads), **Menu Button** and **Opposite Directions** (SOCD, see [below](#opposite-directions-socd)), and **Swap Controllers** (P1's gamepad becomes P2's and the other way round). |
| System | **Latency Mode** (low / classic; called Input Lag before 0.9.27.1), **Run-Ahead** (off / auto / 1 frame, offline only), **Present** (vsync / immediate / mailbox), **Graphics Card** (auto / integrated / dedicated; at the next start), **Master Volume** (F9 mutes), **Report a Problem** (see [Troubleshooting](#troubleshooting)) and **Board Test** (the Atomiswave TEST menu; asks twice; leaving it restarts the game; offline only; Run-Ahead turns itself off while you are in it). Since 0.9.26.1 a new installation starts with **AREA OTHER, LANGUAGE ENGLISH, DIFFICULTY 6, BLOOD ON**, and netplay always uses those settings, whatever each player has in their own TEST menu. In the TEST menu, **CONFIGURATION** has the board's **AREA** (JAPAN, NORTH AMERICA, EUROPE, OTHER) and **LANGUAGE**. |
| Netplay | Play against another PC on the local network or over the internet, or watch a match as a spectator (beta). **Netplay Info** holds what only matters online. See [Netplay](#netplay). |
| Replays | With **Save Replays** on (off by default), every fight you play is saved by itself. Pick one to watch it. See [Replays](#replays). |
| Update Game | Only when a newer version is published. Downloads and installs it, then restarts. See [Updating](#updating). |
| Restart Game | Starts the game again from the boot. Asks once (**REALLY RESTART?**). |
| Quit Game | Closes the game. Asks once (**REALLY QUIT?**). |

**Gamepads keep their player (since 0.9.25).** The first gamepad connected is P1 and the second P2, and each one keeps its player: if a gamepad disconnects (a cable, a Bluetooth drop, a flat battery), the other one does not move, and when it comes back it is the same player again, also in the middle of a netplay match. A message at the top shows **P1 CONTROLLER DISCONNECTED** and **P1 CONTROLLER RECONNECTED**. A different gamepad plugged in takes the first free player, so with one gamepad a replacement is still P1. Gamepads are recognised by their serial number, by Steam Input on the Steam Deck, or else by their model: two identical gamepads without a serial number may come back swapped if both disconnect. **Controls → Change Keys → Swap Controllers** swaps them by hand.

**Keys.** Up/Down choose. **Right** or **Enter** opens a category; on an option, **Left/Right** change its value and **Enter** changes it or does it. **Esc**, the gamepad's right button or **Left** on a line without a value go back to the left column, with the cursor on the category you left. From the left column, **Esc** resumes the game. **F1** also closes the menu; the next **F1** reopens it where you left it. During a netplay match **F1** always opens on **NETPLAY**, on its first line. The **mouse** works too: the pointer highlights a line, the left button chooses it, the right button goes back and the wheel moves. Options marked **RESTART** are saved at once and used the next time the game starts. While binding a button, **Esc** cancels the capture (on the KEYBOARD page the gamepad's right button also cancels) and **Del** leaves the row unbound ("--"), for example to disable Service or Test. **Select** inserts a coin when released; it is never used by the menu or the training tools.

The menu uses the same look as the PS2 port's: a dark panel over the game with an orange accent. Changes are saved to **config/kofxi.toml** (controls) and **settings.txt** (the rest). If **config/kofxi.toml** is missing, the game creates it again with the factory settings (all cheats off). Buttons still held when a menu closes do not reach the game until you release them.

## Keys and controls

### Function keys

All function keys, F1 to F12. Since 9.13 they are the same as in the KOF XI PS2 port:

| Key | Function |
|---|---|
| F1 | The menu (**Guide** on a gamepad, or the chord chosen in **Controls → Menu Button**). In netplay the game keeps running while the menu is open. |
| F2 | **Picture Look**: SHARP, SHARP+, SMOOTH and CRT in turn. |
| F3 | **Input History** on or off. |
| F4 | **Training Rec/Play** (gamepad: right stick click). Bindable in **Controls → Change Keys**. |
| F5 | Save the training point (like holding **Training Point**). |
| F6 | **Frame Meter** on or off. |
| F7 | **Hitboxes** on or off. |
| F8 | Back to the training point (like a tap of **Training Point**). |
| F9 | Mute or unmute without changing the saved volume. |
| F10 | **Pause**: the game stops with no menu over it; F10 again goes on. |
| F11 | Fullscreen or windowed (also **Alt + Enter**). **Ctrl + F11** captures the presented frame. |
| F12 | **One frame on**: pauses the game, then moves it one frame each time (held: one frame after another). |
| Print Screen | Screenshot. |
| T or Tab | In netplay: opens the chat line over the game, as in Fightcade. Enter sends, Esc closes. T does not open it if T is one of your game buttons. |

Each F key that changes an option shows its name and new value at the top of the picture for 2 seconds (for example **FRAME METER: ON**). Pause, One frame on, the training point, the frame meter and the hitboxes do nothing in netplay. While watching a replay, F10 and F12 use the replay's own pause and frame step.

Before 9.13, F2 also opened the menu, F7 changed the player names, F8 the overlay and F10 the FPS line: those are now only in the menu (**On-screen Info → Players** and **FPS + Stats**, **Video → Overlay Beside the Picture**). A keyboard layout saved by an older version with the training buttons on F5 and F6 moves them by itself (Rec/Play to F4; Training Point stays on the left stick click, with F5 and F8 on the keyboard).

Other keys: **Esc** goes back in menus, **Enter** confirms. While playing, **Esc** twice within 2 seconds closes the game (the first press only shows PRESS ESC AGAIN TO EXIT). The function keys are fixed, except F4, the default binding of Training Rec/Play.

### Opposite directions (SOCD)

A hitbox-style controller or a keyboard can press left and right (or up and down) at the same time, which an arcade stick cannot. **F1 → Controls → Opposite Directions** (since 0.9.19) decides what the game gets:

| Value | Left + Right | Up + Down |
|---|---|---|
| **NEUTRAL** (default) | neither | neither |
| **UP PRIORITY** | neither | up (the usual hitbox rule) |
| **LAST INPUT** | the one pressed last | the one pressed last |
| **OFF** | both, as before 0.9.19 | both |

It applies to both players on this PC, before the input reaches the game, netplay, replays and the input history, so in netplay each player uses their own setting. If your controller already cleans SOCD (many hitbox firmwares do), any value gives the same result. **Test Controller** shows what the controller sends, before this step.

### Default buttons

Since 9.11 the factory buttons follow the official arcade layout, in two rows: **A C E** on top and **B D** below (A light punch, C heavy punch, E blowback; B light kick, D heavy kick).

| | Top row | Bottom row |
|---|---|---|
| Game | A · C · E | B · D |
| Keyboard | A · S · D | Z · X |
| Gamepad | X · Y · RB | A · B |

An existing installation keeps the buttons saved in its **config/kofxi.toml**. To go back to the factory layout, use **Controls → Change Keys → Reset this device**.

**Board TEST and SERVICE.** Since 9.9.1 they have no key or button by default: a stray press in the middle of a fight opened the board menu and restarted the game. Use **F1 → System → Board Test**, or bind them in **Controls → Change Keys** (rows SERVICE and TEST). Installations from 9.9 or older keep their old keys (F3, F4, F5, 9 and the stick clicks); clear them in Controls → Change Keys with **Del** if you want.

## Picture and window

**F1 → Video → Window Shape** chooses the shape of the picture, windowed and in fullscreen:

- **16:9** (default): a 1280 x 720 window with the 4:3 game in the middle and the overlay at the sides.
- **4:3**: only the game, without overlay or side panels (names, teams, input history, results). In fullscreen on a wide monitor the sides stay black; **FPS + Stats** shows on the picture (since 0.9.27.1; before, the side panels still showed in fullscreen).

Dragging the window border resizes it by hand without changing the setting. **Video → Overlay Beside the Picture** shows or hides the overlay.

**Overlay image** (9.13, as in the PS2 port) chooses the art beside the picture:

- **KOFXI.PNG** (default): `overlays/kofxi.png`, or the file set in **archivo_overlay**.
- **BUILT-IN**: art drawn by the port itself, with no image file: dark fine diagonal stripes and an orange line along the picture. It is drawn at the window's size, so the line always sits on the edge of the game.
- Any other **.png** in the same folder as kofxi.png (for example your own 1920 x 1080 art).

As in the PS2 port, the art is the background of the window and the game is drawn over it, so the middle of the image does not matter. A PNG covers the window (scaled up to fill it, centred) and only its two sides are used, darkened a little so the text on the panels reads on any image. It is redrawn only when the window changes size or another image is chosen.

The side panels go over whichever art you choose. **P1 / P2 Labels** shows or hides the P1 and P2 tags at the top of each panel. If a PNG cannot be read, the built-in art is used.

**Info panels.** When there is room at each side of the game (about 120 pixels or more), the information goes into **side panels**: over the overlay art in 16:9, or over the black bars in 4:3 fullscreen. P1 is on the left and P2 on the right. Text grows with the space available, so on a 3:2 laptop screen it is smaller than on a 16:9 monitor. Each section is turned on or off in **F1 → On-screen Info** (the netplay-only ones in **F1 → Netplay → Netplay Info**, and the replay notice in **F1 → Replays**):

| Section | Shows |
|---|---|
| Players | **OFF**, **NAME** or **NAME + SCORE**. Offline, P1 uses the **Name** from Netplay and P2 the **P2 Name** on this page; without a name it reads PLAYER 1 / PLAYER 2. Against the CPU your name goes on your side and the other says CPU. Offline the score is not counted yet. |
| P2 Name | Name of player 2 offline. Type it on the keyboard, or press Enter and use the arrows on a gamepad. |
| Team Names | The three characters of each side during a fight, in the order they fight, in capitals and lower case. The leader has a green **L** badge and its name in green, like its gauge in the game; the one on screen has a gold **>** in front and is white (green if it is the leader), the ones waiting are grey and a knocked-out one turns dark red (as in the KOF XI PS2 port). Outside the fight (character select, the winner screen) the last fight's team stays until the next fight starts. |
| Input History | Under its own **INPUTS** title since 0.9.17. One row per change: the direction as on a number pad, an arrow, boxes for A–E, **ST** and **CO**, and how many frames it lasted. Since 9.11 it is visible at all times (character select, game menus and fights) and starts empty at each fight; it works offline, in netplay, in replays and while watching a match. In netplay it shows only confirmed inputs, a few frames behind (the rollback window), never predicted ones. The CPU side has no buttons, so it shows no history during the fight. |
| FPS + Stats | The FPS line with the latency readout (**LATENCY n MS**, see [Performance](#performance)) and, in netplay, ping, input delay and rollback. |
| Stats Detail, Spectator Count, Live Info, Stream Files | Netplay only (**F1 → Netplay → Netplay Info**): jitter and rollback average, how many people are watching, and the notice while you watch a match. **Replay Info** in **F1 → Replays** is the same notice for replays. |

If every section is off, the panel is not drawn and only the overlay art remains. Without side room (4:3 window, a 5:4 monitor or a very small window) names, ping and spectators go over the game as before, without Team Names and without the input history of your own fight; replays still show the input history over the game. Menus, the combo damage and large notices always go over the game.

**Combo damage and stun.** From the second hit, the damage of the current combo appears in a box under HIT COMBO, for example **45DMG**, in the game's own units (112 is one character's full life), and next to it, in yellow, the stun the combo dealt, for example **38STUN** (the stun gauge is also 112; at 112 the opponent is dizzy). It is always on, offline and in netplay.

### Fullscreen and console

**Console and fullscreen.** Edit the **[escritorio]** section of the TOML while the game is closed:

~~~toml
[escritorio]
mostrar_consola = false
pantalla_completa = false
mostrar_overlay = true
archivo_overlay = "overlays/kofxi.png"
~~~

Setting **mostrar_consola** to **true** enables the console on the next launch. You can also use **--console** or **--no-console** for a single session. **F1 → Video → Full Screen** chooses **Windowed** or **Fullscreen**; **F11** and **Alt+Enter** toggle the same modes, and both save your choice to **pantalla_completa**. Put your own 1920 x 1080 frame at `overlays/kofxi.png`, or set **archivo_overlay** to another file.

### Performance

In **F1 → Video → Resolution**, **1x** uses the internal 640 x 480 resolution even when playing in fullscreen. The port scales the image to fit the monitor. **Picture Look → SHARP+** keeps pixels square and only softens the edge between them when the scale is not a whole number (at whole-number scales it looks exactly like SHARP); **SMOOTH** blurs the whole image. **CRT** draws the game's 480 lines as the scanlines of a tube screen, with a light mask of red, green and blue columns (the same look as the KOF XI PS2 port); it shows best at 1080 rows and above. Menus, the side panels, the FPS line and the combo damage are drawn at the window's resolution, so they stay crisp with any filter. Shader pipelines are kept in **cache/** after the first run, so new effects do not stutter the next time. You can check the FPS and relative game speed with **F1 → On-screen Info → FPS + Stats**.

**System → Latency Mode** (called Input Lag before 0.9.27.1). **LOW** (default) shows each frame as soon as the game finishes it and reads the controls just before the next one. In tests the time the program adds between reading the controls and handing the picture to the screen dropped from about 17 ms (**CLASSIC**, the previous order) to 5–7 ms, on both test PCs and in netplay. CLASSIC is kept for comparison. Every 30 s **startup.log** writes a `latencia:` line with the average and the peak.

**System → Run-Ahead** (offline only; it switches itself off in netplay). KOF XI draws the result of a button press two frames after it reads it; this port already shows each drawing at once, without the extra frame the board's double buffering adds. **1 FRAME** removes one more frame (16 ms): every frame the game is saved, run one frame further with the same input (silently), that frame is shown and the game goes back. It costs emulating one extra frame per frame (no extra drawing). Off by default. In scenes where the game itself skips frames (transitions, loading between rounds) the normal frames are shown, so the picture never freezes. If the PC cannot keep up (more than 20% of frames over 16.7 ms in 2 s), it switches itself off and comes back after 30 s without trouble; startup.log records each change. **2 FRAMES** is disabled since 9.8: it caused stutters between rounds and will return when that is fixed; a saved value of 2 becomes 1. Measured work per frame (limit 16.7 ms): 4.6–5.7 ms without run-ahead and 5–10 ms with 1 on the two test PCs.

**AUTO** (since 0.9.23) starts with run-ahead off and turns it on by itself only if this PC shows room for it: 10 seconds in a row with the work of every frame under 16 ms and under 5 ms on average. From there it behaves like **1 FRAME**, including switching itself off when the PC cannot keep up. In both modes, a cut in the sound while run-ahead is working switches it off for two minutes. `startup.log` says when AUTO turns it on, or why it stays off.

**Latency readout** (since 0.9.23; **LATENCY** since 0.9.27.1, before **LAG**). With **On-screen Info → FPS + Stats** on, the line also shows **LATENCY n MS**: how long what was read from the controller takes to reach the screen on this PC, averaged over the last second. Its colour says how good it is:

| Colour | Value | Meaning |
|---|---|---|
| Green | up to 10 ms | Excellent: less than a frame |
| Yellow | 11–17 ms | Good: up to one frame |
| Orange | over 17 ms | More than a frame: try **Latency Mode LOW**, **Present IMMEDIATE** or **MAILBOX**, or full screen |

It does not include the frames the game itself takes to react (that is the original game, the same on the arcade board) or your monitor, so use it to compare settings (Latency Mode, Present, graphics card), not as the total. **RA1** next to it means run-ahead is taking one frame (16 ms) off right now, on top of this number.

On laptops with two GPUs, **System → GPU** chooses the integrated or dedicated one (the `KOFXI_GPU` environment variable, `integrada` or `dedicada`, overrides it for one session). At 640 x 480 the game is limited by the CPU, not the GPU: an integrated Radeon 680M runs it as fast as an RTX 3070 Ti.

## Training

**F1 → Training** has the tools to look at the game (frame meter, hitboxes, slow motion and pause) in any mode, offline and in replays. **F1 → Practice** has the dummy, the recording and the fight helpers. Neither works in netplay. Two bindable buttons control the practice tools during the fight: **Training Rec/Play** (F4, right stick click) and **Training Point** (left stick click; on the keyboard F5 saves the point and F8 goes back to it); Select (coin) is not used.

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

**Hitboxes** (off by default) draws the collision boxes of both characters and of their projectiles over the game, in the colours of odabugs' hitbox viewer (the ones Mad Gear and the International version use): attack red, hurt blue, proximity guard dark yellow, throw magenta and push green (outline only). A small white cross marks the origin of each one. A projectile also counts as its owner's attack in the frame meter, and the meter starts again at each round's intro.

**Boxes With Picture** (on by default): the boxes are held back one frame, so they sit on the fighters as drawn. Off, they are shown as the game has them at the end of a frame, one frame ahead of the picture.

**Meter Position**: **BOTTOM** (under the fighters, over the power gauges) or **TOP** (under the life bars). Saved.

**Speed**: slow motion at **100%**, **75%**, **50%** or **25%**, to look at a move. The sound slows down (and gets lower) with it. Offline only, and only for this run: the game always starts at 100%. Replays keep their own speeds.

**Pause** (F10) stops the game with no menu over it, so the boxes and the meter can be looked at; F10 again goes on. **One Frame On** (F12) pauses the game if it runs, then moves it on one frame each time; held, one frame after another. Both close the menu when chosen there.

The frame meter and the hitboxes show only during a fight, from the moment the fighters appear until the fight ends; they are hidden during the stage intro, between fights and while the game loads.

## Practice

**Join P2** inserts a coin and presses Start on the P2 side, so a second player (or the dummy) joins without touching the coin button. **Control → Swap** makes you play the P2 character with the P1 controller.

### Dummy

**F1 → Practice → Dummy** turns the CPU (or any side) into a practice dummy.

| Row | Options |
|---|---|
| Dummy | Off, P1, P2 or both. |
| Guard | No, Always, After 1st hit (to check whether a combo is real: if the dummy blocks the second hit, there was a gap), Random. When the dummy blocks after the first hit, the screen shows the gap in frames. |
| Guard Type | Stand or crouch guard. |
| Stance | Stand, crouch, jump, jump forward, jump back. Holding a direction on that side's controller overrides it. |
| Reversal | Off, after block, after hit, on wakeup, or all: the dummy plays the selected recording slot as soon as it can act. |
| Rev Timing | Shift the reversal by frames when the automatic timing is early or late. |

After a reversal the screen shows **REVERSAL F#** (the frame it came out), **MISSED**, or, when the reversal is an airborne move such as the backdash (airborne from frame 1 in XI) and the attack still connects, **AIR RESET** or **HIT ON GROUND**. Reversal on wakeup is reliable; **after block it is still experimental** and may come out late on some moves; the [frame log](#troubleshooting) helps tune it.

### Recording

**F1 → Practice → Recording** has 4 slots. Each slot is saved in **saves/training** and survives restarts.

| Row | Options |
|---|---|
| Slot | 1 to 4, with the length of each recording. |
| Rec Type | Normal (records from GO) or Reversal (records the inputs you hold *before* GO, like the KOF XIII button-hold trick, so the input lands in the reversal window). |
| Countdown | 0 to 5 seconds: 3, 2, 1, GO before recording starts, so there is no gap after you press the button. |
| Align | Auto (aligns the playback on your last press) or GO (plays exactly as recorded). |
| Playback | Once, repeat, random slot or random repeat. |
| Record / Play / Clear Slot | The same as the training button below, from the menu. |

The **Training Rec/Play** button (F4, right stick click): a tap plays the slot (another tap stops it). A double tap arms the recording (**REC** on screen, you control the dummy's side); a tap starts it (with the countdown, if set) and another tap stops and saves it. A double tap while recording cancels without saving.

### Training point and TAKE OVER

The **Training Point** button (left stick click): hold it for half a second to save the current moment of the fight, tap it to go back to that moment. On the keyboard, **F5** saves it and **F8** goes back. Practise the same situation as many times as you want.

While watching a replay, **TAKE OVER** lets you take control of P1 or P2 from any moment, like the replay takeover of SF6: a real situation from a fight to practise again (getting out of pressure, punishing what you did not punish, trying another answer).

1. Watch the replay up to the moment you want. Pause it there if you like, and go back 5 seconds or frame by frame to reach it.
2. Open **F1 → Practice → TAKE OVER**, or tap **Training Point** (left stick click; **F8** on the keyboard).
3. Choose the side you play and **Other Side**, who plays the opponent: **REPLAY** (exactly what was recorded), **DUMMY** (the Practice dummy, with its settings) or **2ND PAD** (someone with a second controller).
4. You play from that frame. The top of the picture shows, for example, **TAKE OVER P1   OTHER: REPLAY**.

While in TAKE OVER, **Retry** (tap Training Point) goes back to the exact moment you took control, as many times as you want, and **Back to Replay** (hold Training Point) hands control back to the replay, which goes on where it was. **Next KO** and going back are a quick way to get there: jump to a KO, go back 5 seconds and take over just before the combo. Offline only, like the rest of Practice.

## Replays

With **F1 → Replays → Save Replays** on (off by default), every fight is saved by itself to the **replays** folder, offline (versus or against the CPU) and in netplay, on both PCs. A replay keeps the game as it was when the fight started, the buttons of both players and, since 0.9.16, a snapshot of the game's memory every 5 seconds: a few MB per fight. The newest 100 fights or 20 sets are kept, whichever comes first (before 0.9.25: 50 fights); older ones are deleted, and a set is never cut in half.

**Sets (since 0.9.25).** The netplay fights of one set (FT3, FT5, FT10) are listed together: first a **SET** row with the date, the format, the result and the two names (**18/12 11:40 SET  FT5 5-3 PABLO VS TORTITA**), then one **FIGHT** row per fight. **Enter** on the SET row plays every fight of the set one after another, with **FT5  FIGHT 3   2 - 0** between them; **Esc** or **B** stops the whole set. A FIGHT row plays that fight alone. A set that was not finished says **UNFINISHED SET**; a casual session is grouped the same way as a **SESSION**. A set that went on after a reconnection stays one set.

**F1 → Replays** lists them, newest first, with the date, the type (**NET**, **VS** or **CPU**), the two names and the length of the fight; the teams of the selected one appear at the bottom. **Left/Right** change the page. **Enter** plays it. When the replay ends, or when you leave it, you are back on the list with the same replay selected, so you can pick another; the game you were playing waits behind the menu exactly where it was. The first row, **SAVE REPLAYS**, turns recording on or off (off by default; off saves nothing, offline or in netplay). When a fight starts being recorded, **REC: RECORDING THIS FIGHT** shows at the top for a moment. Recording starts when the fighters appear (the stage intro before them is left out) and ends with the fight; the bottom line of the list also shows who won (**WINNER: P1**, from 0.9.16 on).

| While watching | Key or button |
|---|---|
| Pause / continue | **Enter** or **Start** |
| One frame forward / back (paused) | **Right**, **Z** or **A** / **Left** or the pad's **X** |
| 5 seconds forward / back (playing) | the same keys |
| Back to the start | **Q** or **LT** |
| Speed x1, x2, x4 | **Up** / **Down** |
| Next KO (fast forward until the next fighter falls) | **W**, **S**, **RT** or **Y** |
| Back to the list | **Esc**, **X** or **B** |

Going back keeps a full snapshot of the game every 5 seconds in memory while you watch (none goes into the file), so going back takes under a second; you can go back only as far as you have already watched. Going forward 5 s plays fast to that point.

The buttons of each side appear at the sides of the screen, below the combo counter: the direction as on a number pad (**5** neutral, **6** forward to the right, **2** down, **3** down-right...), then **A** to **E**, and in grey how many frames each change lasted. Your save memories are never written while a replay plays. The replay checks itself frame by frame; if it ever drifts from what was recorded (for example a replay made with an older version), **OUT OF SYNC** appears with the time. A fight is not saved if a cheat changes during it. **Replays and new versions (since 0.9.16):** each replay records which version of the fight simulation made it. A new version that only changes menus, the HUD, the picture or netplay keeps the same simulation, so older replays play exactly as before and no warning appears. Replays also keep a snapshot of the game's memory every 5 seconds: if a version that simulates differently drifts from the recording, the replay snaps back to it at the next snapshot (**REPLAY BACK IN SYNC**), so it can be watched to the end. Replays from 0.9.15 and earlier have no snapshots; those made with 0.9.14 or 0.9.15 use the same simulation as 0.9.16. Setting `KOFXI_NO_REPLAYS=1` also turns recording off.

**Checking replays.** `KOFXI.exe --verificar-replays`, from a command prompt in the game folder (`./kofxi_boot --verificar-replays` on macOS and Linux), plays every replay in the **replays** folder at full speed and writes the result to `logs/verificacion-replays.txt`: **IGUAL** (same) when the replay matches what was recorded frame by frame, or **PROBLEMA** with where it drifts. It takes a few seconds per fight; **Esc** stops it. Add a folder to check another one: `KOFXI.exe --verificar-replays D:\other\replays`.

## Netplay

Two PCs can play a versus match with rollback netcode ([GekkoNet](https://github.com/HeatXD/GekkoNet)), on the same home network or over the internet with a match code, without a VPN and without opening ports. Both PCs need **the same version**: the same compatibility version and the same game data prepared from the same ROM. If either differs, the connection is refused with a message. Internet play has been tested between a home connection and a phone hotspot.

**Security (since 0.9.17).** Every session creates new keys (X25519), and everything the two players send each other during the match is encrypted and authenticated (XChaCha20-Poly1305, with [Monocypher](https://monocypher.org)): forged, damaged or repeated packets are dropped. When the guest joins with an internet code, the code is part of the key, and each side checks that the other reached the same key before starting. Only button presses and checks travel between the PCs; saves and settings are never read from the other side. Spectators still receive the match unencrypted. The game runs as native code, so play with people you trust.

**Before you play.** Map your controls on each PC in **F1 → Controls** with **Player 1** (**Quick Remap** is the fastest way) and close the screen to save them, or use the quick remap in **Test Controller** (below). In netplay every player uses the player 1 controls of their own PC, even the one who appears as player 2. Controls are not sent to the other PC.

**Your name.** The first row of **F1 → Netplay** is **NAME**, up to 24 characters (letters, digits, space, `-`, `.` and `|`, for example `SDX | LETRAM`). It starts as the computer name. Type it on the keyboard or paste it with **Ctrl+V**; with a gamepad press the bottom button on the row, change each letter with Up/Down, move with Left/Right and press the button again to finish. Letters are shown in capitals because the game font has no lowercase.

**Router port (since 0.9.21).** When you host or join over the internet with a code, the game asks your router to open its UDP port to this PC (NAT-PMP first, then UPnP) and publishes that address next to the usual one. With the port open, the other player can connect even from a strict network (symmetric NAT), where hole punching alone fails. The opening lasts two hours at most and is removed when the session ends (0.9.21 removed it too early on Windows and left it open on macOS and Linux; fixed in 0.9.22). `logs/startup.log` says what happened (`puerto en el router`): opened, no answer (the router has UPnP and NAT-PMP off, or does not have them), or opened but useless because the router is itself behind the provider's NAT (CGNAT). **F1 → Netplay → Router Port** set to **OFF** skips it. It does nothing on a local network.

**Reconnection (since 0.9.22).** A cut of up to 12 seconds is ridden out as before: the fight freezes and goes on at the same point. After 12 seconds with nothing from the other player, instead of ending the session the game shows **CONNECTION LOST - RECONNECTING...** with a 60-second countdown. The host waits on the same port and the guest looks for it at the address it had; nobody types anything. If they find each other, the match starts again at character select with the score, the set and the streak as they were; the fight that was cut counts for nobody. If not, the session ends as before. **Enter** or **A** stops waiting. It only happens when the connection dropped, not when the other player left or closed the game. It cannot find a player whose public address changed during the cut (for example, a router that came back with another IP): then create a new code. Spectators have to join again.

**Sets, streak and chat (since 0.9.20).**

- **Sets.** The host chooses **F1 → Netplay → Set**: **CASUAL** (the score counts up with no end), **FT3**, **FT5** or **FT10** (first to that many versus wins). The guest gets the host's choice. When someone reaches the target, the **SET OVER** screen comes up over the game (since 0.9.25): who won, the result, a box per fight of the set in the winner's colour and the win streak. Each player chooses **NEW SET** (**A** or **Enter**) or **LEAVE** (**B** or **Esc**); the next set has the same format (to play another one, choose LEAVE and the host changes **Netplay → Set**). When both choose NEW SET, the screen says **STARTING THE NEXT SET...** and about two seconds later both games go back to character select together, in the same session and the same window (since 0.9.26; before, the game restarted and reconnected). The set score is 0 - 0; the total score, the sets won and the streak stay, and a **SET 2 - FT3** notice shows the new set. The SET OVER screen also shows the sets of the session. If the next set cannot start in the session (for example the connection is too slow at that moment), the session ends and you play offline (since 0.9.26.1). If someone chooses LEAVE, or both have not confirmed within **10 seconds**, the netplay session ends for both. While the screen is up the gamepad only works the screen, and the chat (**T**) stays available. The host's game makes the final decision and the guest follows it, so both always end the same way. Spectators load the next set by themselves (a few seconds of loading), without typing the code again. The side panel shows the set next to the score (for example **FT5 3**).
- **BACK TO SELECT** (since 0.9.26; for both players since 0.9.26.1, before only the host). If someone picks the wrong character, either player chooses **F1 → Netplay → BACK TO SELECT** and presses it again to confirm (**REALLY GO BACK?**). It can only be used **before the fight starts** (character select, leader and order); once the fight is on, the option is not in the menu, because going on means you accept your leader and order. Both players go back to character select at the same moment and pick again. The set score stays (a 3 - 2 in an FT5 is still 3 - 2). The other player sees who asked for it. It is not available while the SET OVER screen is up. Spectators load again by themselves.
- **Win streak.** From two versus wins in a row, **STREAK N** appears under the score of the player who is winning. It is not reset by a new set; it ends when the other player wins. After every versus fight a notice in the middle shows the winner, the streak and the score for 3 seconds.
- **Chat.** Press **T** (or **Tab**) during a match, type and press **Enter**; **Esc** closes the line. The game keeps running and your gamepad keeps playing; only the keyboard is busy while you type, so a keyboard player stands still for that moment. While the line is open you see the last 8 messages of the session, and a note if the other player has chat off. Accented letters and ñ come out without the accent. Messages show at the bottom left for 8 seconds, up to 100 characters (48 before 0.9.25), in capitals; long ones wrap over several lines; **<NAME> IS TYPING...** shows when the other player has the line open, and **NOT DELIVERED** if a message did not get through after 10 seconds. Every message is also kept in `logs/red/chat_history.txt` with the date. They travel encrypted like the rest of the match and spectators do not get them. **Netplay → Netplay Info → Chat** set to OFF hides them (the other player is told when they open the line).
- **Quick chat with the gamepad (since 0.9.24).** Hold **SELECT** (Back, Share, View) for a moment during a match: eight messages appear around the middle of the screen. Point the stick or the D-pad at one and let go of SELECT to send it; let go with the stick centred to send nothing. A quick tap of SELECT still inserts a coin, which the loser needs to rejoin; holding it opens the wheel and inserts nothing. While you choose, your gamepad does not play. **Netplay → Quick Chat Button** changes it to **R3**, **L3** or **OFF**. **Netplay → Quick Message** in the menu sends the same eight.
- **Writing with the gamepad (since 0.9.25).** With the wheel open, press **A** to write a message instead. On the Steam Deck this opens the Steam on-screen keyboard; **Enter** sends, Enter on an empty line closes, and the line closes by itself after 30 seconds without typing.
- **Record against each opponent (since 0.9.26).** The game keeps the sets and fights you won and lost against each opponent, by their name, in `rivals.txt` next to the settings. When the match starts it shows it, for example **VS TORTITA: 12 - 9 SETS 48 - 40 FIGHTS**. When the session ends, the final notice shows a summary of it (sets, fights and best win streak, as P1 and P2 like the side panels); if you were the one who chose LEAVE, it shows after the game restarts.
- **Stream files (since 0.9.26).** **F1 → Netplay → Netplay Info → Stream Files: ON** writes the names and the score to text files in the `stream` folder, for OBS (a **Text** source with **Read from file**): `p1_name.txt`, `p2_name.txt`, `p1_score.txt`, `p2_score.txt` (the set score), `p1_sets.txt`, `p2_sets.txt`, `set.txt` (**FT5** or **CASUAL**) and `scoreboard.txt` (everything on one line). P1 is always the host. Off by default.
- **Your own messages (since 0.9.24).** **Netplay → Chat Settings → Quick Chat Messages** has one row per stick direction (UP, UP-RIGHT, RIGHT...). Stand on a row and type: Backspace deletes, Enter clears it to write a new one, up to 16 characters in capitals. An empty row uses the original message, and **Reset Messages** puts all eight back. They are saved in `config/kofxi.toml` (`net_phrases`, eight messages separated by `|`), which updates never touch. The other player sees the text you send, so they do not need the same messages.

**Connecting from the menu.**

1. On the host PC: **F1 → Netplay → Create Match**, choose the **Set** and press **CREATE MATCH**. The page shows **MATCH CREATED - WAITING FOR PLAYER 2** with the code to share and your IP on the local network (since 0.9.27; before, Mode HOST and WAIT FOR PLAYER 2).
2. On the other PC: **F1 → Netplay → Join Match**. The page searches the local network and lists the games waiting there with the host's name and IP: choose one and press Enter. The IP is always shown because two players may use the same name. A game marked **OTHER VERSION** has a different compatibility version or game data and cannot be joined.
3. If no game is listed, type the host's IP in **Host IP / Code** and choose **CONNECT**. To find it, run `ipconfig` in PowerShell on the host and look for the IPv4 address (for example `192.168.1.20`). On the keyboard, type the digits and dots, or press **Ctrl+V** to paste a copied IP. On a gamepad, press the bottom button on Host IP / Code, change each character with Up/Down, move with Left/Right and press the bottom button again to finish. The last hosts you connected to appear under **RECENT**, with their name and IP.
4. The host sends its save memories to the guest and both games restart in netplay mode at the versus character select. The host is player 1 and the guest is player 2.

**Playing over the internet.**

1. The host chooses **CREATE MATCH** as usual. A moment later the waiting room shows the **CODE** in large letters, six letters and digits, already copied; **COPY CODE AGAIN** copies it again. Send it to the other player by chat. The local network list keeps working at the same time.
2. The guest opens **Join Match**, types the code in **Host IP / Code** (with or without the dash) and chooses **CONNECT**. The code never contains 0, O, 1 or I.
3. Both games send packets to every address of the other one at the same time (home network, internet IPv4 and IPv6) and keep the first that answers, usually in 1 to 3 seconds. Then the session starts exactly as on a LAN.

The code is copied to the host's clipboard (**(COPIED)** appears next to it), ready to paste into a chat; the guest pastes it with **Ctrl+V** in HOST IP / CODE, or enters it with the D-pad (every letter of the code is reachable). The code only works while the host is waiting. The match server is a small free service on Cloudflare (`server/kofxi-match` in the source): it only exchanges the two PCs' addresses, and the match itself goes directly between both PCs. Over the internet the menu shows **INTERNET** instead of the other player's IP, so nobody's public IP appears on a stream; the session log still records it. If the guest cannot connect within 25 seconds, the routers on both sides block direct connections (strict NAT, common on some mobile networks); a relay for those cases is planned. Ping depends on both connections: a wired connection gives the lowest, and a phone hotspot adds 30 to 50 ms. **Input Delay AUTO** adapts to it. To use another match server, or none, set `net_server = 'https://...'` or `net_server = 'off'` in the `[jugador]` section of config/kofxi.toml.

On Windows, the first time, Windows Firewall may ask for permission: allow **private networks**, and **public networks** too for internet play (a phone hotspot is usually a public network). Netplay uses UDP port **7000** on both PCs. If they cannot see each other, both PCs must be on the same network (the first three numbers of the IP must match, for example `192.168.1.x`).

| Option | Meaning |
|---|---|
| Input Delay | Frames of input delay for your own controls: **AUTO** (default), **AUTO LOW** or a fixed 0–6. Each player chooses their own. The host measures the ping before starting and both begin with the delay it suggests (on a home network, ping under 20 ms, it is **1**, and rollback corrects the few inputs that arrive late). Since 0.9.17, with AUTO each side recalculates its own delay when each fight starts and at every KO, from the last 16 seconds of ping (half the usual ping plus how much it varies, in frames): it goes up at once and down only when two checks in a row ask for it. **AUTO** goes up to 6 frames (fewer corrections on long distances); **AUTO LOW** stays at 1 or 2 (snappier, but the characters jump more when corrected). A fixed number keeps your delay as chosen. |
| Your Input Delay | During a session: your own input delay, 0–6, with **(AUTO)** while AUTO is adjusting it. It changes only your side (the other player keeps theirs) and is applied at once; changing it by hand turns AUTO off for the rest of the session. The line at the bottom right shows **DELAY YOU x / RIVAL y**. Best changed between fights. |
| Max Rollback | Most frames the game may rewind to correct a late input, 4–8 (default 6). Only the host chooses it, in **Create Match → Advanced** (with **Router Port**). |
| Netplay Info | What only matters online: **Stats Detail** (simple or full), **Spectator Count** and **Live Info** (the notice while you watch a match). Players, input history and FPS + stats are in **F1 → On-screen Info**. Saved to config/kofxi.toml. Available before, while waiting and during a session. |
| Test Controller | Shows the stick and the A–D, E, Start and Coin buttons exactly as netplay sends them. Available before connecting, while the host waits and during a session. **Hold Start for 2 seconds** for a quick remap: press, one by one, A LP, B LK, C HP, D HK, E, Start and Coin. A key goes to your keyboard and a button or stick to your gamepad; if it was on another control it is removed there. **Esc** skips one, **Del** clears the key. It is saved when you finish. Hold Esc to go back. |
| Leave Netplay | Ends the session and restarts the game offline with your own save memories. Requires a second press. |

**Starting a session.** The first session between two PCs boots the game by itself to the character select (about 7 seconds) and saves that point to **saves/netplay.state** on both PCs. Later sessions load it in a fraction of a second. The file is checked with a fingerprint on both PCs and rebuilt automatically when it does not match, for example after updating the EXE. Every session starts with exactly **2 credits**, which both players use to enter, so the character select opens with 0 credits and nobody's team picked, whatever credits each PC had left from offline play.

**All characters.** In netplay every hidden character is available on both PCs, even if the host's save does not have them yet: the five the game unlocks with play time (Gai, Hayate, Adelheid, Silber, Jyazu) and the bosses Shion and Magaki. Offline the same is the **All Bosses** cheat. Your own save is not changed.

**Arcade rules.** As in an arcade or Fightcade, the winner keeps playing against the CPU. The loser rejoins with **Coin** and **Start**. There is no automatic rematch and no free play: a match starts with one credit for each player, also when the host has Free Play on in **Game → Arcade Board** (since 0.9.25).

**During a session.** Each player's name and score stay visible on every screen: in the side panels when the window has room for them (see [Picture and window](#picture-and-window)), otherwise at the top, under their **CHALLENGER**, on every screen (character select, fight, winner, continue) and against the CPU too: P1 on the left in red, P2 on the right in blue (for example `P1 SDX | LETRAM  1`). The score counts **versus fights only** (both sides human), one per full match, and starts at 0 on every connection; wins against the CPU do not count. **F1 → On-screen Info → Players** goes through off, name, and name + score.

A grey line at the bottom right, between CREDIT(S) and the P2 power gauge, shows the FPS, the ping, the input delay and the last rollback (for example `60 FPS 1.00X   32MS D2 RB0`). **F1 → On-screen Info → FPS + Stats** shows or hides it. With **Stats detail: full** (F1 → Netplay → Netplay Info) a second line shows the jitter and the average and maximum rollback; in a fight it sits at the bottom left so it does not cover the power gauges. **The menu does not pause in netplay**: the game keeps running for both players and your controls are released while the menu is open. Cheats, board TEST and SERVICE are disabled. Use **F1 → Netplay → Leave Netplay** to go back to offline play.

**Starting a session.** While the game goes to character select and while it waits for the other player, a large notice in the middle of the screen says so (**GOING TO CHARACTER SELECT**, **WAITING FOR THE OTHER PLAYER**) with the rival's name.

**Disconnections.** A large notice appears when the connection becomes unstable (**CONNECTION UNSTABLE, RECONNECTING**), when it recovers (**CONNECTION RESTORED**) and when the session ends (**<NAME> LEFT THE MATCH**, **<NAME> CLOSED THE GAME** or **CONNECTION LOST**). After the session ends, **Enter** or **A** continues offline and **F1** opens the menu. Since 0.9.17 that notice also reports, in yellow, how often the connection held the game up during the fights: waits of 0.1 s or more for the other player's inputs, and (from 10 on, since any network causes a few) gaps of 3 frames or more between their packets, which is what a bad line or a lag switch leaves. The session log has the full count. **DESYNC DETECTED** appears if the two games ever drift apart. A short pause on your own PC (for example loading a window) is not reported as a network problem.

**Watching a match (spectator, beta).** A third PC can watch a netplay match live, without playing and without slowing it down. Up to 8 people can watch the same match.

1. On the watching PC: **F1 → Netplay → Watch a Match (Beta)**.
2. Type the host's IP (same network) or the same internet code the guest used in **Host IP / Code**, and choose **WATCH THE MATCH**. During the session the host's Netplay page shows **CODE TO WATCH: ABC-D23** and how many are watching.
3. The game downloads the match (a few seconds on the same network, 10 to 40 seconds over the internet) and plays it about 2 seconds behind, checking every frame against the host. **Esc** in the game stops watching.

The watcher needs the same version and game data as the players. A notice tells the players when someone starts watching, and **Spectator Count** in **F1 → Netplay → Netplay Info** shows how many are watching. Watching over the internet is new in 9.10 and still being tested; if it fails, the notice says why (for example, **NO ANSWER FROM THE HOST**). Watching on the same network was tested first.

**Save memories.** Both players use the port's save memories (since 0.9.26.1: AREA OTHER, ENGLISH, DIFFICULTY 6, BLOOD ON), copied to **saves_red**. Your own **saves** folder is never changed by netplay, and nothing played online is saved.

**Reports.** Each session writes a log, the confirmed inputs and a per-frame memory trace to **logs/red** with the date and time in the name (about 1 MB every 10 minutes); the newest 20 sessions are kept. The log records both players' names and IPs, each fight's teams, every versus win and the final score. If you get a desync, send the `.log`, `.inputs` and `.trace` files from both PCs.

### Between Windows, macOS and Linux

Since 9.11 the game identifies itself with a **compatibility version**: the version number plus a fingerprint of the source code, for example `9.11+1a2b3c4d`, shown in the netplay log. The official Windows EXE and a Mac or Linux build made from the same release have the same one, so they can play together, as long as both prepared their data from the same ROM. If either differs, the connection is refused and the message shows this PC's version.

- **Start the game from Terminal on macOS** (`./jugar.sh` or **KOF_XI.command**). macOS 15 and later can block an app's access to the local network until you allow it; programs started from Terminal are not affected. Playing over the internet with the code works either way.
- macOS asks once whether the game may accept incoming connections: allow it, as with Windows Firewall.
- A matching version does not prove the two machines simulate exactly the same: the memory comparison every 2 seconds still shows **DESYNC DETECTED** if they ever drift apart. Checking replays (`KOFXI.exe --verificar-replays` on Windows, `./kofxi_boot --verificar-replays` on macOS and Linux) with replays recorded on another system is the quickest way to confirm they match.

## Updating

**Version numbers.** Since **0.9.13** the versions are numbered 0.9.x until the first stable release, which will be **1.0.0**. Version 0.9.13 comes right after 9.12.1 (the old 9.x numbers count as 0.9.x). Installations of 9.12.1 or older do not see 0.9.13 as newer: download it by hand once; from then on **UPDATE GAME** works as usual.

**Update notice (since 0.9.26).** When a newer stable version is published, a **NEW UPDATE AVAILABLE** window comes up over the title screen or the demo (never during a fight, netplay or a replay) with three choices: **UPDATE NOW** (on Windows and with the AppImage on Linux or the Steam Deck it downloads and installs the update and restarts; on a Mac it opens the download page), **SKIP THIS VERSION** (no more notices about that version, only about the next one) and **REMIND ME LATER** (the notice comes back the next time you open the game; **Esc** or **B** chooses it too). Pre-releases do not show the window. **UPDATE GAME** in the menu works as before.

When a newer version is published, the menu (**F1**) shows **UPDATE GAME** in the left column. Press it twice (the second press confirms): the game downloads the new kit from this repository's release, checks it against the `SHA256.txt` published with it, replaces the program files and restarts by itself. The progress shows at the bottom of the menu; you can close the menu and keep playing meanwhile. Your settings (`config`), saves, replays, logs, game data and overlay are never touched. On the next start the replaced files move to the **backup** folder with their normal names, so you can go back to the previous version by closing the game and copying everything in `backup` into the game folder. Only the last previous version is kept: the next update replaces the folder. If anything fails half way the update is undone and the game stays as it was. If it cannot update (no internet, an antivirus blocks it, or a release without the Windows zip), the entry becomes **DOWNLOAD PAGE** and opens the release page in your browser. Updating is not available during netplay. Versions older than 9.9.1 do not have it: update those by hand once.

**AppImage (Linux, Steam Deck), since 0.9.26.** **UPDATE GAME** also works with the AppImage: it downloads the new AppImage, checks it against `SHA256_Linux.txt`, puts it in place of the one you run (same file name, so a Steam shortcut keeps working) and restarts it. The previous AppImage goes to `backup/` the next time the game starts. Your folders are not touched.

**macOS.** **UPDATE GAME** opens the download page. Download the new ZIP and copy your **roms**, **data**, **config**, **saves** and **replays** folders into it. A build from the source: download the new version and run `./compilar.sh` again.

## Files and folders

| Location | Purpose |
|---|---|
| `config/kofxi.toml` | Desktop, controls, game, and cheat configuration. The small `game` and `binary` blocks tell the executable which program to load and where to boot. |
| `config/extracted/kofxi_payload.bin` and `data/` | Prepared program and cartridge used by the EXE. If they are missing, the EXE asks for kofxi.zip again. |
| `cache/` | Shader pipelines saved by the game. It can be deleted; it is rebuilt while playing. |
| `replays/` | Saved fights (**.kxr**). They can be copied to another PC with the same version, or deleted. |
| `saves/` | Active port save memories, including `console.bin` and `aw_bios_flash.bin`. Keep this folder to preserve your profile. |
| `saves_red/` | Copy of the host's save memories for the last netplay session. Created by netplay; it can be deleted. |
| `overlays/` | PNG bezels/frames. The configuration selects one by its path. |
| `logs/` | Last session report and startup messages (`startup.log`, and `startup-anterior.log` from the time before; on macOS and Linux too since 0.9.19). `crash.txt` (and `crash.dmp` on Windows) when the game closed by itself. Netplay sessions are kept in `logs/red`; the AppImage writes `appimage.log`. |
| `backup/` | The files the last **UPDATE GAME** replaced, to go back to the previous version. |

## Troubleshooting

**If the game closes by itself.** It writes `logs/crash.txt` (since 0.9.19, on Windows, macOS and Linux) and a note in `logs/startup.log`; on Windows also `logs/crash.dmp`. `crash.txt` has the version, what failed, the scene, the game functions that were running (since 0.9.24, with their names from the Atomiswave SDK when known) and the last inputs of both players (on macOS and Linux also the native stack). Send those files along with what you were doing.

**Report a Problem.** If something goes wrong or runs slow, open **F1 → System → Report a Problem**. It saves a short report in `logs/report.txt`, copies it to the clipboard, and shows the steps:

1. **Open Issue Page** opens a new issue on GitHub in your browser, with your version in the title (a free GitHub account is needed).
2. Paste the report there (**Ctrl+V**) and say what happened and what you were doing. If the clipboard does not reach the browser (Steam Deck game mode), attach `logs/report.txt` instead.
3. If the game was slow or closed, also attach `logs/startup.log` and `logs/last_session.log`: **Open Logs Folder** opens that folder.

The report has the version, the system, the processor, the RAM, the graphics card, the screen size and window shape, whether the side panels, input history and FPS are on, the settings that change how the game behaves (latency mode, run-ahead, present, opposite directions), the last crash and the end of `logs/startup.log`. Your user folder is replaced by `~`, so your user name is not included. **Copy Report Again** copies a fresh one, with what happened since.

**Logs.** `logs/startup.log` and `logs/last_session.log` describe the last run. Attach them to an issue together with what you were doing. For a netplay desync, send the `.log`, `.inputs` and `.trace` files of that session from both PCs (in `logs/red`).

**Windows Defender (Windows only).** Some versions of Defender report `KOFXI.exe` as `Trojan:Win32/Bearfoos.B!ml` and delete it. The `!ml` suffix means a machine-learning guess, not a known virus: the EXE is not signed and opens network sockets. If it happens, restore the file from **Protection history** and add the game folder as an exclusion in **Virus & threat protection → Manage settings → Exclusions**.

**Frame log.** `KOFXI.exe --registrar-cuadros`, from a command prompt in the game folder (`./kofxi_boot --registrar-cuadros` on macOS and Linux), opens the game and writes, for every fight offline or every replay you watch, a frame-by-frame CSV of both characters, a summary of every attack and a raw memory dump to **logs/cuadros**. It is a research tool for the frame meter and future training features; send those files if the meter shows something odd.

**Command-line options.** `--console` / `--no-console` show or hide the console for one session, `--launch-menu` opens the launch menu before playing, `--verificar-replays` checks replays (see [Replays](#replays)) and `--registrar-cuadros` writes the frame log.
