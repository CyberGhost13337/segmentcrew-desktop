# Changelog

## 1.3.1 — 2026-12-28

- Raised the unlocked edit panel above Explorer's icon view within the same desktop parent, so Windows delivers mouse input directly to the clock.
- Retained desktop-only placement and click-through behavior when locked, with the legacy input fallback for classic desktop surfaces.
- Added direct hit-testing to the real mouse regression; version 1.3.0 fails this check and the corrected build passes.
- Run physical input checks on the secondary display as well when two displays are connected.

## 1.3.0 — 2026-12-28

- Added material-matched worker roles: lumberjacks, gardeners, stone masons, and the original construction crew.
- Added the optional modular `Workers` field and a worker selector in the native editor; old packs automatically match their material.
- Added monitor selection with independent positions and sizes, shared rendering, and display-layout refresh.
- Corrected monitor coordinate handling with per-monitor DPI awareness, including physical-pixel size presets and wheel steps on differently scaled displays.
- Fixed disappearing Move mode by preserving the existing desktop parent and compositor slot when changing input behavior.
- Added a temporary editing panel for reliable dragging without transparent hit-test gaps.
- Added worker serialization/geometry checks, display persistence and boundary checks, twelve live lock/unlock regressions, dragging, physical two-monitor selection and live placement tests, plus a complete test runner.

## 1.2.0 — 2026-12-28

- Added tree-branch, bamboo, and pebble materials for digits and carried pieces.
- Moved all eleven shipped themes into modular INI packs; user packs use the same schema and can override built-ins by filename.
- Added a native theme editor with material selection, eight color pickers, preview, Apply, Import, and Export.
- Added tray access to the user theme folder and automatic library refresh when opening the menu.
- Added pack validation, import/export round trips, catalog override/fallback checks, and native editor Apply/Cancel checks.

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
