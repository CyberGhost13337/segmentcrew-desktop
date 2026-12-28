# SegmentCrew Desktop

A lightweight Windows desktop clock where tiny pixel workers climb ladders and rebuild the digits every minute. Choose luminous bars, tree branches, bamboo, or river pebbles. Based on [pcupit/SegmentCrew](https://github.com/pcupit/SegmentCrew), with a native C++ Windows host.

## Download and install

Download **SegmentCrew-Setup-1.3.0.exe** from [Releases](../../releases/latest). Run the setup wizard; administrator access is not required. The installer creates a Start menu shortcut and a Windows Installed apps entry.

Optional setup tasks are unchecked by default:

- Create a desktop shortcut.
- Start the clock when signing in to Windows.

The setup and application are currently unsigned. Neither installation nor normal use requires an internet connection, browser runtime, or additional application framework. The portable ZIP is also available in Releases.

## Desktop behavior

By default, the transparent clock lives on the desktop, behind other applications. Clicks pass through it when locked. Moving the clock in desktop mode keeps it on the desktop as well.

Right-click its notification-area icon to access:

- **Theme**: choose among eleven modular themes, or create and import your own. Selection is remembered after restarting or updating the app.
- **Monitors**: select any combination of connected displays, or deselect all while keeping the notification-area icon available.
- **Move clock**: a temporary editing panel makes each clock easy to grab. Drag it on its desktop and use the mouse wheel to resize that monitor's clock. Toggle this off to restore transparency and click-through behavior.
- **Always on top**: an optional floating mode for people who want the clock over their apps. Disabled by default and remembered when changed.
- **Hide clock**, size presets, **Reset position**, and **Exit**.

The clock uses your computer's local time. Size, position, and the optional topmost preference are saved in `%LOCALAPPDATA%\SegmentCrew\settings.ini`. There are no network requests or telemetry in the application.

The notification area, application, shortcuts, and installer use a matching seven-segment icon with an amber hard hat. Nine embedded icon sizes from 16 to 256 pixels support standard and scaled displays. The icon is loaded once and does not animate or allocate resources on clock ticks. Its editable source is `assets/segmentcrew.svg`; `tools/build-icon.ps1` regenerates the checked-in ICO without external graphics tools.

## Themes

| Theme | Appearance |
| --- | --- |
| Classic Crew | Original ivory digits, green edges, and orange safety vests |
| Arctic Ice | Frosted cyan with ice-blue workwear |
| Sakura | Soft rose digits and lavender details |
| Amber Terminal | Warm amber display with bronze and gold workwear |
| Synthwave | Vivid pink digits, electric cyan edges, and purple workwear |
| Forest Jade | Sage and jade with muted yellow helmets |
| Moonlight | Cool silver-lavender with midnight-blue workwear |
| Graphite | Dark slate digits for light wallpapers |
| Woodland Branches | Uneven wooden branches with small green leaves |
| Bamboo Grove | Bamboo stalks with contrasting nodes |
| River Pebbles | Separate rounded pebbles forming the digits |

Workers match the material: branches use bearded lumberjacks with knit caps, plaid shirts and axes; bamboo uses gardeners with broad hats, aprons and trowels; pebbles use stone masons with work aprons and hammers. Classic presets keep the original high-visibility construction crew. Custom themes can choose a worker type independently or select **Match material**.

All eleven built-in themes are ordinary `.ini` packs in the `Themes` folder beside the executable, using exactly the same format as custom themes. User packs live in `%LOCALAPPDATA%\SegmentCrew\Themes`. The library refreshes when the tray menu opens; a user pack with the same filename overrides its shipped counterpart. Missing or invalid selections fall back to Classic Crew.

Open **Theme > Create / edit custom theme...**, choose a material, click the color buttons, and check the preview. **Apply** saves an active `custom.ini` pack. **Export** saves additional named packs in your theme folder by default, ready to share or select from the refreshed menu. **Import** opens an existing pack for editing. **Open my theme folder** opens the user library. No code or graphics software is required. See [Theme creation and file format](docs/THEMES.md).

Themes keep the original crew scheduling and digit anchor positions. Branches, bamboo and pebbles change the geometry of both stationary digits and the pieces workers carry. All materials are drawn with native primitives, retaining transparency without image textures, web runtimes, or shaders. The editor allocates one temporary preview bitmap while open and releases it on closing.

## Multiple monitors

The **Monitors** submenu lists connected display numbers, resolutions and the primary display. Tick the screens where you want a clock. Each selected monitor gets its own clock window, with its position and size saved independently. Existing installations keep their previous clock location when first upgraded.

Clocks share the same theme, time, animation plan and drawing bitmap. Size presets apply to every monitor; mouse-wheel resizing in Move mode affects the clock under the pointer. Dragging stays within that monitor's usable desktop area. Disconnected display preferences are retained for reconnection. Re-enumeration handles display layout changes without changing Windows display settings.

## Resource use

The native Win32/GDI renderer reuses a single 320 x 240 bitmap (300 KiB). It updates at approximately 20 frames per second during crew activity and once per second otherwise. Rendering pauses when hidden or fully covered by the foreground application in desktop mode. The process runs at below-normal priority.

Local measurements were approximately **14 MiB working set** and **2.5 MiB private committed memory**, with stable GDI handles during the accelerated animation test. Windows also allocates the scaled transparent window surface. Results depend on Windows, display configuration, widget size, and workload; these numbers are not a universal memory limit.

See [Validation and tested environment](VALIDATION.md) for hardware, OS, toolchain, checks, and limitations.

## Update and uninstall

Rerun the installer to update or change the startup and desktop-shortcut options. It closes a running clock cleanly before replacing the executable.

Uninstall through **Windows Settings > Apps > Installed apps > SegmentCrew Desktop**. This removes installed files and shortcuts, including its startup shortcut, while preserving personal clock settings. Remove the settings directory separately if desired.

For a portable copy, exit from the notification-area menu, then delete its folder and any shortcuts you created manually.

## Build

Requirements:

- 64-bit Windows with Visual Studio C++ Build Tools and a Windows SDK.
- Inno Setup 6.7 or newer to create the installer.

```powershell
.\build.cmd
.\build-installer.ps1 -CompilerPath 'C:\Path\To\Inno Setup\ISCC.exe'
```

`build.cmd` finds Visual Studio through `vswhere`, builds an x64 executable with the static C runtime, and runs the model and renderer checks. Outputs go into `dist/`, which is excluded from source control. No build tool is downloaded automatically.

Run the complete local suite after exiting any running clock:

```powershell
.\test.ps1
```

The suite includes model, modular-theme, worker-rendering, icon, display-geometry, editor, live-window and runtime-memory checks. The live-window test briefly moves the pointer for a drag regression and restores it. Diagnostics do not overwrite saved clock or monitor choices. Installer checks are separate: `.\tests\installer.ps1` creates a temporary installation under `.installer-smoke/` and exercises real current-user shortcuts and uninstall registration. Run installer checks in a clean test profile: they refuse to overwrite an existing installation or shortcuts.

Use `.\test.ps1 -InteractiveDesktop` to include composed-desktop visibility and physical mouse/wheel checks. This temporarily minimizes application windows and restores them and the cursor afterward; it does not save desktop images.

## Compatibility

The installer targets Windows 10 or newer on systems able to run x64 applications. Local testing covered Windows 11 x64. Explorer desktop embedding uses its classic WorkerW surface or the raised Progman desktop used in recent Windows 11 builds. These surfaces are not a public Windows API. If embedding is unavailable, the clock falls back to a transparent window at the bottom of the window stack.

Other wallpaper engines, mixed-DPI multi-monitor setups, and older Windows versions need additional testing. See [VALIDATION.md](VALIDATION.md) for the exact scope of validation.

## License and credits

MIT licensed; see [LICENSE](LICENSE) and [THIRD_PARTY.md](THIRD_PARTY.md). Original animation planning, segment layout, and worker design belong to the SegmentCrew contributors. This Windows adaptation is an independent project and does not imply endorsement by the upstream author.
