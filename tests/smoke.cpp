#include <windows.h>
#include <psapi.h>
#include <cstdio>
#include <cwchar>

DWORD targetProcess=0;
HWND clockWindow=nullptr;
BOOL CALLBACK inspect(HWND window,LPARAM) {
    DWORD process; GetWindowThreadProcessId(window,&process);
    wchar_t title[128]; GetWindowTextW(window,title,128);
    if(process==targetProcess && !wcscmp(title,L"SegmentCrew")) clockWindow=window;
    return TRUE;
}
BOOL CALLBACK inspectTop(HWND window,LPARAM value) {
    inspect(window,value); EnumChildWindows(window,inspect,value); return TRUE;
}
bool checkPlacement(const wchar_t* mode,bool topmost) {
    STARTUPINFOW startup{sizeof(startup)}; PROCESS_INFORMATION process{};
    wchar_t command[256]; swprintf_s(command,L"dist\\SegmentCrew.exe %s",mode);
    if(!CreateProcessW(nullptr,command,nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&startup,&process)) return false;
    Sleep(1200); targetProcess=process.dwProcessId; clockWindow=nullptr; EnumWindows(inspectTop,0);
    bool valid=clockWindow && IsWindowVisible(clockWindow);
    if(valid) {
        bool actualTopmost=(GetWindowLongPtrW(clockWindow,GWL_EXSTYLE)&WS_EX_TOPMOST)!=0;
        valid=actualTopmost==topmost && (topmost?GetParent(clockWindow)==nullptr:GetParent(clockWindow)!=nullptr);
        PostMessageW(clockWindow,WM_CLOSE,0,0);
    }
    WaitForSingleObject(process.hProcess,5000); CloseHandle(process.hThread); CloseHandle(process.hProcess);
    return valid;
}
int main() {
    STARTUPINFOW startup{sizeof(startup)}; startup.dwFlags=STARTF_USESHOWWINDOW; startup.wShowWindow=SW_HIDE;
    PROCESS_INFORMATION process{};
    wchar_t command[]=L"dist\\SegmentCrew.exe --diagnostic";
    if(!CreateProcessW(nullptr,command,nullptr,nullptr,FALSE,0,nullptr,nullptr,&startup,&process)) return 1;
    targetProcess=process.dwProcessId;
    Sleep(1500);
    if(WaitForSingleObject(process.hProcess,0)==WAIT_OBJECT_0) { std::puts("FAIL: diagnostic process exited early (another instance may be running)."); return 2; }
    EnumWindows(inspectTop,0);
    if(!clockWindow || !IsWindowVisible(clockWindow)) { std::puts("FAIL: clock window missing or hidden."); return 3; }
    wchar_t parentClass[128]{}; GetClassNameW(GetParent(clockWindow),parentClass,128);
    std::wprintf(L"Desktop parent: %s\n",parentClass[0]?parentClass:L"none (bottom-window fallback)");
    if(wcscmp(parentClass,L"Progman") && wcscmp(parentClass,L"WorkerW")) {
        std::puts("FAIL: the clock did not attach to an Explorer desktop surface.");
        PostMessageW(clockWindow,WM_CLOSE,0,0); return 7;
    }
    if(GetWindowLongPtrW(clockWindow,GWL_EXSTYLE)&WS_EX_TOPMOST) return 8;
    FILE* report=nullptr; fopen_s(&report,"dist/resource-samples.csv","w");
    if(!report) return 4;
    std::fprintf(report,"seconds,working_set_bytes,private_bytes,gdi_objects,handles,cpu_100ns\n");
    DWORD maxGdi=0,minGdi=99999;
    for(int sample=0;sample<6;++sample) {
        PROCESS_MEMORY_COUNTERS_EX memory{}; memory.cb=sizeof(memory);
        if(!GetProcessMemoryInfo(process.hProcess,reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&memory),sizeof(memory))) return 5;
        DWORD handles=0; GetProcessHandleCount(process.hProcess,&handles);
        FILETIME creation,exit,kernel,user;
        GetProcessTimes(process.hProcess,&creation,&exit,&kernel,&user);
        ULARGE_INTEGER kernelTime,userTime;
        kernelTime.LowPart=kernel.dwLowDateTime; kernelTime.HighPart=kernel.dwHighDateTime;
        userTime.LowPart=user.dwLowDateTime; userTime.HighPart=user.dwHighDateTime;
        DWORD gdi=GetGuiResources(process.hProcess,GR_GDIOBJECTS);
        if(gdi>maxGdi) maxGdi=gdi; if(gdi<minGdi) minGdi=gdi;
        std::fprintf(report,"%d,%zu,%zu,%lu,%lu,%llu\n",sample*5,memory.WorkingSetSize,memory.PrivateUsage,gdi,handles,kernelTime.QuadPart+userTime.QuadPart);
        std::printf("%ds: RAM %.2f MiB; private %.2f MiB; GDI %lu; handles %lu\n",sample*5,memory.WorkingSetSize/1048576.0,memory.PrivateUsage/1048576.0,gdi,handles);
        if(sample<5) Sleep(5000);
    }
    std::fclose(report);
    DWORD wait=WaitForSingleObject(process.hProcess,15000), exitCode=1;
    GetExitCodeProcess(process.hProcess,&exitCode);
    CloseHandle(process.hThread); CloseHandle(process.hProcess);
    if(wait!=WAIT_OBJECT_0 || exitCode!=0 || maxGdi>minGdi+2) return 6;
    if(!checkPlacement(L"--diagnostic-move",false)) return 9;
    if(!checkPlacement(L"--diagnostic-topmost",true)) return 10;
    std::puts("PASS: visible desktop window, accelerated minute transitions, stable GDI handles, clean automatic exit.");
    std::puts("PASS: default and move modes stay on the desktop; explicit always-on-top mode uses a topmost window.");
    return 0;
}
