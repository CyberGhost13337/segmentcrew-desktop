#include <cstdio>
#include <cassert>
#include "../src/Renderer.hpp"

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
    assert(themes::load(settings)==0);
    for(int theme=0;theme<themes::count;++theme) {
        assert(themes::save(settings,theme));
        assert(themes::load(settings)==theme);
        renderer.setTheme(theme);
        renderer.render(scene::format(20,59),true);
        assert(renderer.sample(48,71)==themes::all[theme].segment);
        assert(renderer.sample(0,40)==Renderer::transparent);
        for(int t=-3000;t<=plan.finish;t+=100) renderer.render(plan.stationary(t),true,&plan,t);
        assert(GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)==handles);
        renderer.render(plan.stationary(6500),true,&plan,6500);
        wchar_t snapshot[128]; swprintf_s(snapshot,L"dist\\theme-%s.bmp",themes::all[theme].id);
        assert(renderer.save(snapshot));
    }
    WritePrivateProfileStringW(L"Widget",L"Theme",L"invalid-theme",settings);
    assert(themes::load(settings)==0);
    DeleteFileW(settings);
    std::puts("PASS: all theme palettes, rendered pixel colors, transparency, persistence, invalid-theme fallback and GDI handle stability.");
    std::puts("PASS: all 1,440 minute transitions, midnight, worker departure, GDI handle stability, render snapshot.");
}
