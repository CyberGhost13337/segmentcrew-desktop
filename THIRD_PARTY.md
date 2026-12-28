# Third-party notices

## SegmentCrew

The animation planner, segment geometry, pixel-worker design, and drawing layout originate from [pcupit/SegmentCrew](https://github.com/pcupit/SegmentCrew).

- Upstream revision: `5e6a9a13a7bd1c60a5f2a841078a2b114f2ec6a5`.
- Copyright: 2026 SegmentCrew contributors.
- License: MIT. The complete original license is preserved in [vendor/LICENSE](vendor/LICENSE).
- `vendor/Crew.hpp` and `vendor/Segments.hpp` preserve the upstream implementation. Line endings may be normalized by Git.
- `src/Renderer.hpp` adapts the upstream renderer in `src/crew.cpp` for Windows GDI.

The upstream copyright and permission notice accompany every binary distribution as `SegmentCrew-LICENSE.txt`. The MIT license in the repository root covers the Windows host, packaging, documentation, and tests contributed here; it does not replace upstream attribution.

## Build tools and Windows components

The executable links against Windows system libraries and the statically linked Microsoft C/C++ runtime. MSVC and the Windows SDK are external build prerequisites, distributed under their respective Microsoft licenses.

The setup executable is generated using [Inno Setup](https://jrsoftware.org/). Inno Setup's installer runtime retains its own copyright and license terms. Inno Setup is an external build tool; its compiler, downloaded installer, and development files are not included in this repository or the application's installation directory. See the publisher's license terms for commercial use of the build tool.

No Arduino, ESP32 firmware, TFT_eSPI, web browser engine, or JavaScript runtime is bundled with the Windows application.
