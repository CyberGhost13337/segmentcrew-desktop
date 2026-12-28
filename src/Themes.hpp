#pragma once
#include <windows.h>
#include <cwchar>

namespace themes {
enum class Material { Segments, Branches, Bamboo, Pebbles };
enum class Workers { Automatic, Builders, Lumberjacks, Gardeners, Masons };
inline constexpr const wchar_t* workerIds[]={L"auto",L"builders",L"lumberjacks",L"gardeners",L"masons"};
inline constexpr const wchar_t* workerNames[]={L"Match material",L"Builders",L"Lumberjacks",L"Gardeners",L"Stone masons"};
inline constexpr const wchar_t* materialIds[]={L"segments",L"branches",L"bamboo",L"pebbles"};
inline constexpr const wchar_t* materialNames[]={L"Classic segments",L"Tree branches",L"Bamboo stalks",L"River pebbles"};
struct Palette {
    COLORREF segment, edge, ladder, outline, clothing, helmet, vest, trim;
    Material material=Material::Segments;
    Workers workers=Workers::Automatic;
};
inline Workers resolvedWorkers(const Palette& palette) {
    if(palette.workers!=Workers::Automatic) return palette.workers;
    switch(palette.material) {
    case Material::Branches: return Workers::Lumberjacks;
    case Material::Bamboo: return Workers::Gardeners;
    case Material::Pebbles: return Workers::Masons;
    default: return Workers::Builders;
    }
}
// Emergency fallback only. All shipped themes are loaded from themes/*.ini.
inline constexpr Palette fallbackPalette={RGB(246,248,238),RGB(57,255,115),RGB(127,151,157),RGB(8,8,16),RGB(41,109,140),RGB(255,226,41),RGB(255,117,33),RGB(255,255,165)};
}
