# KOF XI Atomiswave for Windows x64

Open **kofxi_boot.exe** in the root of the game folder, next to **SDL3.dll**, **libc++.dll**, and **libunwind.dll**. The game uses Vulkan and boots into the original arcade flow. Player 2 can join by inserting a coin and pressing Start.

## Game Menu

**F2** or **Select + RB** opens the main menu and pauses the game. The initial screen has three entries:

| Entry | Functions |
|---|---|
| Controllers | Choose P1 or P2 and keyboard or gamepad. You can remap buttons, adjust the deadzone, and reset bindings. |
| System | All bosses, duplicate characters, stage, win limit, display mode, scale, filters, presentation, FPS, volume, reset, and exit game. |
| Cheats | Life, super, and TAG per player, LDM with any character, CPU STOP, round time, TIME STOP, and JUDGEMENT. |

Navigate with the arrow keys or D-pad. **Enter** or the bottom gamepad button opens a section. **Esc** or the right button returns to the main menu. From the main screen, **Esc** resumes the game. **F2** also closes the menu. While binding a button, **Esc** cancels the capture. To return to the frontend, select **System → Exit Game**. **Reset Game** requires two confirmation presses. **F1** is left unbound. You can reserve **Start + Select** to exit from RetroFE or CoinOPS. **Select** on its own still inserts a coin upon release.

Changes in Controllers and options in System and Cheats are saved to **config/kofxi.toml**. Scale takes effect on the next launch. The port's mode selector and the two rematch cheats have been removed. Profiles from earlier versions may retain those keys on disk until you run the preparation script.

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
| `overlays/` | PNG bezels/frames. The configuration selects one by its path. |
| `logs/` | Last session report and startup messages. |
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

Setting **mostrar_consola** to **true** enables the console on the next launch. You can also use **--console** or **--no-console** for a single session. **F2 → System → Display Mode** lets you choose **Windowed** or **Fullscreen** during gameplay using the arrow keys or Enter. **F11** and **Alt+Enter** toggle the same modes. Both the menu and shortcuts save your choice to **pantalla_completa** for the next session. **F8** shows or hides the PNG during that session in fullscreen mode. You can place your own frame at `overlays/kofxi.png` or specify the name of another file, including the **overlays/template_1920x1080.png** template.

The long **[functions]** list and **symbols.tsv** are located in the sources under **recomp/games/kofxi/**. The translator uses those addresses and names to build the EXE. The distributed port uses the already-compiled code. The optional **--launch-menu** parameter opens the same menu before playing.

## Performance with Vulkan

In **F2 → System → Scale**, **1x** uses the internal 640 x 480 resolution even when playing in fullscreen. The port scales the image to fit the monitor. You can check the FPS and relative game speed with **F10**.