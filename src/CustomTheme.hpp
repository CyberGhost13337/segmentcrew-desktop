#pragma once
#include <string>
#include "Themes.hpp"

namespace themes {
inline constexpr COLORREF Palette::* colorFields[]={&Palette::segment,&Palette::edge,&Palette::ladder,&Palette::outline,&Palette::clothing,&Palette::helmet,&Palette::vest,&Palette::trim};
inline constexpr const wchar_t* colorKeys[]={L"DigitFill",L"DigitEdge",L"Ladder",L"Outline",L"Clothing",L"Helmet",L"Vest",L"Highlight"};
struct CustomTheme { wchar_t name[64]=L"My theme"; Palette palette=fallbackPalette; };
inline bool parseColor(const wchar_t* text,COLORREF& color) {
    if(!text || wcslen(text)!=7 || text[0]!=L'#') return false;
    unsigned value=0;
    for(int i=1;i<7;++i) {
        wchar_t c=text[i]; int digit=c>=L'0'&&c<=L'9'?c-L'0':c>=L'a'&&c<=L'f'?c-L'a'+10:c>=L'A'&&c<=L'F'?c-L'A'+10:-1;
        if(digit<0) return false; value=(value<<4)|digit;
    }
    color=RGB((value>>16)&255,(value>>8)&255,value&255);
    return color!=RGB(1,2,3);
}
inline void colorText(COLORREF color,wchar_t (&text)[16]) { swprintf_s(text,L"#%02X%02X%02X",GetRValue(color),GetGValue(color),GetBValue(color)); }
inline bool loadCustom(const wchar_t* path,CustomTheme& result) {
    if(GetPrivateProfileIntW(L"Theme",L"Version",0,path)!=1) return false;
    CustomTheme next; wchar_t value[64];
    GetPrivateProfileStringW(L"Theme",L"Name",L"",next.name,64,path);
    if(!next.name[0]) return false;
    GetPrivateProfileStringW(L"Theme",L"Material",L"",value,64,path);
    int material=-1;
    for(int i=0;i<4;++i) if(!wcscmp(value,materialIds[i])) material=i;
    if(material<0) return false;
    next.palette.material=static_cast<Material>(material);
    GetPrivateProfileStringW(L"Theme",L"Workers",L"auto",value,64,path);
    int workers=-1;
    for(int i=0;i<5;++i) if(!wcscmp(value,workerIds[i])) workers=i;
    if(workers<0) return false;
    next.palette.workers=static_cast<Workers>(workers);
    for(int i=0;i<8;++i) {
        GetPrivateProfileStringW(L"Colors",colorKeys[i],L"",value,64,path);
        if(!parseColor(value,next.palette.*colorFields[i])) return false;
    }
    result=next; return true;
}
inline bool saveCustom(const wchar_t* path,const CustomTheme& theme) {
    if(!theme.name[0] || wcschr(theme.name,L'\n') || wcschr(theme.name,L'\r') || wcschr(theme.name,L'[') || wcschr(theme.name,L']')) return false;
    int material=static_cast<int>(theme.palette.material);
    if(material<0 || material>=4) return false;
    int workers=static_cast<int>(theme.palette.workers);
    if(workers<0 || workers>=5) return false;
    std::wstring text=L"\xFEFF[Theme]\r\nVersion=1\r\nName=";
    text+=theme.name; text+=L"\r\nMaterial="; text+=materialIds[material]; text+=L"\r\nWorkers="; text+=workerIds[workers]; text+=L"\r\n\r\n[Colors]\r\n";
    for(int i=0;i<8;++i) {
        wchar_t value[16]; COLORREF color=theme.palette.*colorFields[i];
        if(color==RGB(1,2,3)) return false;
        colorText(color,value); text+=colorKeys[i]; text+=L"="; text+=value; text+=L"\r\n";
    }
    HANDLE file=CreateFileW(path,GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file==INVALID_HANDLE_VALUE) return false;
    DWORD bytes=DWORD(text.size()*sizeof(wchar_t)),written=0;
    bool ok=WriteFile(file,text.data(),bytes,&written,nullptr)&&written==bytes;
    CloseHandle(file); WritePrivateProfileStringW(nullptr,nullptr,nullptr,path); return ok;
}
}
