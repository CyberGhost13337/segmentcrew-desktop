#include <cstdio>
#include <cassert>
#include "../src/Renderer.hpp"
#include "../src/CustomTheme.hpp"
#include "../src/ThemeCatalog.hpp"

int main() {
    // Validate every daily transition, including midnight, with the real planner.
    for(unsigned minute=0;minute<1440;++minute) {
        unsigned next=(minute+1)%1440;
        auto before=scene::format(minute/60,minute%60);
        auto after=scene::format(next/60,next%60);
        crew::Plan plan{}; plan.make(before,after,minute+1);
        assert(plan.count>0 && plan.count<=28);
        auto initial=plan.stationary(-3000), final=plan.stationary(plan.finish);
        for(int digit=0;digit<4;++digit) {
            assert(initial.digits[digit]==before.digits[digit]);
            assert(final.digits[digit]==after.digits[digit]);
        }
        for(int i=0;i<plan.count;++i) {
            assert(plan.jobs[i].arrival>plan.jobs[i].delay);
            if(plan.jobs[i].mate>=0) assert(plan.jobs[plan.jobs[i].mate].mate==i);
            auto p=crew::pose(plan,i,plan.finish);
            assert(p.x<=-14 || p.x>=334);
        }
    }
    Renderer renderer; assert(renderer.valid());
    crew::Plan plan{}; plan.make(scene::format(20,59),scene::format(21,0),42);
    DWORD handles=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
    for(int t=-3000;t<=plan.finish;t+=50) renderer.render(plan.stationary(t),true,&plan,t);
    assert(GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)==handles);
    renderer.render(plan.stationary(6500),true,&plan,6500);
    assert(renderer.save(L"dist\\animation-sample.bmp"));
    wchar_t settings[MAX_PATH]; GetFullPathNameW(L"dist\\theme-test.ini",MAX_PATH,settings,nullptr);
    DeleteFileW(settings);
    themes::CustomTheme custom, loaded;
    wchar_t packs[MAX_PATH]; GetFullPathNameW(L"themes",MAX_PATH,packs,nullptr);
    themes::Catalog catalog; catalog.load(packs,L"dist\\no-such-theme-directory");
    assert(catalog.entries.size()==11);
    assert(catalog.resolve(L"unknown-theme")==catalog.index(L"classic"));
    wcscpy_s(custom.name,L"My woodland theme");
    for(int material=0;material<4;++material) {
        custom.palette=catalog.entries[catalog.index(L"woodland")].theme.palette;
        custom.palette.material=static_cast<themes::Material>(material);
        assert(themes::saveCustom(settings,custom));
        assert(themes::loadCustom(settings,loaded));
        assert(!wcscmp(custom.name,loaded.name));
        assert(loaded.palette.material==custom.palette.material);
        for(auto field : themes::colorFields) assert(custom.palette.*field==loaded.palette.*field);
        assert(loaded.palette.workers==custom.palette.workers);
    }
    for(int worker=0;worker<5;++worker) {
        custom.palette.workers=static_cast<themes::Workers>(worker);
        assert(themes::saveCustom(settings,custom)); assert(themes::loadCustom(settings,loaded));
        assert(loaded.palette.workers==custom.palette.workers);
    }
    WritePrivateProfileStringW(L"Theme",L"Workers",nullptr,settings);
    assert(themes::loadCustom(settings,loaded)); assert(loaded.palette.workers==themes::Workers::Automatic);
    assert(themes::resolvedWorkers(loaded.palette)==themes::Workers::Masons);
    WritePrivateProfileStringW(L"Theme",L"Workers",L"unknown",settings);
    assert(!themes::loadCustom(settings,loaded));
    custom.palette.workers=themes::Workers::Automatic;
    COLORREF color;
    assert(!themes::parseColor(L"#010203",color));
    assert(!themes::parseColor(L"#GG0000",color));
    assert(!themes::parseColor(L"#FF",color));
    WritePrivateProfileStringW(L"Theme",L"Material",L"unknown",settings);
    assert(!themes::loadCustom(settings,loaded));
    assert(themes::saveCustom(settings,custom));
    WritePrivateProfileStringW(L"Colors",L"Helmet",L"invalid",settings);
    assert(!themes::loadCustom(settings,loaded));
    DeleteFileW(settings);
    std::puts("PASS: custom theme round trips for every material and color; malformed input is rejected.");
    for(const auto& entry : catalog.entries) {
        assert(themes::saveCustom(settings,entry.theme));
        assert(themes::loadCustom(settings,loaded));
        renderer.setPalette(loaded.palette);
        renderer.render(scene::format(20,59),true);
        assert(renderer.sample(48,71)==entry.theme.palette.segment);
        assert(renderer.sample(0,40)==Renderer::transparent);
        for(int t=-3000;t<=plan.finish;t+=100) renderer.render(plan.stationary(t),true,&plan,t);
        assert(GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)==handles);
        renderer.render(plan.stationary(6500),true,&plan,6500);
        wchar_t snapshot[128]; swprintf_s(snapshot,L"dist\\theme-%s.bmp",entry.id.c_str());
        assert(renderer.save(snapshot));
    }
    DeleteFileW(settings);
    themes::Catalog missing; missing.load(L"dist\\absent",L"dist\\absent");
    assert(missing.entries.size()==1 && missing.index(L"classic")==0);
    wchar_t library[MAX_PATH]; GetFullPathNameW(L"dist\\theme-catalog-test",MAX_PATH,library,nullptr);
    CreateDirectoryW(library,nullptr);
    std::wstring overrideFile=std::wstring(library)+L"\\classic.ini";
    std::wstring addedFile=std::wstring(library)+L"\\new-theme.ini";
    std::wstring invalidFile=std::wstring(library)+L"\\invalid.ini";
    custom.palette.segment=RGB(15,100,140);
    assert(themes::saveCustom(overrideFile.c_str(),custom));
    assert(themes::saveCustom(addedFile.c_str(),custom));
    WritePrivateProfileStringW(L"Theme",L"Version",L"999",invalidFile.c_str());
    themes::Catalog extended; extended.load(packs,library);
    assert(extended.entries.size()==12);
    assert(extended.entries[extended.index(L"classic")].theme.palette.segment==RGB(15,100,140));
    assert(extended.index(L"new-theme")>=0 && extended.index(L"invalid")<0);
    DeleteFileW(overrideFile.c_str()); DeleteFileW(addedFile.c_str()); DeleteFileW(invalidFile.c_str()); RemoveDirectoryW(library);
    std::puts("PASS: all shipped themes load as modular files; user packs, overrides, invalid-file rejection and missing-folder fallback.");
    unsigned long long signatures[4]{};
    crew::Pose pose{}; pose.x=160; pose.feet=pose.ground=224; pose.direction=1;
    for(int role=0;role<4;++role) {
        auto palette=themes::fallbackPalette; palette.workers=static_cast<themes::Workers>(role+1);
        renderer.setPalette(palette); renderer.box(0,0,320,240,Renderer::transparent); renderer.worker(pose);
        unsigned long long signature=1469598103934665603ULL;
        for(int y=190;y<225;++y) for(int x=140;x<181;++x) { signature^=renderer.sample(x,y); signature*=1099511628211ULL; }
        for(int previous=0;previous<role;++previous) assert(signatures[previous]!=signature);
        signatures[role]=signature;
        assert(GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)==handles);
    }
    renderer.setEditing(true); renderer.render(scene::format(20,59),true); assert(renderer.sample(0,60)!=Renderer::transparent);
    renderer.setEditing(false); renderer.render(scene::format(20,59),true); assert(renderer.sample(0,60)==Renderer::transparent);
    std::puts("PASS: worker role serialization, legacy automatic matching, distinct geometry under identical colors, and move-panel transparency.");
    std::puts("PASS: all theme palettes, rendered pixel colors, transparency, persistence, invalid-theme fallback and GDI handle stability.");
    std::puts("PASS: all 1,440 minute transitions, midnight, worker departure, GDI handle stability, render snapshot.");
}
