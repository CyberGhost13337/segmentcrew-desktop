#include <windows.h>
#include <cstdio>
#include <vector>
#include <psapi.h>
#include "../src/Displays.hpp"

DWORD targetProcess=0;
std::vector<HWND> windows;
int parentChanges=0;
HANDLE targetHandle=nullptr;
void printMemory(const char* label) {
    PROCESS_MEMORY_COUNTERS_EX memory{}; memory.cb=sizeof(memory);
    if(GetProcessMemoryInfo(targetHandle,reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&memory),sizeof(memory)))
        std::printf("%s: %.2f MiB working set, %.2f MiB private memory.\n",label,memory.WorkingSetSize/1048576.0,memory.PrivateUsage/1048576.0);
}
BOOL CALLBACK inspect(HWND window,LPARAM) {
    DWORD process=0; GetWindowThreadProcessId(window,&process);
    wchar_t name[80]; GetWindowTextW(window,name,80);
    if(process==targetProcess && !wcscmp(name,L"SegmentCrew")) windows.push_back(window);
    return TRUE;
}
void discover() {
    windows.clear(); EnumWindows([](HWND window,LPARAM p)->BOOL { inspect(window,p); EnumChildWindows(window,inspect,p); return TRUE; },0);
}
void pump(int milliseconds) {
    ULONGLONG until=GetTickCount64()+milliseconds;
    while(GetTickCount64()<until) { MSG m; while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); } Sleep(5); }
}
void CALLBACK event(HWINEVENTHOOK,DWORD,HWND,LONG object,LONG,DWORD,DWORD) { if(object==OBJID_WINDOW) ++parentChanges; }
bool check(bool condition,const char* text) { if(!condition) std::printf("FAIL: %s\n",text); return condition; }
bool exercise(HWND controller) {
    discover(); if(!check(windows.size()==1,"diagnostic starts with exactly the primary monitor")) return false;
    HWND clock=windows[0],parent=GetParent(clock); RECT before; GetWindowRect(clock,&before);
    printMemory("One monitor");
    HWINEVENTHOOK hook=SetWinEventHook(EVENT_OBJECT_PARENTCHANGE,EVENT_OBJECT_PARENTCHANGE,nullptr,event,targetProcess,0,WINEVENT_OUTOFCONTEXT);
    if(!check(hook!=nullptr,"parent-change event hook")) return false;
    bool valid=true;
    for(int i=0;i<12;++i) {
        SendMessageW(controller,WM_COMMAND,1,0); pump(60);
        RECT after; GetWindowRect(clock,&after);
        bool transparent=(GetWindowLongPtrW(clock,GWL_EXSTYLE)&WS_EX_TRANSPARENT)!=0;
        valid=valid && IsWindowVisible(clock) && GetParent(clock)==parent && EqualRect(&before,&after) && transparent==(i%2!=0);
    }
    pump(100); UnhookWinEvent(hook);
    if(!check(valid && parentChanges==0,"live Move clock toggles preserve the composed desktop parent, bounds and window")) return false;
    SendMessageW(controller,WM_COMMAND,1,0); pump(40);
    POINT savedCursor; GetCursorPos(&savedCursor); RECT work{}; MONITORINFO monitor{sizeof(monitor)};
    GetMonitorInfoW(MonitorFromWindow(clock,MONITOR_DEFAULTTONEAREST),&monitor); work=monitor.rcWork;
    int dx=before.right+24<=work.right?24:(before.left-24>=work.left?-24:0);
    int dy=before.bottom+24<=work.bottom?24:(before.top-24>=work.top?-24:0);
    SetCursorPos(before.left+30,before.top+30);
    SendMessageW(clock,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(30,30));
    SetCursorPos(before.left+30+dx,before.top+30+dy);
    SendMessageW(clock,WM_MOUSEMOVE,MK_LBUTTON,0); SendMessageW(clock,WM_LBUTTONUP,0,0);
    SetCursorPos(savedCursor.x,savedCursor.y); RECT moved; GetWindowRect(clock,&moved);
    if(!check(moved.left==before.left+dx && moved.top==before.top+dy,"dragging moves the existing clock without reparenting")) return false;
    SendMessageW(controller,WM_COMMAND,1,0);
    auto monitors=displays::enumerate();
    if(monitors.size()>1) {
        SendMessageW(controller,WM_COMMAND,401,0); pump(80); discover();
        if(!check(windows.size()==2,"enable a second physical monitor")) return false;
        bool first=false,second=false;
        for(HWND window : windows) {
            HMONITOR monitorHandle=MonitorFromWindow(window,MONITOR_DEFAULTTONEAREST);
            first|=monitorHandle==monitors[0].handle; second|=monitorHandle==monitors[1].handle;
            RECT bounds; GetWindowRect(window,&bounds);
            for(const auto& display : monitors) if(display.handle==monitorHandle)
                if(!check(bounds.left>=display.work.left && bounds.top>=display.work.top && bounds.right<=display.work.right && bounds.bottom<=display.work.bottom,"clock stays fully inside its selected monitor work area")) return false;
        }
        if(!check(first&&second,"each clock is on its selected monitor")) return false;
        SendMessageW(controller,WM_COMMAND,4,0); SendMessageW(controller,WM_COMMAND,1,0);
        HWND primaryClock=nullptr,secondaryClock=nullptr;
        for(HWND window : windows) { if(MonitorFromWindow(window,MONITOR_DEFAULTTONEAREST)==monitors[0].handle) primaryClock=window; else secondaryClock=window; }
        RECT primaryBefore,secondaryBefore,primaryAfter,secondaryAfter;
        GetWindowRect(primaryClock,&primaryBefore); GetWindowRect(secondaryClock,&secondaryBefore);
        if(monitors[1].work.right-monitors[1].work.left>=320 && monitors[1].work.bottom-monitors[1].work.top>=192)
            if(!check(secondaryBefore.right-secondaryBefore.left==320,"small preset uses physical pixels on the secondary monitor")) return false;
        SendMessageW(secondaryClock,WM_MOUSEWHEEL,MAKEWPARAM(0,WHEEL_DELTA),0);
        GetWindowRect(primaryClock,&primaryAfter); GetWindowRect(secondaryClock,&secondaryAfter);
        std::printf("Secondary resize: %ld -> %ld physical pixels.\n",secondaryBefore.right-secondaryBefore.left,secondaryAfter.right-secondaryAfter.left);
        if(!check(EqualRect(&primaryBefore,&primaryAfter),"resizing the second clock leaves the primary clock unchanged")) return false;
        if(monitors[1].work.right-monitors[1].work.left>=360 && monitors[1].work.bottom-monitors[1].work.top>=216)
            if(!check(secondaryAfter.right-secondaryAfter.left==secondaryBefore.right-secondaryBefore.left+40,"per-monitor wheel resizing")) return false;
        SendMessageW(controller,WM_COMMAND,1,0);
        printMemory("Two monitors");
        SendMessageW(controller,WM_DISPLAYCHANGE,0,0); pump(80); discover();
        if(!check(windows.size()==2,"display refresh preserves selected monitors")) return false;
        SendMessageW(controller,WM_COMMAND,400,0); pump(60); discover();
        if(!check(windows.size()==1 && MonitorFromWindow(windows[0],MONITOR_DEFAULTTONEAREST)==monitors[1].handle,"disable only the primary clock")) return false;
        SendMessageW(controller,WM_COMMAND,401,0); pump(50); discover();
        if(!check(windows.empty() && IsWindow(controller),"all displays may be deselected while the tray remains available")) return false;
        SendMessageW(controller,WM_COMMAND,400,0); pump(50); discover();
    }
    SendMessageW(controller,WM_COMMAND,2,0); pump(80); discover();
    for(HWND window : windows) if(!check((GetWindowLongPtrW(window,GWL_EXSTYLE)&WS_EX_TOPMOST) && !GetParent(window),"live topmost mode")) return false;
    SendMessageW(controller,WM_COMMAND,2,0); pump(80); discover();
    for(HWND window : windows) if(!check(GetParent(window) && !(GetWindowLongPtrW(window,GWL_EXSTYLE)&WS_EX_TOPMOST),"return to desktop mode")) return false;
    return true;
}
int main() {
    displays::configureDpiAwareness(); STARTUPINFOW startup{sizeof(startup)}; PROCESS_INFORMATION process{};
    wchar_t command[]=L"dist\\SegmentCrew.exe --diagnostic";
    if(!CreateProcessW(nullptr,command,nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&startup,&process)) return 1;
    targetProcess=process.dwProcessId; pump(700);
    targetHandle=process.hProcess;
    HWND controller=FindWindowW(L"SegmentCrew.Native.Widget",L"SegmentCrew controller"); DWORD owner=0;
    if(controller) GetWindowThreadProcessId(controller,&owner);
    if(owner!=targetProcess) { CloseHandle(process.hThread); CloseHandle(process.hProcess); std::puts("FAIL: close other clock instances before running this test."); return 2; }
    bool valid=exercise(controller); PostMessageW(controller,WM_CLOSE,0,0);
    WaitForSingleObject(process.hProcess,5000); CloseHandle(process.hThread); CloseHandle(process.hProcess);
    if(!valid) return 3;
    std::puts("PASS: twelve live lock/unlock transitions without parent changes, dragging, monitor toggles, all-off recovery, and live topmost/desktop transitions.");
}
