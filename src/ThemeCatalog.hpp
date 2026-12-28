#pragma once
#include <algorithm>
#include <vector>
#include "CustomTheme.hpp"

namespace themes {
struct Entry { std::wstring id; CustomTheme theme; };
class Catalog {
    void directory(const std::wstring& folder) {
        WIN32_FIND_DATAW data{};
        HANDLE search=FindFirstFileW((folder+L"\\*.ini").c_str(),&data);
        if(search==INVALID_HANDLE_VALUE) return;
        do {
            if((data.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)||data.nFileSizeHigh||data.nFileSizeLow>65536) continue;
            std::wstring name=data.cFileName;
            if(name.size()<=4 || name.size()>67 || _wcsicmp(name.c_str()+name.size()-4,L".ini")) continue;
            Entry next; next.id=name.substr(0,name.size()-4);
            if(!loadCustom((folder+L"\\"+name).c_str(),next.theme)) continue;
            bool replaced=false;
            for(auto& entry : entries) if(!_wcsicmp(entry.id.c_str(),next.id.c_str())) { entry=next; replaced=true; break; }
            if(!replaced && entries.size()<256) entries.push_back(next);
        } while(FindNextFileW(search,&data));
        FindClose(search);
    }
public:
    std::vector<Entry> entries;
    void load(const std::wstring& shipped,const std::wstring& user) {
        entries.clear(); directory(shipped); directory(user);
        if(index(L"classic")<0) {
            Entry fallback; fallback.id=L"classic"; wcscpy_s(fallback.theme.name,L"Classic Crew"); entries.push_back(fallback);
        }
        std::sort(entries.begin(),entries.end(),[](const Entry& a,const Entry& b) {
            if(a.id==L"classic") return b.id!=L"classic";
            if(b.id==L"classic") return false;
            return _wcsicmp(a.theme.name,b.theme.name)<0;
        });
    }
    int index(const wchar_t* id) const {
        for(size_t i=0;i<entries.size();++i) if(!_wcsicmp(entries[i].id.c_str(),id)) return int(i);
        return -1;
    }
    int resolve(const wchar_t* id) const { int found=index(id); return found>=0?found:index(L"classic"); }
};
}
