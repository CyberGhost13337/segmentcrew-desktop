#include <windows.h>
#include <cassert>
#include <cstdio>
#include "../src/resource.h"
#include <initializer_list>

int main() {
    HMODULE module=LoadLibraryExW(L"dist\\SegmentCrew.exe",nullptr,LOAD_LIBRARY_AS_DATAFILE);
    assert(module);
    HDC dc=CreateCompatibleDC(nullptr);
    HBITMAP bitmap=CreateBitmap(256,256,1,32,nullptr);
    HGDIOBJ previous=SelectObject(dc,bitmap);
    // Initialize GDI's lazily allocated stock brush before taking the baseline.
    SetDCBrushColor(dc,RGB(248,248,248)); RECT warmup{0,0,256,256};
    FillRect(dc,&warmup,static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
    // The first LoadImage initializes four cached GDI objects in Windows.
    HICON warmIcon=static_cast<HICON>(LoadImageW(module,MAKEINTRESOURCEW(IDI_SEGMENTCREW),IMAGE_ICON,16,16,0));
    assert(warmIcon); DestroyIcon(warmIcon);
    DWORD gdi=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
    DWORD user=GetGuiResources(GetCurrentProcess(),GR_USEROBJECTS);
    for(int size : {16,20,24,32,40,48,64,128,256}) {
        HICON icon=static_cast<HICON>(LoadImageW(module,MAKEINTRESOURCEW(IDI_SEGMENTCREW),IMAGE_ICON,size,size,0));
        assert(icon);
        ICONINFO info{}; assert(GetIconInfo(icon,&info));
        BITMAP details{}; GetObjectW(info.hbmColor,sizeof(details),&details);
        assert(details.bmWidth==size && details.bmHeight==size);
        for(COLORREF background : {RGB(248,248,248),RGB(28,30,36)}) {
            SetDCBrushColor(dc,background); RECT area{0,0,256,256};
            FillRect(dc,&area,static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
            assert(DrawIconEx(dc,0,0,icon,size,size,0,nullptr,DI_NORMAL));
            assert(GetPixel(dc,0,0)==background);
            assert(GetPixel(dc,size/2,size/2)!=background);
        }
        DeleteObject(info.hbmColor); DeleteObject(info.hbmMask); DestroyIcon(icon);
        GdiFlush();
        DWORD currentGdi=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
        DWORD currentUser=GetGuiResources(GetCurrentProcess(),GR_USEROBJECTS);
        assert(currentGdi==gdi && currentUser==user);
    }
    SelectObject(dc,previous); DeleteObject(bitmap); DeleteDC(dc);
    FreeLibrary(module);
    std::puts("PASS: embedded icon loads at all nine sizes, transparent corners render on light/dark backgrounds, no GDI or USER object leaks.");
}
