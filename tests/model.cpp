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
    std::puts("PASS: all 1,440 minute transitions, midnight, worker departure, GDI handle stability, render snapshot.");
}
