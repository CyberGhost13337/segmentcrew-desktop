#pragma once
#include <windows.h>
#include <string>
#include <vector>
#include <algorithm>

namespace displays {
inline void configureDpiAwareness() {
    // Use physical pixels consistently across monitors and Explorer's desktop.
    // Resolve dynamically so older Windows 10 builds retain the legacy fallback.
    using SetAwareness=BOOL (WINAPI*)(DPI_AWARENESS_CONTEXT);
    auto setAwareness=reinterpret_cast<SetAwareness>(GetProcAddress(GetModuleHandleW(L"user32.dll"),"SetProcessDpiAwarenessContext"));
    if(!setAwareness || !setAwareness(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2)) SetProcessDPIAware();
}
struct Monitor { HMONITOR handle=nullptr; std::wstring id,label; RECT bounds{},work{}; bool primary=false; };
struct Placement { int x=0,y=0,width=480; };
inline int height(const Placement& p) { return p.width*192/320; }
inline void clamp(Placement& p,const RECT& work) {
    int maximum=std::max(1,std::min(int(work.right-work.left),int(work.bottom-work.top)*320/192));
    p.width=std::clamp(p.width,std::min(240,maximum),maximum);
    p.x=std::clamp(p.x,int(work.left),std::max(int(work.left),int(work.right)-p.width));
    p.y=std::clamp(p.y,int(work.top),std::max(int(work.top),int(work.bottom)-height(p)));
}
inline std::wstring section(const std::wstring& id) { return L"Display "+id; }
inline Placement load(const wchar_t* path,const Monitor& monitor,Placement defaults) {
    auto key=section(monitor.id);
    Placement p{int(GetPrivateProfileIntW(key.c_str(),L"X",defaults.x,path)),
        int(GetPrivateProfileIntW(key.c_str(),L"Y",defaults.y,path)),
        int(GetPrivateProfileIntW(key.c_str(),L"Width",defaults.width,path))};
    clamp(p,monitor.work); return p;
}
inline bool enabled(const wchar_t* path,const std::wstring& id,bool fallback) {
    return GetPrivateProfileIntW(section(id).c_str(),L"Enabled",fallback?1:0,path)!=0;
}
inline bool save(const wchar_t* path,const std::wstring& id,const Placement& p,bool on) {
    auto key=section(id); wchar_t value[32]; bool ok=true;
    auto write=[&](const wchar_t* name,int number) { swprintf_s(value,L"%d",number); if(!WritePrivateProfileStringW(key.c_str(),name,value,path)) ok=false; };
    write(L"X",p.x); write(L"Y",p.y); write(L"Width",p.width); write(L"Enabled",on?1:0); return ok;
}
inline BOOL CALLBACK collect(HMONITOR handle,HDC,LPRECT,LPARAM target) {
    MONITORINFOEXW info{}; info.cbSize=sizeof(info);
    if(!GetMonitorInfoW(handle,reinterpret_cast<MONITORINFO*>(&info))) return TRUE;
    if(info.rcWork.right<=info.rcWork.left || info.rcWork.bottom<=info.rcWork.top) return TRUE;
    Monitor monitor; monitor.handle=handle; monitor.id=info.szDevice; monitor.bounds=info.rcMonitor;
    monitor.work=info.rcWork; monitor.primary=(info.dwFlags&MONITORINFOF_PRIMARY)!=0;
    wchar_t label[160];
    swprintf_s(label,L"%s - %ld x %ld%s",info.szDevice+4,info.rcMonitor.right-info.rcMonitor.left,
        info.rcMonitor.bottom-info.rcMonitor.top,monitor.primary?L" (Primary)":L"");
    monitor.label=label;
    auto& list=*reinterpret_cast<std::vector<Monitor>*>(target);
    if(list.size()<64) list.push_back(monitor);
    return TRUE;
}
inline std::vector<Monitor> enumerate() {
    std::vector<Monitor> list; EnumDisplayMonitors(nullptr,nullptr,collect,reinterpret_cast<LPARAM>(&list));
    std::sort(list.begin(),list.end(),[](const Monitor& a,const Monitor& b) { if(a.primary!=b.primary) return a.primary; return a.id<b.id; });
    return list;
}
}
