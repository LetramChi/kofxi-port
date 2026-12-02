# Windows root executable and prepared-data test · 2026-11-20

Phase 8.1 places kofxi_boot.exe and the three application DLLs beside config, data and saves. The portable entry point obtains the directory of the running image with GetModuleFileNameW. If that directory is named bin and lacks its own config/kofxi.toml, it checks the parent for the configuration used by Phase 8. Explicit --config invocations retain their caller-defined working directory.

The preparation script searches for Flycast memories alongside the inputs, in the kit's nvram directory and in an nvram directory next to an external roms directory. An explicitly supplied --guardados directory has first priority. Existing port saves take precedence on repeated preparations.

## Reproduction

1. Build kofxi_boot as described in BUILD-WINDOWS.md. Put the executable, SDL3.dll, libc++.dll and libunwind.dll in the prepared kit root.
2. Run the preparation on a local KOF XI cartridge, with the two Flycast memories in nvram and the BIOS alongside the ROM. Check that each of the eight decrypted chip hashes matches packaging/windows/tools/chips.json. Compare the extracted program with 0x122820 bytes starting at offset 0x100 in the decrypted EPR. Compare console.bin with the full nvmem file and aw_bios_flash.bin with the first 65536 bytes of bios0.ic23 followed by nvmem2.
3. Create a clean test installation containing only the application, DLLs, config, prepared data, saves and an optional overlay. Launch the application without arguments from an unrelated working directory. Check the game window, console attachment, log paths and exit status. Change REVANCHA SIN FICHA in F2, reopen the game and check the setting.
4. Run the hits.native versus fixture with copies of the imported saves. The packaged diagnostic can be run from the kit with Python using diagnostics/verify_versus.py --sin-ventana --con-golpes.
5. Repeat a bounded portable launch using the old bin subdirectory. In a second installation with its own config, name the kit root BiN and give its parent a separate config. Leave out all saves and use --no-audio --unthrottled --max-frames 45. Verify that the session log and newly created console.bin are written in the kit.

## Observations

The 158-step Windows build used LLVM-MinGW UCRT, SDL3 and Vulkan. The Windows executable tested in Wine x64 under QEMU with llvmpipe had SHA-256 **3e820854685a335c190d896ea2c90ee26ef057ab8995b4937bdb7aee73f4a4f3**. A separate Win32 process called CreateProcessW with a foreign working directory and a path containing a space. It observed a visible game window and no console, sent F2 keyboard inputs and closed the window. The process exited with code 0. Relaunching loaded both saves, the F2 setting and the cartridge from the kit. The two directory layouts named BiN both succeeded. Starting with empty saves created both 128 KiB flash files.

The Windows headless versus test selected both three-character teams and completed 300 fight frames at game frame 6355. Gai and Adelheid were the active fighters, and Adelheid's health changed from 112 to 52. The packaged Python diagnostic was additionally exercised with the native Linux game engine and produced 112 to 52 over 300 fight frames at game frame 6355. Both tests used prepared files and copies of the imported profile. Repeating preparation preserved existing saves. A preparation from a ROM with no Flycast profile also completed.

Physical Windows hardware and individual frontend configurations were outside these tests. Phase 8's original F1, F2 and overlay checks are recorded in the preceding Windows report.
