# Changelog

## 1.1.1 — 2026-12-28

- Replaced the generic application icon with a seven-segment clock and amber hard-hat mark.
- Added nine icon resolutions for the notification area, executable, shortcuts, and installer.
- Cached the shared tray icon and added resource loading, transparency, and handle-lifetime checks.

## 1.1.0 — 2026-12-28

- Added eight coordinated palettes: Classic Crew, Arctic Ice, Sakura, Amber Terminal, Synthwave, Forest Jade, Moonlight, and Graphite.
- Added a Theme submenu with persistent selection and immediate repainting.
- Recolored digits, worker clothing and helmets, ladders, and floor details without allocating additional drawing surfaces.
- Added theme color, transparency, settings round-trip, fallback, and GDI stability tests.

## 1.0.0 — 2026-12-28

- Native transparent Windows clock using the original SegmentCrew animation.
- Desktop placement by default, with optional always-on-top mode.
- Tray controls for positioning, resizing, hiding, and exit.
- Low-allocation drawing with reduced refresh outside crew activity.
- Per-user installer, Start menu shortcut, optional desktop and sign-in shortcuts, upgrade and uninstall support.
- MIT licensing, preserved upstream attribution, and documented test environment.
