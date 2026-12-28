# Validation

Validated locally on Windows on 2026-12-28, using the x64 release build.

## Tested environment

| Component | Version or configuration |
| --- | --- |
| OS | Windows 11 Pro, 26H2, x64, build 26300.10253 |
| CPU | Intel Core i7-12700H |
| Graphics | NVIDIA GeForce RTX 3050 Laptop GPU and Intel Iris Xe Graphics |
| Graphics drivers | NVIDIA 32.0.16.2147; Intel 32.0.101.7095 |
| Desktop host | Raised Progman desktop with SHELLDLL_DefView |
| Compiler | MSVC 14.44.35207, C++17, x64, /O2, /MT |
| Windows SDK | 10.0.26100.0 |
| Installer compiler | Inno Setup 6.7.4 |

Only non-identifying environment information is included. Machine names, user names, serial numbers, personal paths, and credentials are omitted.

## Checks

- Version 1.2.0 loads all eleven shipped themes from INI packs. Tests cover user-folder discovery, same-filename overrides, adding a new pack without recompilation, invalid-file rejection, missing-library fallback, all material/color round trips, and malformed colors. Every material is exercised through the complete crew animation without increasing GDI object counts.
- The native editor resource is exercised with four material choices, preview initialization, changing material, Cancel without writing, Apply, and reloading the saved pack. Color-picker interaction and interactive file-dialog navigation use Windows common dialogs and were not fully automated.
- Version 1.2.0's 35-second process test measured approximately 14.02 MiB working set, 2.57 MiB private committed memory, 18 GDI objects and 184 process handles, stable over six samples. Desktop, unlocked-move, and optional topmost placement checks passed. The extra preview bitmap exists only while the editor is open; editor-open working-set use was not separately sampled.
- The installed application was upgraded to 1.2.0, relaunched, and verified against the release executable and all eleven source theme packs. Existing clock settings were unchanged. User-theme libraries are outside the install directory and were not removed by the upgrade.
- Version 1.1.1 embeds a custom application and tray icon at 16, 20, 24, 32, 40, 48, 64, 128, and 256 pixels. Resource tests load every size from the compiled executable, verify transparent corners on light and dark backgrounds, and verify stable GDI/USER object counts after Windows' one-time icon-loader initialization. The tray reuses a shared resource handle rather than allocating an icon on each clock update.
- Compiled with MSVC, C++17, static C runtime; no compiler warnings.
- Model checks cover all 1,440 daily minute transitions, including midnight, initial and final segment masks, paired jobs, and workers leaving the scene.
- Renderer exercised at 50 ms intervals across a full 20:59 to 21:00 transition; GDI object count stayed constant.
- Version 1.1.0 adds render checks for all eight palettes: expected digit pixel colors, preserved transparency, every palette during a complete animation, settings round trips, and unknown-theme fallback. The GDI object count remains stable while switching themes. Palette data is static and all themes reuse the original drawing surface.
- A separate process smoke check confirms a visible clock attached to the raised **Progman** desktop surface on this machine. The legacy WorkerW path and third-party wallpaper managers were not exercised here.
- The version 1.1.0 accelerated application ran for 35 seconds and exited successfully. It used approximately 13.64 MiB working set and 2.44 MiB private committed memory, with nine GDI objects and 181 process handles stable across six samples over 25 seconds. These are observations on this machine, not a universal memory limit.
- Placement checks confirm the default window and the unlocked move window remain children of Explorer's desktop surface without the topmost flag. Explicit always-on-top mode uses a topmost window without a desktop parent. Diagnostics ignore saved placement preferences so these checks are independent of user settings.
- Installer checks cover per-user installation, Installed apps registration, the Start menu shortcut, optional desktop and startup shortcuts, updating while the clock runs, deselecting previously enabled shortcuts, uninstalling while the clock runs, and cleanup of application files, shortcuts, and uninstall registration. All passed without a restart.
- Version 1.1.0 was additionally installed over the existing 1.0.0 installation. The installed executable matched the release build, Installed apps reported 1.1.0, existing clock settings remained byte-for-byte unchanged, and the updated application relaunched. The complete install/uninstall matrix above was exercised for 1.0.0; the 1.1.0 installer retained that packaging logic.
- Source measurements are available in `dist/resource-samples.csv`; rendered scene samples are `dist/animation-sample.bmp` and `dist/theme-*.bmp`.

To repeat: run `build.cmd`, then `dist/smoke-tests.exe` with no other SegmentCrew instance running. The smoke test temporarily opens its own diagnostic widget and exits automatically. It does not change system time or enable startup.

After `build-installer.ps1`, run `tests/installer.ps1` in a clean test user profile to repeat installation checks. Temporary installer logs contain local paths and are excluded from the repository and release packages. Published source commits use a generic contributor identity rather than a personal name or email address.

Explorer crash recovery, mixed-DPI multi-monitor placement, the tray's move/resize interactions, and visual composition alongside third-party wallpaper applications still require interactive testing on the target setup. The application provides a bottom-window fallback if Explorer's desktop surface is unavailable.
