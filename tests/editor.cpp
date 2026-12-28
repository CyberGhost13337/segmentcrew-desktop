#include <cassert>
#include <cstdio>
#include "../src/ThemeEditor.hpp"

bool apply=false;
INT_PTR CALLBACK exercise(HWND dialog,UINT message,WPARAM w,LPARAM l) {
    INT_PTR result=themeEditor::procedure(dialog,message,w,l);
    if(message==WM_INITDIALOG) {
        assert(SendDlgItemMessageW(dialog,211,CB_GETCOUNT,0,0)==4);
        assert(SendDlgItemMessageW(dialog,212,CB_GETCOUNT,0,0)==5);
        SetDlgItemTextW(dialog,210,L"Edited woodland");
        SendDlgItemMessageW(dialog,211,CB_SETCURSEL,1,0);
        SendMessageW(dialog,WM_COMMAND,MAKEWPARAM(211,CBN_SELCHANGE),0);
        auto state=reinterpret_cast<themeEditor::State*>(l);
        assert(state->draft.palette.material==themes::Material::Branches);
        SendDlgItemMessageW(dialog,212,CB_SETCURSEL,2,0);
        SendMessageW(dialog,WM_COMMAND,MAKEWPARAM(212,CBN_SELCHANGE),0);
        assert(state->draft.palette.workers==themes::Workers::Lumberjacks);
        PostMessageW(dialog,WM_COMMAND,apply?IDOK:IDCANCEL,0);
    }
    return result;
}
int main() {
    wchar_t path[MAX_PATH]; GetFullPathNameW(L"dist\\editor-test.ini",MAX_PATH,path,nullptr);
    DeleteFileW(path);
    for(int mode=0;mode<2;++mode) {
        themeEditor::State state; state.savePath=path; apply=mode!=0;
        INT_PTR result=DialogBoxParamW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(IDD_THEME_EDITOR),nullptr,exercise,reinterpret_cast<LPARAM>(&state));
        assert(result==(apply?IDOK:IDCANCEL));
        if(!apply) assert(GetFileAttributesW(path)==INVALID_FILE_ATTRIBUTES);
        else {
            themes::CustomTheme restored; assert(themes::loadCustom(path,restored));
            assert(!wcscmp(restored.name,L"Edited woodland"));
            assert(restored.palette.material==themes::Material::Branches);
            assert(restored.palette.workers==themes::Workers::Lumberjacks);
        }
    }
    DeleteFileW(path);
    std::puts("PASS: native editor resource, material control, preview initialization, Cancel without writing, Apply and saved-theme reload.");
}
