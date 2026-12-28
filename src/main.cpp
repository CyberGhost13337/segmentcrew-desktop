#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <shlobj.h>
#include <cwchar>
#include <algorithm>
#include <memory>
#include "resource.h"
#include "Renderer.hpp"
#include "ThemeEditor.hpp"
#include "ThemeCatalog.hpp"
#include "Displays.hpp"

namespace {
constexpr wchar_t windowClass[]=L"SegmentCrew.Native.Widget";
constexpr UINT trayMessage=WM_APP+1;
struct ClockWindow { displays::Monitor monitor; displays::Placement position; bool enabled=false; HWND window=nullptr; };
std::vector<ClockWindow> clocks;
HWND controller=nullptr,desktopHost=nullptr,iconLayer=nullptr,draggingWindow=nullptr;
HHOOK dragHook=nullptr;
constexpr UINT dragMessage=WM_APP+2;
std::unique_ptr<Renderer> renderer;
NOTIFYICONDATAW tray{}; HICON trayIcon=nullptr;
UINT taskbarCreated=0,timerInterval=0;
bool unlocked=false,pinned=false,diagnostic=false,hidden=false;
POINT dragOffset{};
wchar_t settingsPath[MAX_PATH]{},customThemePath[MAX_PATH]{};
displays::Placement legacyPosition;
crew::Plan plan{};
ULONGLONG deadline=0,diagnosticStart=0,lastMaintenance=0;
int previousSecond=-1;
themes::Catalog themeCatalog;
std::wstring selectedThemeId=L"classic",shippedThemesFolder,userThemesFolder;
LRESULT CALLBACK procedure(HWND,UINT,WPARAM,LPARAM);
void tick();

ClockWindow* findClock(HWND window) {
    if(!window) return nullptr;
    for(auto& clock : clocks) if(clock.window==window) return &clock;
    return nullptr;
}
LRESULT CALLBACK routeDrag(int code,WPARAM message,LPARAM data) {
    if(code==HC_ACTION && unlocked) {
        auto mouse=reinterpret_cast<MSLLHOOKSTRUCT*>(data);
        if(draggingWindow && (message==WM_MOUSEMOVE || message==WM_LBUTTONUP)) {
            PostMessageW(controller,dragMessage,message==WM_LBUTTONUP?1:0,MAKELPARAM(mouse->pt.x,mouse->pt.y));
            return 1;
        }
        if(message==WM_LBUTTONDOWN || message==WM_MOUSEWHEEL) {
            HWND hit=WindowFromPoint(mouse->pt),root=GetAncestor(hit,GA_ROOT);
            wchar_t name[64]{}; GetClassNameW(root,name,64);
            bool desktopHit=!wcscmp(name,L"Progman") || !wcscmp(name,L"WorkerW") || findClock(hit)!=nullptr;
            if(desktopHit && !hidden) for(const auto& clock : clocks) if(clock.enabled && IsWindowVisible(clock.window)) {
                RECT bounds; GetWindowRect(clock.window,&bounds);
                if(PtInRect(&bounds,mouse->pt)) {
                    if(message==WM_MOUSEWHEEL) {
                        PostMessageW(clock.window,WM_MOUSEWHEEL,MAKEWPARAM(0,HIWORD(mouse->mouseData)),MAKELPARAM(mouse->pt.x,mouse->pt.y)); return 1;
                    }
                    draggingWindow=clock.window; dragOffset={mouse->pt.x-clock.position.x,mouse->pt.y-clock.position.y}; return 1;
                }
            }
        }
    }
    return CallNextHookEx(dragHook,code,message,data);
}
ULONGLONG nowMs() {
    if(diagnostic) return 13300000000000ULL+(20*3600+59*60+46)*1000ULL+(GetTickCount64()-diagnosticStart)*4;
    FILETIME ft; GetSystemTimeAsFileTime(&ft);
    ULARGE_INTEGER value; value.LowPart=ft.dwLowDateTime; value.HighPart=ft.dwHighDateTime;
    return value.QuadPart/10000;
}
scene::Face faceAt(ULONGLONG ms) {
    ULARGE_INTEGER value; value.QuadPart=ms*10000;
    FILETIME utc{value.LowPart,value.HighPart},local; SYSTEMTIME time;
    FileTimeToLocalFileTime(&utc,&local); FileTimeToSystemTime(&local,&time);
    return scene::format(time.wHour,time.wMinute);
}
void saveSettings() {
    // Diagnostics never overwrite the user's display choices or position.
    if(diagnostic) return;
    for(const auto& clock : clocks) displays::save(settingsPath,clock.monitor.id,clock.position,clock.enabled);
    if(!clocks.empty()) legacyPosition=clocks.front().position;
    wchar_t value[32];
    auto write=[&](const wchar_t* key,int number) { swprintf_s(value,L"%d",number); WritePrivateProfileStringW(L"Widget",key,value,settingsPath); };
    write(L"X",legacyPosition.x); write(L"Y",legacyPosition.y); write(L"Width",legacyPosition.width);
    write(L"Pinned",pinned); write(L"MonitorSelectionVersion",1);
    WritePrivateProfileStringW(L"Widget",L"Theme",selectedThemeId.c_str(),settingsPath);
}
void reloadThemes() {
    themeCatalog.load(shippedThemesFolder,userThemesFolder);
    int selected=themeCatalog.resolve(selectedThemeId.c_str());
    selectedThemeId=themeCatalog.entries[selected].id;
    renderer->setPalette(themeCatalog.entries[selected].theme.palette); previousSecond=-1;
}
BOOL CALLBACK findDesktop(HWND candidate,LPARAM result) {
    if(FindWindowExW(candidate,nullptr,L"SHELLDLL_DefView",nullptr)) {
        HWND worker=FindWindowExW(nullptr,candidate,L"WorkerW",nullptr);
        if(worker) { *reinterpret_cast<HWND*>(result)=worker; return FALSE; }
    }
    return TRUE;
}
void resolveDesktop() {
    desktopHost=nullptr; iconLayer=nullptr;
    if(pinned) return;
    HWND progman=FindWindowW(L"Progman",nullptr); DWORD_PTR ignored=0;
    if(progman) SendMessageTimeoutW(progman,0x052c,0xd,1,SMTO_ABORTIFHUNG,1000,&ignored);
    if(progman && (GetWindowLongPtrW(progman,GWL_EXSTYLE)&WS_EX_NOREDIRECTIONBITMAP)) {
        iconLayer=FindWindowExW(progman,nullptr,L"SHELLDLL_DefView",nullptr);
        if(iconLayer) desktopHost=progman;
    }
    if(!desktopHost) EnumWindows(findDesktop,reinterpret_cast<LPARAM>(&desktopHost));
}
void place(ClockWindow& clock) {
    displays::clamp(clock.position,clock.monitor.work);
    if(!IsWindow(clock.window)) return;
    POINT p{clock.position.x,clock.position.y}; HWND parent=GetParent(clock.window);
    if(parent) ScreenToClient(parent,&p);
    // Move mode must stay in the same compositor slot as locked mode.
    HWND order=pinned?HWND_TOPMOST:(parent?(unlocked?HWND_TOP:(iconLayer?iconLayer:HWND_TOP)):HWND_BOTTOM);
    SetWindowPos(clock.window,order,p.x,p.y,clock.position.width,displays::height(clock.position),SWP_NOACTIVATE);
    InvalidateRect(clock.window,nullptr,FALSE);
}
void destroyWindows() {
    draggingWindow=nullptr;
    for(auto& clock : clocks) { HWND window=clock.window; clock.window=nullptr; if(IsWindow(window)) DestroyWindow(window); }
}
void createWindow(ClockWindow& clock) {
    if(!clock.enabled || IsWindow(clock.window)) return;
    LONG_PTR ex=WS_EX_LAYERED|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE;
    if(!unlocked) ex|=WS_EX_TRANSPARENT;
    clock.window=CreateWindowExW(DWORD(ex),windowClass,L"SegmentCrew",WS_POPUP,0,0,clock.position.width,
        displays::height(clock.position),nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
    if(!clock.window) return;
    // Attach only a newly created window. Reparenting an existing layered child
    // during unlock discards its composed surface on the raised Windows desktop.
    if(!pinned && desktopHost) {
        SetWindowLongPtrW(clock.window,GWL_STYLE,WS_CHILD);
        SetParent(clock.window,desktopHost);
        if(GetParent(clock.window)!=desktopHost) SetWindowLongPtrW(clock.window,GWL_STYLE,WS_POPUP);
    }
    SetLayeredWindowAttributes(clock.window,Renderer::transparent,255,LWA_COLORKEY);
    place(clock); ShowWindow(clock.window,hidden?SW_HIDE:SW_SHOWNOACTIVATE);
}
void rebuildWindows() {
    destroyWindows(); resolveDesktop();
    for(auto& clock : clocks) createWindow(clock);
    previousSecond=-1;
}
void refreshDisplays() {
    destroyWindows(); auto old=std::move(clocks); clocks.clear();
    RECT legacyRect{legacyPosition.x,legacyPosition.y,legacyPosition.x+legacyPosition.width,legacyPosition.y+displays::height(legacyPosition)};
    HMONITOR legacyMonitor=MonitorFromRect(&legacyRect,MONITOR_DEFAULTTOPRIMARY);
    bool configured=GetPrivateProfileIntW(L"Widget",L"MonitorSelectionVersion",0,settingsPath)==1;
    for(const auto& monitor : displays::enumerate()) {
        ClockWindow clock; clock.monitor=monitor;
        displays::Placement defaults{int(monitor.work.right)-legacyPosition.width-40,
            int(monitor.work.bottom)-displays::height(legacyPosition)-32,legacyPosition.width};
        if(monitor.handle==legacyMonitor) defaults=legacyPosition;
        clock.position=displays::load(settingsPath,monitor,defaults);
        clock.enabled=displays::enabled(settingsPath,monitor.id,!configured && monitor.handle==legacyMonitor);
        for(const auto& previous : old) if(previous.monitor.id==monitor.id) { clock.position=previous.position; clock.enabled=previous.enabled; }
        if(diagnostic && old.empty()) clock.enabled=monitor.primary;
        displays::clamp(clock.position,monitor.work); clocks.push_back(clock);
    }
    resolveDesktop(); for(auto& clock : clocks) createWindow(clock); previousSecond=-1;
}
void updateInputMode() {
    // On the raised desktop, receive input directly above the icon view instead
    // of relying on a global hook that Windows may silently remove on timeout.
    bool needsHook=unlocked && !iconLayer;
    if(needsHook && !dragHook) dragHook=SetWindowsHookExW(WH_MOUSE_LL,routeDrag,GetModuleHandleW(nullptr),0);
    if(!needsHook && dragHook) { UnhookWindowsHookEx(dragHook); dragHook=nullptr; draggingWindow=nullptr; }
    renderer->setEditing(unlocked);
    for(auto& clock : clocks) if(IsWindow(clock.window)) {
        LONG_PTR style=GetWindowLongPtrW(clock.window,GWL_EXSTYLE);
        SetWindowLongPtrW(clock.window,GWL_EXSTYLE,unlocked?(style&~WS_EX_TRANSPARENT):(style|WS_EX_TRANSPARENT));
        place(clock);
    }
    previousSecond=-1;
}
void addTray() {
    tray={}; tray.cbSize=sizeof(tray); tray.hWnd=controller; tray.uID=1;
    tray.uFlags=NIF_MESSAGE|NIF_ICON|NIF_TIP; tray.uCallbackMessage=trayMessage;
    if(!trayIcon) trayIcon=static_cast<HICON>(LoadImageW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(IDI_SEGMENTCREW),
        IMAGE_ICON,GetSystemMetrics(SM_CXSMICON),GetSystemMetrics(SM_CYSMICON),LR_SHARED));
    tray.hIcon=trayIcon; wcscpy_s(tray.szTip,L"SegmentCrew - desktop clock"); Shell_NotifyIconW(NIM_ADD,&tray);
}
void executeCommand(int command) {
    if(!command) return;
    if(command==50) {
        themes::CustomTheme draft=themeCatalog.entries[themeCatalog.resolve(selectedThemeId.c_str())].theme;
        if(themeEditor::edit(controller,customThemePath,draft)) { selectedThemeId=L"custom"; reloadThemes(); }
    }
    if(command==51) ShellExecuteW(controller,L"open",userThemesFolder.c_str(),nullptr,nullptr,SW_SHOWNORMAL);
    if(command>=100 && command<100+int(themeCatalog.entries.size())) {
        const auto& entry=themeCatalog.entries[command-100]; selectedThemeId=entry.id; renderer->setPalette(entry.theme.palette); previousSecond=-1;
    }
    if(command>=400 && command<400+int(clocks.size())) {
        auto& clock=clocks[command-400]; clock.enabled=!clock.enabled;
        if(clock.enabled) createWindow(clock);
        else { HWND window=clock.window; clock.window=nullptr; if(IsWindow(window)) DestroyWindow(window); }
        previousSecond=-1;
    }
    if(command==1) { unlocked=!unlocked; updateInputMode(); }
    if(command==2) { pinned=!pinned; rebuildWindows(); }
    if(command==3) { hidden=!hidden; for(const auto& clock : clocks) if(IsWindow(clock.window)) ShowWindow(clock.window,hidden?SW_HIDE:SW_SHOWNOACTIVATE); }
    if(command>=4 && command<=6) for(auto& clock : clocks) { clock.position.width=(command-3)*160+160; place(clock); }
    if(command==7) for(auto& clock : clocks) {
        clock.position.x=int(clock.monitor.work.right)-clock.position.width-40;
        clock.position.y=int(clock.monitor.work.bottom)-displays::height(clock.position)-32; place(clock);
    }
    if(command==8) { DestroyWindow(controller); return; }
    saveSettings(); tick();
}
void menu() {
    reloadThemes(); HMENU m=CreatePopupMenu(),themeMenu=CreatePopupMenu(),monitorMenu=CreatePopupMenu();
    for(size_t i=0;i<themeCatalog.entries.size();++i) { const auto& entry=themeCatalog.entries[i];
        AppendMenuW(themeMenu,MF_STRING|(entry.id==selectedThemeId?MF_CHECKED:0),100+i,entry.theme.name); }
    AppendMenuW(themeMenu,MF_SEPARATOR,0,nullptr);
    AppendMenuW(themeMenu,MF_STRING,50,L"Create / edit custom theme...");
    AppendMenuW(themeMenu,MF_STRING,51,L"Open my theme folder");
    for(size_t i=0;i<clocks.size();++i) AppendMenuW(monitorMenu,MF_STRING|(clocks[i].enabled?MF_CHECKED:0),400+i,clocks[i].monitor.label.c_str());
    AppendMenuW(m,MF_POPUP,reinterpret_cast<UINT_PTR>(themeMenu),L"Theme");
    AppendMenuW(m,MF_POPUP,reinterpret_cast<UINT_PTR>(monitorMenu),L"Monitors");
    AppendMenuW(m,MF_SEPARATOR,0,nullptr);
    AppendMenuW(m,MF_STRING|(unlocked?MF_CHECKED:0),1,L"Move clock (drag; mouse wheel to resize)");
    AppendMenuW(m,MF_STRING|(pinned?MF_CHECKED:0),2,L"Always on top");
    AppendMenuW(m,MF_STRING|(hidden?MF_CHECKED:0),3,L"Hide clock");
    AppendMenuW(m,MF_SEPARATOR,0,nullptr);
    AppendMenuW(m,MF_STRING,4,L"Small (320 px)"); AppendMenuW(m,MF_STRING,5,L"Medium (480 px)");
    AppendMenuW(m,MF_STRING,6,L"Large (640 px)"); AppendMenuW(m,MF_STRING,7,L"Reset position");
    AppendMenuW(m,MF_SEPARATOR,0,nullptr); AppendMenuW(m,MF_STRING,8,L"Exit");
    POINT p; GetCursorPos(&p); SetForegroundWindow(controller);
    int command=TrackPopupMenu(m,TPM_RETURNCMD|TPM_RIGHTBUTTON,p.x,p.y,0,controller,nullptr);
    DestroyMenu(m); PostMessageW(controller,WM_NULL,0,0); executeCommand(command);
}
void tick() {
    ULONGLONG now=nowMs(),minute=now-now%60000; int phase=int(now%60000);
    if(phase>=47000 && deadline!=minute+60000) { deadline=minute+60000; plan.make(faceAt(minute),faceAt(deadline),DWORD(minute)); }
    int elapsed=deadline?int(static_cast<LONGLONG>(now)-static_cast<LONGLONG>(deadline)+crew::boundary):0;
    bool active=deadline && (deadline==minute || deadline==minute+60000) && elapsed>=plan.first && elapsed<plan.finish;
    HWND foreground=GetForegroundWindow(); RECT cover{}; wchar_t name[64]{};
    if(foreground) GetClassNameW(foreground,name,64);
    bool coveredByApp=!pinned && foreground!=controller && wcscmp(name,L"Progman") && wcscmp(name,L"WorkerW") && !findClock(foreground) && GetWindowRect(foreground,&cover);
    bool anyVisible=false;
    for(const auto& clock : clocks) if(clock.enabled && IsWindow(clock.window)) {
        RECT ours; GetWindowRect(clock.window,&ours);
        bool covered=coveredByApp && cover.left<=ours.left && cover.top<=ours.top && cover.right>=ours.right && cover.bottom>=ours.bottom;
        if(!covered || diagnostic) anyVisible=true;
    }
    bool sleeping=hidden||!anyVisible; int second=int(now/1000%60);
    if(!sleeping && (active || previousSecond!=second)) {
        renderer->render(active?plan.stationary(elapsed):faceAt(now),second%2==0,active?&plan:nullptr,elapsed);
        for(const auto& clock : clocks) if(IsWindow(clock.window)) InvalidateRect(clock.window,nullptr,FALSE);
    }
    previousSecond=sleeping?-1:second;
    UINT interval=active&&!sleeping?50:1000;
    if(interval!=timerInterval) { SetTimer(controller,1,interval,nullptr); timerInterval=interval; }
    if(GetTickCount64()-lastMaintenance>5000) {
        lastMaintenance=GetTickCount64();
        if(!pinned && !IsWindow(desktopHost)) rebuildWindows();
        else for(auto& clock : clocks) if(clock.enabled && !IsWindow(clock.window)) createWindow(clock);
    }
    if(diagnostic && GetTickCount64()-diagnosticStart>35000) DestroyWindow(controller);
}
LRESULT CALLBACK procedure(HWND window,UINT message,WPARAM w,LPARAM l) {
    if(taskbarCreated && message==taskbarCreated && window==controller) { addTray(); rebuildWindows(); return 0; }
    ClockWindow* clock=findClock(window);
    switch(message) {
    case WM_COMMAND: if(window==controller) executeCommand(LOWORD(w)); return 0;
    case dragMessage:
        if(window==controller) {
            ClockWindow* dragged=findClock(draggingWindow);
            if(dragged) { dragged->position.x=GET_X_LPARAM(l)-dragOffset.x; dragged->position.y=GET_Y_LPARAM(l)-dragOffset.y; place(*dragged); }
            if(w) { draggingWindow=nullptr; saveSettings(); }
        }
        return 0;
    case WM_TIMER: if(window==controller) tick(); return 0;
    case trayMessage: if(l==WM_RBUTTONUP || l==WM_LBUTTONUP) menu(); return 0;
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: { PAINTSTRUCT ps; HDC target=BeginPaint(window,&ps);
        if(clock && renderer) { RECT r; GetClientRect(window,&r); renderer->paint(target,r.right,r.bottom); }
        EndPaint(window,&ps); return 0; }
    case WM_LBUTTONDOWN:
        if(clock && unlocked) { POINT cursor; GetCursorPos(&cursor); dragOffset={cursor.x-clock->position.x,cursor.y-clock->position.y}; draggingWindow=window; SetCapture(window); }
        return 0;
    case WM_MOUSEMOVE:
        if(clock && draggingWindow==window && (w&MK_LBUTTON)) { POINT cursor; GetCursorPos(&cursor);
            clock->position.x=cursor.x-dragOffset.x; clock->position.y=cursor.y-dragOffset.y; place(*clock); }
        return 0;
    case WM_LBUTTONUP:
        if(draggingWindow==window) { draggingWindow=nullptr; ReleaseCapture(); saveSettings(); } return 0;
    case WM_CAPTURECHANGED:
        if(draggingWindow==window) { draggingWindow=nullptr; saveSettings(); } return 0;
    case WM_MOUSEWHEEL:
        if(clock && unlocked) { clock->position.width=std::clamp(clock->position.width+(GET_WHEEL_DELTA_WPARAM(w)>0?40:-40),240,1280); place(*clock); saveSettings(); } return 0;
    case WM_CONTEXTMENU: menu(); return 0;
    case WM_DISPLAYCHANGE: if(window==controller) refreshDisplays(); return 0;
    case WM_SETTINGCHANGE: if(window==controller && w==SPI_SETWORKAREA) refreshDisplays(); return 0;
    case WM_POWERBROADCAST: previousSecond=-1; return TRUE;
    case WM_CLOSE: DestroyWindow(controller); return 0;
    case WM_DESTROY: if(window==controller) { if(dragHook) { UnhookWindowsHookEx(dragHook); dragHook=nullptr; } Shell_NotifyIconW(NIM_DELETE,&tray); destroyWindows(); PostQuitMessage(0); } return 0;
    }
    return DefWindowProcW(window,message,w,l);
}
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR command,int) {
    HANDLE single=CreateMutexW(nullptr,TRUE,L"Local\\SegmentCrew.Native.Widget.Singleton");
    if(!single || GetLastError()==ERROR_ALREADY_EXISTS) { if(single) CloseHandle(single); return 0; }
    displays::configureDpiAwareness(); SetPriorityClass(GetCurrentProcess(),BELOW_NORMAL_PRIORITY_CLASS);
    diagnostic=wcsstr(command,L"--diagnostic")!=nullptr; diagnosticStart=GetTickCount64();
    wchar_t folder[MAX_PATH]; if(FAILED(SHGetFolderPathW(nullptr,CSIDL_LOCAL_APPDATA,nullptr,0,folder))) return 1;
    wcscat_s(folder,L"\\SegmentCrew"); CreateDirectoryW(folder,nullptr); swprintf_s(settingsPath,L"%s\\settings.ini",folder);
    userThemesFolder=std::wstring(folder)+L"\\Themes"; CreateDirectoryW(userThemesFolder.c_str(),nullptr);
    swprintf_s(customThemePath,L"%s\\custom.ini",userThemesFolder.c_str());
    wchar_t executable[MAX_PATH]; GetModuleFileNameW(nullptr,executable,MAX_PATH); shippedThemesFolder=executable;
    shippedThemesFolder=shippedThemesFolder.substr(0,shippedThemesFolder.find_last_of(L"\\/"))+L"\\Themes";
    RECT area; SystemParametersInfoW(SPI_GETWORKAREA,0,&area,0);
    legacyPosition.width=std::clamp(int(GetPrivateProfileIntW(L"Widget",L"Width",480,settingsPath)),240,1280);
    legacyPosition.x=int(GetPrivateProfileIntW(L"Widget",L"X",area.right-legacyPosition.width-40,settingsPath));
    legacyPosition.y=int(GetPrivateProfileIntW(L"Widget",L"Y",area.bottom-displays::height(legacyPosition)-32,settingsPath));
    pinned=GetPrivateProfileIntW(L"Widget",L"Pinned",0,settingsPath)!=0;
    if(diagnostic) { pinned=wcsstr(command,L"--diagnostic-topmost")!=nullptr; unlocked=wcsstr(command,L"--diagnostic-move")!=nullptr; }
    renderer=std::make_unique<Renderer>();
    if(!renderer->valid()) return 1;
    wchar_t savedTheme[64]; GetPrivateProfileStringW(L"Widget",L"Theme",L"classic",savedTheme,64,settingsPath);
    selectedThemeId=savedTheme; reloadThemes(); renderer->setEditing(unlocked); renderer->render(faceAt(nowMs()),true);
    WNDCLASSW type{}; type.lpfnWndProc=procedure; type.hInstance=instance; type.lpszClassName=windowClass;
    type.hCursor=LoadCursorW(nullptr,IDC_ARROW); type.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(IDI_SEGMENTCREW)); RegisterClassW(&type);
    taskbarCreated=RegisterWindowMessageW(L"TaskbarCreated");
    controller=CreateWindowExW(WS_EX_TOOLWINDOW,windowClass,L"SegmentCrew controller",WS_POPUP,0,0,0,0,nullptr,nullptr,instance,nullptr);
    if(!controller) return 1;
    addTray(); refreshDisplays(); updateInputMode(); tick();
    MSG message; while(GetMessageW(&message,nullptr,0,0)>0) { TranslateMessage(&message); DispatchMessageW(&message); }
    renderer.reset(); ReleaseMutex(single); CloseHandle(single); return 0;
}
