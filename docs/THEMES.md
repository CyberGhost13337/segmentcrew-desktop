# Creating and sharing themes

## Use the editor

1. Right-click the notification-area icon and open **Theme > Create / edit custom theme...**.
2. Enter a name and choose Classic segments, Tree branches, Bamboo stalks, or River pebbles. Choose **Match material** for workers or select Builders, Lumberjacks, Gardeners, or Stone masons explicitly.
3. Click any color button to open the Windows color picker. The preview updates after each choice.
4. **Apply** saves and selects the active `custom.ini` working copy. Cancel leaves the active theme unchanged.
5. **Export** saves a named `.ini` pack, defaulting to your user theme folder. Export several differently named files to keep multiple themes. Reopen the tray menu to see them.
6. Share the exported file. Another user can drop it in their theme folder or use **Import** in the editor, then Apply or Export it.

**Theme > Open my theme folder** opens `%LOCALAPPDATA%\SegmentCrew\Themes`. Personal packs are kept outside the application installation directory so updates and uninstall preserve them.

## Modular library

Every built-in theme is a file under `Themes` next to the executable. The repository's [themes](../themes) directory contains the same eleven packs. There is no separate hardcoded preset catalog; only an emergency Classic fallback is compiled into the app if all theme files are missing or invalid.

The filename, without `.ini`, is a pack's stable identifier. Keep the filename unchanged when updating a selected theme. User files override shipped files with the same filename. The display name can change independently. Libraries are loaded on startup and refreshed when opening the tray menu, rather than polled continuously.

Copy a shipped file into your user theme folder under a new filename to create a new theme. Copy it under the same filename to override that preset locally. Application updates replace shipped packs but leave user packs alone.

## Format

```ini
[Theme]
Version=1
Name=My Woodland
Material=branches
Workers=lumberjacks

[Colors]
DigitFill=#97693F
DigitEdge=#8ABE5E
Ladder=#9C8659
Outline=#271E16
Clothing=#4B6B43
Helmet=#DEC271
Vest=#AB8445
Highlight=#F7E5AD
```

Supported material identifiers are `segments`, `branches`, `bamboo`, and `pebbles`. Optional `Workers` values are `auto`, `builders`, `lumberjacks`, `gardeners`, and `masons`. Omitting `Workers` uses `auto`, preserving compatibility with older packs. Automatic matching maps branches to lumberjacks, bamboo to gardeners, pebbles to masons, and segments to builders. Worker types change clothing geometry, headwear, facial details and belt/back tools while preserving walking, climbing, carrying and handover animations.

All eight colors are required and use `#RRGGBB`. `Helmet` controls headwear, including caps and straw hats; `Vest` controls shirt/apron color. `#010203` is reserved for transparency. The editor writes UTF-16 files for Unicode names; the shipped English packs are UTF-8. Names and filename stems are limited to 63 characters. Invalid or unsupported files are ignored by the library; the editor reports an invalid import.

Theme packs contain only material and palette data. They do not execute scripts, load network resources, or embed assets. Materials use the crew's existing digit anchors and scheduling; arbitrary new numeral layouts or new drawing primitives require a renderer change. The editor is for creating combinations of the supported materials and colors.

## Design research

The file-based library and optional graphical editor were informed by Rainmeter's documented approach to [skin files](https://docs.rainmeter.net/manual/getting-started/creating-skins/) and [customization interfaces](https://docs.rainmeter.net/manual/getting-started/customizing/). SegmentCrew Desktop does not depend on Rainmeter or copy its skins or implementation.

Wooden and bamboo clocks such as [Gingko's Tumbler Click Clock](https://gingkodesign.co.uk/product/tumbler-click-clock/) demonstrate a material-led alternative to a conventional luminous display. The branch, bamboo, and pebble artwork here is original procedural drawing, not copied product imagery. The search did not establish a ready-made Windows branch-clock animation pack suitable for reuse, so the material renderers were implemented locally.
