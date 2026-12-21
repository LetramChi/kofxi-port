# Changelog

What changed in each version of the KOF XI Atomiswave PC port. Downloads are on the [Releases](https://github.com/LetramChi/kofxi-port/releases) page. Netplay only connects two PCs with the same version (the same compatibility version).

Since 0.9.13 versions are numbered 0.9.x until the first stable release, 1.0.0. Version 0.9.13 follows 9.12.1.

## 0.9.28 — 2026-12-21

- **Faster on slow PCs (part 1).** The game's 8- and 16-bit writes and its tagged reads of main memory now take the same direct path its 32-bit writes already took, instead of going through the general memory dispatch. Same result byte for byte (a new test compares both paths); replays from 0.9.14 on still play without a warning.
- **Side panels drawn about 4 times faster.** The measuring build showed that the most repeated work of the whole program was mixing the side panels' half-transparent backgrounds pixel by pixel, redone every frame because the input history changes every frame. The mixing now does 4 pixels at a time without divisions, with the same colours. On a slow PC with a large window this was several milliseconds per frame.
- **Windows build optimized with a play profile (PGO):** the compiler arranges the code after a real play session, so what runs the most runs faster.
- **Lighter drawing on screen.** The overlay picture is no longer painted behind the game (the game covers it), and the text layer (FPS, notices) is only drawn where it has something. The picture is the same; the graphics card draws far fewer pixels, which matters most on integrated graphics at 720p and above.
- **Sound effects (echo and reverb) computed faster**, with exactly the same result.
- **Texture work on two cores.** Checking which textures the game rewrote, and decoding the ones that changed, is now split between two processor cores. Effects that rewrite many textures at once (fire and ice in power clashes) stutter much less on slow PCs. Same picture: a new test draws 300 frames of random texture rewrites and compares one core against two.
- **Report a Problem** (was Copy Report). **F1 → System → Report a Problem** saves a report in `logs/report.txt`, copies it, and opens a page with the steps: **Open Issue Page** opens a new GitHub issue already titled with your version, **Open Logs Folder** opens the folder with the report and the logs to attach, and **Copy Report Again**. The report now also says the processor, the RAM, the screen size, full screen or window, the window shape, and whether the side panels, the input history and the FPS are on, so a performance report needs no follow-up questions. `startup.log` also lists the processor and the RAM.

## 0.9.27.1 — 2026-12-20

- **Fixed: the CPU's team stayed in the side panel** after you lost against the CPU (continue, GAME OVER, back to the title). Out of a fight the CPU's side now shows **---**; its team shows again when the next fight starts.
- **Fixed: WINDOW SHAPE 4:3 in full screen still showed the side panels** (names, teams, input history, results) in the black bars of a wide monitor. With 4:3 only the game is shown, in a window and in full screen; FPS + STATS (FPS and LATENCY) go on the picture.
- **LAG is now LATENCY, in colour.** The readout next to the FPS says **LATENCY n MS**, in green up to 10 ms (excellent), yellow up to 17 ms (up to a frame) and orange above. **System → Input Lag** is now **Latency Mode**, and its help says what LOW gains. The manual explains the number and RA1.

## 0.9.27 — 2026-12-19

- **Netplay menu by role.** **F1 → Netplay** now starts with your name and three choices: **CREATE MATCH**, **JOIN MATCH** and **WATCH A MATCH (BETA)**, each with its own page (before, a MODE value changed the rows below it). Create Match has the set, the input delay and the **CREATE MATCH** button on top; **Max Rollback** and **Router Port** are in **Advanced**, and the quick chat button and messages in **Chat Settings**.
- **Waiting room.** After CREATE MATCH the page shows **MATCH CREATED - WAITING FOR PLAYER 2** with the **code in large letters** (already copied), **COPY CODE AGAIN**, your IP on the local network and the set. **CANCEL MATCH** closes it. If connecting fails or is cancelled, you are back on the same page, on the button, to try again.
- **The help line shows in Netplay again.** The network status no longer hides what the selected row does: the status goes on the first line and the help under it.
- **Controls as in the PS2 port.** **F1 → Controls** starts with **Player** and **Device**, then **Change Keys**, **Quick Remap** and **Test Controller** for them, then **Dead Zone**, **Menu Button**, **Opposite Directions** and **Swap Controllers**. **Change Keys** is now only the list of buttons (and reset). **Trigger Ramp** is no longer in the menu: it came from the engine (analog triggers for driving games) and changed nothing in KOF XI, where a trigger counts as pressed as soon as it moves.

## 0.9.26.1 — 2026-12-19

- **Fixed: the end-of-session notice was wider than the game picture** when the session summary was shown (the text went past both sides). The summary is shorter now (**P1 SETS 1 - 0 FIGHTS 3 - 2 P2 BEST STREAK P1 2**: P1 and P2 as in the side panels, the names are already there), and the whole notice gets smaller when a line would not fit.

- **Fixed: the session summary showed again after PLAY OFFLINE** when the other player had already left (it was already in the final notice). It now shows after a restart only when you chose LEAVE yourself. Notices that are too long for the game picture get smaller instead of going past its sides.
- **Fixed: BOARD TEST froze the game with Run-Ahead on.** The board restarts to open its TEST menu, and with Run-Ahead that restart ran at a fifth of the speed (Windows showed "Not responding"). Run-Ahead now turns itself off when TEST is pressed and comes back once you leave the TEST menu.
- **If the next set cannot start inside the session, the session ends** and you play offline (**COULD NOT START THE NEXT SET**, with the session summary). Before, the game restarted to reconnect.
- **Same board settings for everyone in netplay.** Netplay no longer uses the host's own backup (`saves/`): both players always start from the port's board settings: **AREA OTHER, LANGUAGE ENGLISH, DIFFICULTY 6, BLOOD ON**, the rest as from the factory, with the coin and play counters at 0. What someone changed in their own TEST menu only applies offline.
- **New installs start with those settings too.** If `saves/console.bin` or `saves/aw_bios_flash.bin` is missing, the game writes the port's one. Existing backups are not touched.
- **BACK TO SELECT for both players.** The guest can also use **F1 → Netplay → BACK TO SELECT** now, not only the host. The other player sees who asked for it, for example **STEAMDECK: BACK TO CHARACTER SELECT**. It can only be used **before the fight starts** (character select, leader and order): once the fight starts, both have accepted their teams, so the option is no longer in the menu.

## 0.9.26 — 2026-12-19

- **NEW SET without leaving the session.** When both players choose NEW SET, the screen says **STARTING THE NEXT SET...** and about two seconds later both games go back to character select together, in the same window and the same netplay session (before, the game closed and opened again to reconnect). A **SET 2 - FT3** notice shows the new set, the SET OVER screen shows the sets of the session, and spectators load the new set by themselves without typing the code again. If that cannot be done, the game falls back to the old way.
- **BACK TO SELECT (host only).** If someone picks the wrong character, the host opens **F1 > Netplay > BACK TO SELECT** and presses it twice: both players go back to character select at the same moment. The set score stays as it was (for example 3 - 2 in an FT5) and the fight that was cut does not count and is not saved as a replay. The other player can ask for it in the chat. Spectators load again by themselves.
- **F1 opens on Netplay during a netplay match**, on the first line, so chat, delay and the other netplay options are one key away.
- **Record against each opponent.** Sets and fights won and lost against each opponent are kept (by name) and shown when the match starts, for example **VS TORTITA: 12 - 9 SETS 48 - 40 FIGHTS**.
- **Session summary.** When a netplay session ends, the final notice shows the sets, the fights and the best win streak of the session; after your own LEAVE it shows once the game has restarted.
- **Stream files.** **Netplay Info → Stream Files** writes the names, the score and the set to text files in the `stream` folder for OBS. Off by default.
- **New quick message:** **BACK TO SELECT?** replaces **BYE** (messages you wrote yourself stay as they are).
- **UPDATE NOW / UPDATE GAME with the AppImage (Linux, Steam Deck).** The game downloads the new AppImage, checks it against `SHA256_Linux.txt`, replaces the one you run (same name, so Steam shortcuts keep working) and restarts. Before, it only opened the download page; it still does on a Mac.
- **Update notice.** When a newer stable version is published, a **NEW UPDATE AVAILABLE** window comes up over the title screen: **UPDATE NOW**, **SKIP THIS VERSION** or **REMIND ME LATER**. Before, the new version only showed inside the F1 menu.
- **SET OVER: just NEW SET or LEAVE.** The next set keeps the same format; the screen no longer proposes another one (with proposals going both ways the players might never agree). To play another format, choose LEAVE and the host changes **Netplay → Set**.
- **Fixed: the loser's team stayed in the side panel** while they chose a new one. Now the side that lost shows **---** until its next fight; the winner keeps its team, as in arcade.

## 0.9.25 — 2026-12-18

- **Longer chat messages.** Up to 100 characters (before 48). Long messages wrap over several lines on screen and stay a little longer; the chat line shows how many characters you have used.
- **Chat on the Steam Deck.** With the quick chat wheel open (hold SELECT), press **A** to write a message: on the Steam Deck the Steam on-screen keyboard opens. **Enter** sends it; Enter on an empty line closes it, and it closes by itself after 30 seconds without typing. The Steam keyboard no longer pops up when the game starts.
- The chat line now takes letters, digits and signs as text, with your keyboard layout (and from the Steam keyboard).
- **Game → Arcade Board.** The arcade board's own settings, as in its TEST menu, now in the port's menu and saved in the board's backup: **Free Play** (moved here; it now stays saved), **Attract Sound** and **Audio** (stereo or mono). A change made in the board's TEST menu shows here too. Offline only.
- **Gamepads keep their player.** A gamepad that disconnects and comes back is the same player again, and the other gamepad no longer moves to its place (before, with two gamepads, P1 and P2 could end up swapped, and in netplay the other gamepad took over). A message shows when a player's gamepad disconnects or reconnects. **Controls → Change Keys → Swap Controllers** swaps P1 and P2 by hand.
- **SET OVER screen (FT3 / FT5 / FT10).** When a set ends, both players see the result, the fights of the set and the streak, and choose **NEW SET** or **LEAVE**; either can propose another format for the next set. With both on NEW SET the next set starts at character select; with a LEAVE, or no agreement within 10 seconds, the netplay session ends. It slides in over the darkened game with slowly moving stripes and a light crossing its top bar, the fights of the set appear one by one, and the countdown pulses in its last 3 seconds. Before, a new set started by itself.
- **Replays by set.** The netplay fights of a set are grouped in **F1 → Replays**: one SET row (result and names) that plays the whole set in order, with the score between fights, and the fights under it to watch one by one. The newest 100 fights or 20 sets are kept (before: 50 fights), never half a set.
- **Game → Arcade Board** also shows the board's **credits**, **coins in** and **games played**, from its bookkeeping (the same counters as its TEST menu).
- **Netplay credits from the board library.** The two credits a netplay match starts with are now given the way the board itself counts them (from the Atomiswave SDK), so they also work with per-slot credits and any coin setting, and a host with Free Play saved on the board still plays netplay with coins.
- **For testers: cartridge read log.** Started with `KOFXI_LOAD_LOG=1`, the game writes `logs/load_log.txt` on exit with every cartridge read: the file name, when it started, how many frames it took and whether a fight was on.
- **Crash report:** more names from the Atomiswave SDK (Shinobi interrupt chain, timer, RTC, cartridge file system).
- Netplay only connects with another 0.9.25. The fight simulation is the same as 0.9.14–0.9.24, so replays from those versions play with no warning.

## 0.9.24 — 2026-12-17

- **Chat as in Fightcade.** **T** (or **Tab**) opens a chat line over the game, **Enter** sends, **Esc** closes. It no longer opens the menu over the game, and your gamepad keeps playing while you type. The last messages of the session show while the line is open, **IS TYPING...** shows when the other player is writing, **NOT DELIVERED** marks a message that did not get through, and the other player is told if you have chat off. Every message is saved in `logs/red/chat_history.txt`.
- **Quick chat wheel.** Hold **SELECT** during a netplay match, point the stick at one of eight messages and let go. A quick tap of SELECT is still a coin (to rejoin after losing); holding it opens the wheel without inserting one. **Netplay → Quick Chat Button** sets it to SELECT, R3, L3 or OFF. **Netplay → Quick Chat Messages** lets you write your own eight messages (up to 16 characters each); **Quick Message** in the menu uses the same ones.
- **Crash report with game function names.** `logs/crash.txt` now lists the game functions that were running when it closed, on Windows, macOS and Linux, with their names from the Atomiswave SDK where the SDK knows them (Sega, CRI and board library routines). On Windows the same names are in `logs/startup.log` next to each stack line, also when the game stops responding.
- **Free Play (offline).** **Game → Free Play**, off by default: the board stops counting coins and Start always plays, exactly as when the operator sets Free Play in the board's TEST menu. Netplay keeps the arcade rules with coins.
- **For testers: input timing probe.** Started with `KOFXI_INPUT_AUDIT=1` (offline, Run-Ahead OFF), the game writes `logs/input_audit.txt` on exit: for every attack pressed from neutral, how many frames until the board library registers it and until the character starts the attack. It will decide whether Run-Ahead can safely go to 2 frames.
- **Fixed: closing the game in its first seconds could leave a false crash report** on Linux while the update check was still running.
- Netplay only connects with another 0.9.24. The fight simulation is the same as 0.9.14–0.9.23, so replays from those versions play with no warning.

## 0.9.23 — 2026-12-17

- **Run-Ahead AUTO.** **System → Run-Ahead** has a new **AUTO** value: it turns run-ahead on by itself only when this PC shows room for it, and off again when it does not. A cut in the sound now switches run-ahead off for two minutes in every mode.
- **Input lag readout.** **FPS + Stats** also shows **LAG n MS**, the time from reading the controller to the picture on this PC, and **RA1** while run-ahead is taking a frame off.
- Netplay only connects with another 0.9.23. The fight simulation is the same as 0.9.14–0.9.22, so replays from those versions play with no warning.

## 0.9.22 — 2026-12-17

- **Reconnection.** When the connection drops for more than 12 seconds, both sides try to find each other again for 60 seconds, with no new code. If they do, the match starts again at character select with the score, the set and the streak as they were. Only the same opponent can come back: the key of the cut session is mixed into the new one.
- **Fixed (0.9.21): router port.** On Windows the port was closed again as soon as the match started, and on macOS and Linux it was not closed at the end. It now stays open for the session and is removed when it ends.
- **Fixed (0.9.20): the notice after a versus fight showed the other player's name as the winner.**
- Netplay only connects with another 0.9.22. The fight simulation is the same as 0.9.14–0.9.21, so replays from those versions play with no warning.

## 0.9.21 — 2026-12-17

- **Router port.** Over the internet, the game asks your router to open its port (NAT-PMP, then UPnP) and closes it when the session ends, so a player on a strict network can still reach you. **Netplay → Router Port** turns it off. The log says if the router did not answer or sits behind the provider's NAT.
- **Network tests on every change.** GitHub now runs two copies of the netcode against each other with simulated lag, jitter and packet loss on every push: rollbacks, encryption, automatic delay, chat, the lobby, a provoked desync that both sides must detect, and the router port against a simulated router.
- Netplay only connects with another 0.9.21. The fight simulation is the same as 0.9.14–0.9.20, so replays from those versions play with no warning.

## 0.9.20 — 2026-12-17

Netplay sets, win streak and chat.

- **Sets.** The host chooses **Netplay → Set**: **CASUAL**, **FT3**, **FT5** or **FT10**. When someone reaches the target a notice shows the winner and the result, the score goes back to 0 - 0 and a new set starts without dropping the connection.
- **Win streak.** **STREAK N** under the score of the player with two or more versus wins in a row, and a notice in the middle after every versus fight with the winner, the streak and the score.
- **Chat.** **Tab** opens a line to type (Enter sends); with a gamepad, **Netplay → Quick Message**. Encrypted like the rest of the match; spectators do not get it. **Netplay Info → Chat** hides it.
- Netplay only connects with another 0.9.20. The fight simulation is the same as 0.9.14–0.9.19, so replays from those versions play with no warning.

## 0.9.19 — 2026-12-17

- **Opposite directions (SOCD).** **Controls → Opposite Directions**: what the game gets when left + right or up + down are held together, as with a hitbox controller or a keyboard. **NEUTRAL** (default, like an arcade stick), **UP PRIORITY** (the usual hitbox rule), **LAST INPUT** or **OFF** (as before). Each PC uses its own setting, also in netplay.
- **Crash report on every system.** If the game closes by itself it writes `logs/crash.txt` with the version, what failed, the scene and the last inputs of both players (on macOS and Linux also the stack). On macOS and Linux the console output is now kept in `logs/startup.log` too, as on Windows.
- **Copy Report.** **System → Copy Report** copies a short report for a bug report: version, system, graphics card, the last crash and the end of the log, without your user name.
- The messages shown while preparing the game from the ROM are in English, also in the Mac launcher (its readme is now `README_MAC.txt`).
- Netplay only connects with another 0.9.19. The fight simulation is the same as 0.9.14–0.9.18, so replays from those versions play with no warning.

## 0.9.18 — 2026-12-16

- **Steam Deck and Linux:** the AppImage no longer closes when a netplay session starts. Restarting into netplay closed the connection that keeps the AppImage mounted, and the game crashed (SIGBUS) the first time it needed code that was not in memory yet. Now only the network sockets are closed.
- **Steam Deck:** the menu opens with **SELECT + START** by default, since the Steam button belongs to Steam (it can be changed in **Controls → Menu Button**).
- Netplay only connects with another 0.9.18. Replays from 0.9.14 to 0.9.17 play with no warning.

## 0.9.17 — 2026-12-16

Safer and steadier netplay.

- **Encrypted matches.** New keys every session (X25519); everything between the two players is encrypted and authenticated (XChaCha20-Poly1305, Monocypher). Forged, damaged or repeated packets are dropped. The internet code is part of the key.
- **Input delay that follows the connection.** With **AUTO**, each player's delay is recalculated when each fight starts and at every KO from the last 16 seconds of ping. New **AUTO LOW** (1 or 2 frames). Each player now keeps their own choice, also the guest.
- **Connection report.** When the session ends, the notice shows the waits of 0.1 s or more and the gaps of 3 frames or more in the other player's inputs during the fights.
- Side panels as in the PS2 port: the character on screen has a gold **>** in front of its name, the names are in capitals and lower case, and the input history has its own **INPUTS** title. Names, teams and inputs stay visible on both panels outside the fight too (character select, the winner screen, between fights), with the last fight's team until the next one starts.
- The **Guide** button opens the menu, as in the PS2 port. **Controls → Menu Button** chooses an extra chord: **GUIDE** only (default), **SELECT + RB** (the old one) or **SELECT + START**.
- Netplay only connects with another 0.9.17.
- **Steam Deck and Linux:** `KOFXI_0.9.17_Linux_x86_64.AppImage`, tested on a Steam Deck.

## 0.9.16 — 2026-12-16

Replays you can rewind, and that keep working with new versions. Compatibility version `0.9.16+9b2c59bf`.

**Replays**
- Each replay stores the version of the fight simulation that made it. A version that only changes menus, the HUD, the picture or netplay keeps the same simulation, so older replays play exactly as before. 0.9.16 simulates like 0.9.14 and 0.9.15.
- A snapshot of the game's memory every 5 seconds: if a version that simulates differently drifts, the replay corrects itself at the next snapshot (**REPLAY BACK IN SYNC**).
- New controls: back and forward 5 s, one frame back while paused, back to the start (**Q/LT**) and **NEXT KO**.
- Recording starts when the fighters appear and ends with the fight. It is off by default; **REC: RECORDING THIS FIGHT** shows when it starts.
- The list shows the length of each fight, and the details show the **WINNER**.

**Fixes**
- The frame meter and the hitboxes show only during the fight; they no longer stay frozen during the intro, the NEXT STAGE screen or after RESTART GAME.
- Going back or forward in a replay no longer causes **OUT OF SYNC**; RESTART in a paused replay plays at once.
- The replay controls help sits below the frame meter.
- The Windows kit contains only **KOFXI.exe**: no `kofxi_boot.exe`, no `.cmd` files and no `tests` folder.

**New platform:** an AppImage for the Steam Deck and Linux x86-64 (beta).

## 0.9.15 — 2026-12-15

Training like the PS2 port: projectiles, stun and a CRT look.

- Hitboxes of projectiles, each with a cross at its origin, in the colours of odabugs' viewer.
- **Boxes With Picture** (on by default): the boxes match the picture shown.
- Frame meter: a projectile counts as its owner's attack, and the meter restarts at each round's intro.
- Combo stun: under HIT COMBO, the damage (**45DMG**) and, in yellow, the stun dealt (**38STUN**, out of 112).
- **CRT** as the fourth **Picture Look** (F2).
- Fixes: the TEAM panel no longer shows the previous match's defeated characters at the start of a fight. `kofxi_boot.exe` now just opens `KOFXI.exe`; last version to include it.

## 0.9.14 — 2026-12-15

The same calculations on Windows, Mac and Linux.

- Windows, Mac (Apple Silicon) and Linux now compute the game bit for bit the same (a square root on Windows and denormal results on ARM64 differed). This should fix the Mac–Windows desync after about 20 minutes.
- Every change is now tested on all three systems with over a million calculations that must match.
- **Controls → Controllers** and **Test Controller** use the new menu design.
- Fixes: closing with the window's X no longer hangs on some AMD cards with Windows 11 (issue #5). Pending option changes are saved on exit.
- Replays from earlier versions cannot be watched.

## 0.9.13 — 2026-12-14

New menu, practice tools and new numbering. Download it by hand if you come from 9.12.1 or older.

- New two-column **F1** menu, like the KOF XI PS2 and zn-fighters ports, crisp at any resolution and usable with the mouse.
- **Training** (as in the PS2 port): Frame Meter, Meter Position, Hitboxes, Speed (100/75/50/25 %), Pause and One Frame On, in any offline mode and in replays.
- **Practice**: Join P2, Control, Dummy, Recording and fight helpers; **TAKE OVER** while watching a replay.
- Function keys F1–F12 as in the PS2 port; each shows its new value for 2 seconds.
- Side panels drawn by the port (with or without a PNG behind them), chosen in **Video → Overlay Image**.
- The program is now **KOFXI.exe**, with the project's icon.
- Fixes: replays and spectating between Mac and Windows no longer close the game. **UPDATE GAME** keeps the previous version in `backup`.

## 9.12.1 — 2026-12-08

- macOS and Linux: no longer crash when starting netplay from a saved boot state (thanks to Tortita, PR #3).
- Ready-to-play Mac package (Apple Silicon) and instructions to unblock it (PR #2).

## 9.12 — 2026-12-07

Training mode.

- Hitboxes of both characters.
- Dummy: P1, P2 or both, with guard (never, always, after the first hit, random), guard type and stance.
- Recording: 4 saved slots, a 3-2-1-GO countdown, Reversal recordings and once / repeat / random playback.
- Dummy reversal after block, after hit or on wakeup, with **AIR RESET** / **HIT ON GROUND**.
- Training point (hold to save, tap to go back) and **TAKE OVER** in replays.
- **Join P2**, **Control → Swap**, two bindable training buttons, **Select Time**.

## 9.11 — 2026-12-05

Frame meter, new menu and input history in netplay.

- **Frame Meter**: startup, active, recovery, hit and block stun per frame, with advantage on hit and on block.
- Reorganized menu and a dark theme.
- Factory buttons follow the arcade layout (A C E / B D).
- Input history at all times, and in netplay with confirmed inputs only.
- macOS and Linux build from the repository with the same compatibility version as Windows.

## 9.10 — 2026-12-05

16:9 window, side panels and spectators (beta).

- 16:9 window by default with the game in the middle, and side panels for names, teams, input history and stats.
- Names offline, input history offline.
- Watching a netplay match as a spectator (up to 8, about 2 seconds behind).
- Fixes: Reset Game with run-ahead no longer closes the game; crash dumps in `logs`.

## 9.9.1 — 2026-12-01

- Automatic update: **UPDATE GAME** downloads, checks and installs the new version.
- Replay checking (`--verificar-replays`).
- **Board Test** in the menu; TEST and SERVICE unbound by default.
- **Esc** twice to quit.
- The stutter when a fight starts dropped from about 50 ms to 2–4.5 ms.

## 9.9 — 2026-11-30

- Replays of every fight, with a list, pause, frame step and speed.
- All characters available in netplay.
- Names and score in netplay on every screen.

## 9.8 — 2026-11-30

- The EXE prepares the game from kofxi.zip by itself: no Python needed. It also imports Flycast saves.
- Quick remap, combo damage, **SHARP+**, your own input delay during netplay, the match code copied to the clipboard, the version in the menu and a notice of new versions, a Vulkan pipeline cache.
- Fixes: run-ahead 1 no longer freezes the picture; run-ahead 2 disabled for now.

## 9.7 — 2026-11-30

Play online: internet matches with a 6-character code, without a VPN or open ports, connecting directly between both PCs.

## 9.6 — 2026-11-29

Run-ahead offline (1 or 2 frames) and drawing without waiting for the GPU. From 9.5: the low-latency frame order (from about 17 ms to 5–7 ms), input delay 1 on a LAN and audio without dropouts in netplay.
