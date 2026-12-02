# Windows unified menu and player configuration · 2026-11-20

The Windows Phase 8.2 kit builds on the portable root executable. The main screen offers Controllers, System and Cheats. The existing input capture screen edits both players and returns to the main screen. F2 and the previous F1 shortcut open the same main screen. Select + Start and the previous Select + RB shortcut use the same navigation. Normal startup uses the original arcade game. The host mode selector, team setup and rematch hooks were removed, including the per-vblank callback and the SH-4 overrides that intercepted the arcade result flow.

## Configuration and setup

The translator reads recomp/games/kofxi/kofxi.toml and its symbol table when building kofxi_boot. The player package contains a 694-byte config/kofxi.toml with the desktop settings, player bindings and the game/binary fields required by the boot loader. Optional translation and relocation metadata is kept with the source. The two manifests have the same game identity, payload path and entry point. Prepare_KOF_XI.cmd can handle a ROM, an existing Phase 8 installation or a prepared Phase 6/7 directory. On an upgrade it validates that the old TOML settings still have identical values after removing retired keys and build metadata.

## Verification

1. Build the Windows executable using the procedure in BUILD-WINDOWS.md and copy the three kit DLLs next to the root executable. Use prepared data and isolated saves. The verified PE had SHA-256 **f2c2d48a70f82ccf4882b3b81706adf28f533ae7d473057b594b82c561c31aa7**.
2. Launch the EXE in Wine x64 with Vulkan llvmpipe using a separate Win32 process and a foreign working directory. Check for the game window and console from that process. Open F2, make one change in each category and use Escape to navigate back. Reopen the home through F1 and choose System / Exit Game. Check the four screenshots, return code and saved TOML values.
3. Repeat startup with an 8.1 profile requesting Training and both rematch cheats. Check the original arcade startup, the ignored rematch token and the error from an explicit --mode training. Run --launch-menu and start the game from the System submenu. Launch again with an empty argument list from another working directory.
4. Run the hits.native two-player diagnostic with a copy of the saves. The shipped Windows executable completed 300 fight frames at guest frame 6355, with Gai and Adelheid in front and P2 health changing from 112 to 53.
5. Run kofxi_system_menu_tests, kofxi_devices_tests with KOFXI_DECRYPTED_DIR pointing to the prepared chips, and kofxi_portable_profile_tests with an isolated profile directory. All passed. Separately test ROM preparation, migration of a Phase 6/7 kit with non-default controller and PNG settings and an already prepared 8.1 installation without a raw ROM. Repeated runs preserved the profile and a conflicting legacy destination was protected.

The checks were performed with a virtual display and injected keyboard events. The user's physical controller and frontend were outside the test setup.
