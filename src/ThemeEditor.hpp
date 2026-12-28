#pragma once
#include <windows.h>
#include <commdlg.h>
#include "CustomTheme.hpp"
#include "Renderer.hpp"
#include "resource.h"

namespace themeEditor {
struct State {
    themes::CustomTheme draft;
    const wchar_t* savePath;
    Renderer preview;
    crew::Plan plan{};
    COLORREF customColors[16]{};
};
inline void refresh(HWND dialog,State& state) {
    SetDlgItemTextW(dialog,210,state.draft.name);
    SendDlgItemMessageW(dialog,211,CB_SETCURSEL,static_cast<int>(state.draft.palette.material),0);
    SendDlgItemMessageW(dialog,212,CB_SETCURSEL,static_cast<int>(state.draft.palette.workers),0);
    const wchar_t* labels[]={L"Digit fill",L"Edges / leaves",L"Ladders / floor",L"Outlines",L"Clothes",L"Headwear",L"Shirt / apron",L"Highlights"};
    for(int i=0;i<8;++i) {
        wchar_t color[16],label[80]; themes::colorText(state.draft.palette.*themes::colorFields[i],color);
        swprintf_s(label,L"%s  %s",labels[i],color); SetDlgItemTextW(dialog,220+i,label);
    }
    state.preview.setPalette(state.draft.palette);
    state.preview.setEditing(true);
    state.preview.render(state.plan.stationary(6500),true,&state.plan,6500);
    InvalidateRect(GetDlgItem(dialog,230),nullptr,FALSE);
}
inline bool chooseFile(HWND dialog,bool exporting,wchar_t (&path)[MAX_PATH]) {
    OPENFILENAMEW file{}; file.lStructSize=sizeof(file); file.hwndOwner=dialog;
    file.lpstrFilter=L"SegmentCrew theme (*.ini)\0*.ini\0\0"; file.lpstrFile=path; file.nMaxFile=MAX_PATH;
    file.lpstrDefExt=L"ini"; file.Flags=OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR|(exporting?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);
    return exporting?GetSaveFileNameW(&file)!=FALSE:GetOpenFileNameW(&file)!=FALSE;
}
inline INT_PTR CALLBACK procedure(HWND dialog,UINT message,WPARAM w,LPARAM l) {
    auto state=reinterpret_cast<State*>(GetWindowLongPtrW(dialog,DWLP_USER));
    if(message==WM_INITDIALOG) {
        state=reinterpret_cast<State*>(l); SetWindowLongPtrW(dialog,DWLP_USER,l);
        SendDlgItemMessageW(dialog,210,EM_SETLIMITTEXT,63,0);
        for(auto name : themes::materialNames) SendDlgItemMessageW(dialog,211,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(name));
        for(auto name : themes::workerNames) SendDlgItemMessageW(dialog,212,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(name));
        state->plan.make(scene::format(20,59),scene::format(21,0),42);
        refresh(dialog,*state); return TRUE;
    }
    if(!state) return FALSE;
    if(message==WM_DRAWITEM && w==230) {
        auto item=reinterpret_cast<DRAWITEMSTRUCT*>(l);
        state->preview.paint(item->hDC,item->rcItem.right-item->rcItem.left,item->rcItem.bottom-item->rcItem.top);
        return TRUE;
    }
    if(message==WM_CLOSE) { EndDialog(dialog,IDCANCEL); return TRUE; }
    if(message!=WM_COMMAND) return FALSE;
    int command=LOWORD(w);
    if(command==IDCANCEL) { EndDialog(dialog,IDCANCEL); return TRUE; }
    if(command==211 && HIWORD(w)==CBN_SELCHANGE) {
        GetDlgItemTextW(dialog,210,state->draft.name,64);
        state->draft.palette.material=static_cast<themes::Material>(SendDlgItemMessageW(dialog,211,CB_GETCURSEL,0,0));
        refresh(dialog,*state); return TRUE;
    }
    if(command==212 && HIWORD(w)==CBN_SELCHANGE) {
        GetDlgItemTextW(dialog,210,state->draft.name,64);
        state->draft.palette.workers=static_cast<themes::Workers>(SendDlgItemMessageW(dialog,212,CB_GETCURSEL,0,0));
        refresh(dialog,*state); return TRUE;
    }
    if(command>=220 && command<228) {
        COLORREF& color=state->draft.palette.*themes::colorFields[command-220];
        CHOOSECOLORW picker{}; picker.lStructSize=sizeof(picker); picker.hwndOwner=dialog;
        picker.rgbResult=color; picker.lpCustColors=state->customColors; picker.Flags=CC_FULLOPEN|CC_RGBINIT;
        if(ChooseColorW(&picker)) {
            if(picker.rgbResult==Renderer::transparent) { MessageBoxW(dialog,L"Choose another color; #010203 is reserved for transparency.",L"Theme color",MB_ICONINFORMATION); return TRUE; }
            GetDlgItemTextW(dialog,210,state->draft.name,64); color=picker.rgbResult; refresh(dialog,*state);
        }
        return TRUE;
    }
    if(command==231) {
        wchar_t path[MAX_PATH]{}; themes::CustomTheme imported;
        if(chooseFile(dialog,false,path)) {
            if(themes::loadCustom(path,imported)) { state->draft=imported; refresh(dialog,*state); }
            else MessageBoxW(dialog,L"This file is not a valid SegmentCrew version 1 theme.",L"Import theme",MB_ICONERROR);
        }
        return TRUE;
    }
    if(command==IDOK || command==232) {
        GetDlgItemTextW(dialog,210,state->draft.name,64);
        wchar_t path[MAX_PATH]{};
        const wchar_t* destination=state->savePath;
        if(command==232) {
            std::wstring name=state->draft.name;
            for(auto& c : name) if(c<32 || wcschr(L"<>:\"/\\|?*",c)) c=L'-';
            if(name.empty()) name=L"My theme";
            std::wstring folder=state->savePath;
            folder=folder.substr(0,folder.find_last_of(L"\\/"));
            swprintf_s(path,L"%s\\%s.ini",folder.c_str(),name.c_str());
            if(!chooseFile(dialog,true,path)) return TRUE;
            destination=path;
        }
        if(!themes::saveCustom(destination,state->draft)) {
            MessageBoxW(dialog,L"Unable to save the theme. Use a name without brackets or line breaks and choose a writable folder.",L"Save theme",MB_ICONERROR);
            return TRUE;
        }
        if(command==IDOK) EndDialog(dialog,IDOK);
        return TRUE;
    }
    return FALSE;
}
inline bool edit(HWND owner,const wchar_t* path,themes::CustomTheme& theme) {
    State state; state.draft=theme; state.savePath=path;
    if(DialogBoxParamW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(IDD_THEME_EDITOR),owner,procedure,reinterpret_cast<LPARAM>(&state))!=IDOK) return false;
    theme=state.draft; return true;
}
}
