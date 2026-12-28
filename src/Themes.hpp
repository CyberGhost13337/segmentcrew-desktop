#pragma once
#include <windows.h>
#include <cwchar>

namespace themes {
struct Palette {
    const wchar_t* id;
    const wchar_t* name;
    COLORREF segment, edge, ladder, outline, clothing, helmet, vest, trim;
};
// Static palettes share the same drawing surface and animation model.
inline constexpr Palette all[] = {
    {L"classic", L"Classic Crew", RGB(246,248,238), RGB(57,255,115), RGB(127,151,157), RGB(8,8,16), RGB(41,109,140), RGB(255,226,41), RGB(255,117,33), RGB(255,255,165)},
    {L"arctic", L"Arctic Ice", RGB(213,249,255), RGB(62,186,235), RGB(129,191,211), RGB(16,35,58), RGB(47,105,166), RGB(207,248,255), RGB(77,186,212), RGB(245,255,255)},
    {L"sakura", L"Sakura", RGB(255,213,232), RGB(200,96,149), RGB(182,151,184), RGB(58,30,60), RGB(134,106,166), RGB(255,221,236), RGB(221,119,167), RGB(255,246,250)},
    {L"amber", L"Amber Terminal", RGB(255,195,70), RGB(159,88,24), RGB(195,140,58), RGB(45,25,13), RGB(126,85,43), RGB(255,214,104), RGB(196,123,37), RGB(255,236,170)},
    {L"synthwave", L"Synthwave", RGB(255,110,210), RGB(95,241,255), RGB(158,119,234), RGB(32,16,60), RGB(103,72,192), RGB(87,230,247), RGB(230,66,174), RGB(248,215,255)},
    {L"forest", L"Forest Jade", RGB(174,232,181), RGB(54,130,100), RGB(132,160,124), RGB(22,42,34), RGB(56,108,92), RGB(230,210,120), RGB(156,176,82), RGB(239,243,201)},
    {L"moonlight", L"Moonlight", RGB(217,222,250), RGB(111,124,200), RGB(134,144,186), RGB(24,28,53), RGB(70,82,135), RGB(229,231,255), RGB(119,126,187), RGB(248,248,255)},
    {L"graphite", L"Graphite (light wallpapers)", RGB(39,48,62), RGB(186,198,209), RGB(77,92,108), RGB(15,20,30), RGB(59,75,92), RGB(192,205,215), RGB(101,121,139), RGB(232,240,245)}
};
inline constexpr int count = int(sizeof(all)/sizeof(all[0]));
inline int find(const wchar_t* id) {
    for(int i=0;i<count;++i) if(id && !wcscmp(id,all[i].id)) return i;
    return 0;
}
inline int load(const wchar_t* path) {
    wchar_t id[64];
    GetPrivateProfileStringW(L"Widget",L"Theme",all[0].id,id,64,path);
    return find(id);
}
inline bool save(const wchar_t* path,int index) {
    if(index<0 || index>=count) index=0;
    return WritePrivateProfileStringW(L"Widget",L"Theme",all[index].id,path)!=FALSE;
}
}
