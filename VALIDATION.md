# Validation

Release 1.3.1 was validated locally on 2026-12-28 with an x64 release build.

## Tested environment

| Component | Configuration |
| --- | --- |
| OS | Windows 11 Pro 26H2, x64, build 26300.10253 |
| CPU | Intel Core i7-12700H |
| Graphics | NVIDIA GeForce RTX 3050 Laptop GPU and Intel Iris Xe Graphics |
| Drivers | NVIDIA 32.0.16.2147; Intel 32.0.101.7095 |
| Displays | 1.3.1: one connected display; 1.3.0: two displays with different scaling |
| Desktop | Raised Progman desktop with SHELLDLL_DefView |
| Compiler | MSVC 14.44.35207, C++17, /O2, /MT |
| Windows SDK | 10.0.26100.0 |
| Installer compiler | Inno Setup 6.7.4 |

Machine names, user names, serial numbers, personal paths and credentials are omitted.

## Automated coverage

| Check | Coverage |
| --- | --- |
| Model and theme packs | All 1,440 daily minute transitions including midnight; all eleven modular packs; material rendering; import/export round trips; overrides; invalid data; missing-library fallback |
| Workers | Five stored choices including automatic matching; old packs without Workers; invalid role rejection; distinct worker geometry under identical colors; stable GDI objects |
| Icon resources | All nine embedded icon sizes, transparent corners on light/dark backgrounds, stable GDI and USER object counts |
| Native editor | Material and worker controls, preview, changing worker type, Cancel without writing, Apply and reloading the saved pack |
| Display model | Independent enabled flags, positions and widths; negative coordinates; portrait and short-screen boundary cases; live display enumeration |
| Live windows | Twelve lock/unlock transitions without parent changes; dragging; second-monitor enable; primary-only disable; all-off recovery; independent resizing; display refresh; optional topmost and return to desktop |
| Runtime | A 35-second accelerated process run, stable memory and GDI usage, clean automatic exit, startup placement modes |
| Physical desktop input | Visible edit panel in the composed desktop, real SendInput mouse drag, and real wheel resizing rather than messages sent directly to the clock |

The full suite is reproducible with `test.ps1 -InteractiveDesktop`, after exiting any other clock instance. The interactive flag temporarily minimizes application windows, exercises the mouse, restores the original cursor and application windows, and closes its diagnostic clock. It saves no screenshots or desktop images. Diagnostics do not overwrite saved clock or monitor choices.

`build.cmd` runs the model/resource/display checks and compiles the remaining test executables. `test.ps1` also runs editor, live-window and runtime checks. Runtime samples are written to `dist/resource-samples.csv`; rendered artwork samples are written to `dist/theme-*.bmp`. These generated files are excluded from source control.

## Move clock regression

The installed 1.2.0 issue was reproduced on the actual desktop: the clock was visible after startup and disappeared after Move was enabled, despite retaining a visible HWND and unchanged bounds. The previous mode switch detached and reattached an existing layered child window. The fix changes input behavior in place, preserving its desktop parent and compositor slot.

A further physical input test found that Explorer's icon view received mouse input above the clock. Move mode now uses a visible editing panel and routes drag/wheel input over that panel on the desktop. In 1.3.1, the raised Progman edit panel sits above the icon view within its existing desktop parent and uses native mouse capture; locking restores the original order and click-through style. The global routing fallback is used only on classic surfaces without an icon layer. Other application windows above the clock are excluded from this routing. Automated parent-change checks and composed-desktop/physical-input checks now cover the failure that startup-only window-state checks missed.

The second-monitor resize test also caught DPI virtualization: a 320-pixel preset appeared as 256 physical pixels and a 40-pixel wheel step as 32. Per-monitor v2 awareness now keeps the desktop and placement calculations in physical pixels. The regression checks the 320-pixel preset, exact 40-pixel growth, work-area containment, and the unchanged primary clock on the two connected displays. Older Windows 10 builds retain a system-aware fallback.

## Resources

Local runtime measurements remained around 12-13 MiB working set and 2.4 MiB private committed memory, with stable GDI and process handle counts. Two-monitor operation shares one animation plan and drawing bitmap; each window additionally uses Windows-managed presentation resources. These are observations on this machine, not universal limits or total graphics-memory measurements. The editor's preview bitmap exists only while the editor is open; editor-open working-set usage was not separately benchmarked.

## Installer and privacy checks

The original 1.0.0 installer matrix covered per-user install, Start menu and optional shortcuts, updating a running clock, deselecting shortcuts, uninstalling a running clock, and cleanup. Subsequent installed-version upgrades verified the application and eleven pack hashes, preserved settings, and relaunched the application. Installer tests remain available as `tests/installer.ps1` for a clean test user; they refuse to overwrite an existing installation or shortcuts.

`tests/privacy.ps1` scans tracked files and release binaries for personal profile paths, the current user name, common GitHub token formats and private-key headers. Source commits use a generic contributor identity and UTC timestamps. Temporary installer logs and desktop investigation captures remain private and are excluded from repository and release assets.

## Remaining limits

Physical monitor unplug/replug and Explorer crash recovery were not exercised. The display-change handler was exercised using current live hardware; negative-coordinate/portrait boundaries also have synthetic fixtures. Broader mixed-DPI, older Windows and third-party wallpaper compatibility still require target-system testing. Color-picker and file-chooser navigation are native Windows dialogs and were not fully automated. Desktop embedding has a bottom-window fallback if Explorer's surface is unavailable.

## 1.3.1 input regression

The user reported visible-but-stationary dragging after 1.3.0 passed the minimized-desktop input test. A new WindowFromPoint assertion confirmed that Explorer intercepted direct input on that build. It fails with the installed 1.3.0 executable and passes with 1.3.1. Native drag, wheel resizing, composed visibility and twelve lock/unlock transitions passed locally. Only one monitor was connected during this update; secondary physical input now runs automatically when a second display is present, but was not executed on this hardware layout.
