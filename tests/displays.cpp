#include <cassert>
#include <cstdio>
#include "../src/Displays.hpp"

int main() {
    displays::configureDpiAwareness();
    const RECT areas[]={{0,0,1920,1040},{-1920,0,0,1080},{1920,-900,3000,1000},{0,0,480,200}};
    for(const auto& area : areas) for(int width : {240,480,1280,5000}) {
        displays::Placement p{9000,-9000,width}; displays::clamp(p,area);
        assert(p.x>=area.left && p.y>=area.top);
        assert(p.x+p.width<=area.right && p.y+displays::height(p)<=area.bottom);
    }
    wchar_t path[MAX_PATH]; GetFullPathNameW(L"dist\\display-test.ini",MAX_PATH,path,nullptr); DeleteFileW(path);
    displays::Monitor left,right; left.id=L"TEST-LEFT"; left.work=areas[1]; right.id=L"TEST-RIGHT"; right.work=areas[2];
    displays::Placement a{-1600,200,480},b{2000,-600,640};
    assert(displays::save(path,left.id,a,true)); assert(displays::save(path,right.id,b,false));
    assert(displays::enabled(path,left.id,false)); assert(!displays::enabled(path,right.id,true));
    auto restoredA=displays::load(path,left,{}),restoredB=displays::load(path,right,{});
    assert(restoredA.x==a.x && restoredA.y==a.y && restoredA.width==a.width);
    assert(restoredB.x==b.x && restoredB.y==b.y && restoredB.width==b.width);
    assert(displays::enabled(path,L"NEW-DISPLAY",true)); assert(!displays::enabled(path,L"NEW-DISPLAY",false));
    DeleteFileW(path);
    auto live=displays::enumerate(); assert(!live.empty());
    for(const auto& monitor : live) { assert(!monitor.id.empty() && !monitor.label.empty()); assert(monitor.work.right>monitor.work.left); }
    std::printf("PASS: monitor geometry, negative coordinates, portrait/short displays, independent placement and selection persistence; %zu live display(s) detected.\n",live.size());
}
