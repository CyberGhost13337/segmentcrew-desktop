#pragma once
#include <windows.h>
#include <cmath>
#include <initializer_list>
#include "../vendor/Crew.hpp"
#include "Themes.hpp"

// Drawing and worker design adapted from pcupit/SegmentCrew, MIT license.
// One fixed 320 x 240 DIB is reused for the lifetime of the process.
class Renderer {
    HDC dc_ = nullptr;
    HBITMAP bitmap_ = nullptr;
    HGDIOBJ previous_ = nullptr;
    void* pixels_ = nullptr;
    themes::Palette colors_=themes::fallbackPalette;
    const themes::Palette* palette_ = &colors_;
public:
    static constexpr COLORREF transparent = RGB(1, 2, 3);
    void setPalette(const themes::Palette& palette) { colors_=palette; }
    COLORREF sample(int x,int y) { return GetPixel(dc_,x,y); }
    Renderer() {
        dc_ = CreateCompatibleDC(nullptr);
        BITMAPINFO info{};
        info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        info.bmiHeader.biWidth = 320;
        info.bmiHeader.biHeight = -240;
        info.bmiHeader.biPlanes = 1;
        info.bmiHeader.biBitCount = 32;
        bitmap_ = CreateDIBSection(dc_, &info, DIB_RGB_COLORS, &pixels_, nullptr, 0);
        if (dc_ && bitmap_) previous_ = SelectObject(dc_, bitmap_);
    }
    ~Renderer() {
        if (previous_) SelectObject(dc_, previous_);
        if (bitmap_) DeleteObject(bitmap_);
        if (dc_) DeleteDC(dc_);
    }
    bool valid() const { return dc_ && bitmap_ && pixels_; }
    void box(int x, int y, int w, int h, COLORREF color) {
        if (w <= 0 || h <= 0) return;
        SetDCBrushColor(dc_, color);
        RECT r{x,y,x+w,y+h};
        FillRect(dc_, &r, static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
    }
    void line(int x1,int y1,int x2,int y2,COLORREF color) {
        SelectObject(dc_, GetStockObject(DC_PEN));
        SetDCPenColor(dc_, color);
        MoveToEx(dc_,x1,y1,nullptr); LineTo(dc_,x2,y2);
    }
    void bar(const scene::Point* vertices, int x, int y) {
        if(palette_->material!=themes::Material::Segments) { materialBar(vertices,x,y); return; }
        POINT polygon[6];
        for(int i=0;i<6;++i) polygon[i]={vertices[i].x+x,vertices[i].y+y};
        SelectObject(dc_, GetStockObject(DC_PEN));
        SelectObject(dc_, GetStockObject(DC_BRUSH));
        SetDCBrushColor(dc_, palette_->segment); SetDCPenColor(dc_, palette_->edge);
        Polygon(dc_,polygon,6);
    }
    void materialBar(const scene::Point* v,int x,int y) {
        int axis=0, longest=0;
        for(int i=0;i<3;++i) {
            int dx=v[i+3].x-v[i].x,dy=v[i+3].y-v[i].y;
            int length=dx*dx+dy*dy;
            if(length>longest) { longest=length; axis=i; }
        }
        float length=sqrtf(float(longest));
        if(length<1) return;
        float ux=(v[axis+3].x-v[axis].x)/length,uy=(v[axis+3].y-v[axis].y)/length;
        float cx=x+(v[axis].x+v[axis+3].x)*.5f,cy=y+(v[axis].y+v[axis+3].y)*.5f;
        auto point=[&](float along,float across) { return POINT{LONG(roundf(cx+ux*along-uy*across)),LONG(roundf(cy+uy*along+ux*across))}; };
        auto stroke=[&](float a,float b,float c,float d,COLORREF color) { auto p=point(a,b),q=point(c,d); line(p.x,p.y,q.x,q.y,color); };
        auto oval=[&](float along,float across,int radius,COLORREF fill) {
            auto p=point(along,across); SelectObject(dc_,GetStockObject(DC_PEN)); SelectObject(dc_,GetStockObject(DC_BRUSH));
            SetDCPenColor(dc_,palette_->outline); SetDCBrushColor(dc_,fill);
            Ellipse(dc_,p.x-radius,p.y-radius,p.x+radius+1,p.y+radius+1);
        };
        float half=length*.5f;
        if(palette_->material==themes::Material::Pebbles) {
            for(int i=0;i<5;++i) {
                float a=-half+4+i*(length-8)/4;
                oval(a,i%2?1.0f:-1.0f,i%2?4:5,palette_->segment);
                auto p=point(a-1,-2); box(p.x,p.y,2,1,palette_->edge);
            }
            return;
        }
        POINT body[]={point(-half,0),point(-half+3,-3),point(-5,-4),point(half-3,-3),
            point(half,0),point(half-3,3),point(4,4),point(-half+3,3)};
        SelectObject(dc_,GetStockObject(DC_PEN)); SelectObject(dc_,GetStockObject(DC_BRUSH));
        SetDCBrushColor(dc_,palette_->segment); SetDCPenColor(dc_,palette_->outline); Polygon(dc_,body,8);
        if(palette_->material==themes::Material::Bamboo) {
            stroke(-half+3,-1,half-3,-1,palette_->trim);
            for(float a : {-half*.55f,half*.35f}) { stroke(a,-4,a,4,palette_->edge); stroke(a+1,-4,a+1,4,palette_->edge); }
            stroke(half*.4f,0,half*.65f,-7,palette_->edge);
        } else {
            stroke(-half+3,-1,-4,-2,palette_->trim); stroke(-1,2,half-4,1,palette_->trim);
            for(float a : {-half*.5f,half*.35f}) {
                stroke(a,0,a+4,-8,palette_->segment); stroke(a+4,-8,a+8,-11,palette_->segment);
                oval(a+7,-9,2,palette_->edge);
            }
        }
    }
    void digits(scene::Face face, bool dots) {
        for(int d=0;d<4;++d) for(int i=0;i<7;++i)
            if(face.digits[d] & (1<<i)) bar(scene::crewBars[i],scene::origins[d],65);
        if(dots) for(int y : {100,130}) {
            SelectObject(dc_, GetStockObject(DC_PEN));
            SelectObject(dc_, GetStockObject(DC_BRUSH));
            SetDCBrushColor(dc_,palette_->segment); SetDCPenColor(dc_,palette_->edge);
            Ellipse(dc_,156,y-4,165,y+5);
        }
    }
    void ladder(const crew::Job& job, const crew::Pose& p) {
        if(p.ladder>=p.ground) return;
        for(int side : {-7,7}) box(job.base+side,p.ladder,2,p.ground-p.ladder,palette_->ladder);
        for(int y=p.ground-5;y>=p.ladder;y-=9) box(job.base-5,y,12,2,palette_->ladder);
    }
    void worker(const crew::Pose& p) {
        int x=p.x,y=p.feet;
        if(x < -14 || x > 334) return;
        for(int s : {-1,1}) {
            int f=y-(p.step*s>0?3:0);
            int leg=x+s*3+(y==p.ground?s*p.step:0);
            box(leg-2,y-9,4,f-y+9,palette_->clothing);
            box(leg-2+(p.direction<0?-1:0),f-2,5,3,palette_->outline);
            box(leg-2,f-2,4,1,palette_->segment);
        }
        y-=p.step==1;
        box(x-6,y-17,12,11,palette_->outline); box(x-5,y-17,10,9,palette_->vest);
        for(int s : {-3,2}) box(x+s,y-16,2,8,palette_->helmet);
        box(x-5,y-12,10,2,palette_->segment); box(x-5,y-24,10,7,palette_->outline);
        box(x-4+p.direction,y-23,8,5,RGB(255,194,123));
        box(x+2*p.direction-1,y-23,2,3,palette_->outline);
        box(x-5,y-27,10,4,palette_->helmet); box(x-3,y-29,6,3,palette_->helmet);
        box(x-1,y-28,2,3,palette_->trim);
        box(x-6+p.direction,y-25,12,2,palette_->vest);
        for(int s : {-1,1}) {
            int hand=p.carrying?y-17:(y<p.ground?y-16+s*p.step*4:y-12+s*p.step);
            int end=x+7*s;
            if(s*p.reach>0) { end+=p.reach; hand=y-19; }
            for(int k=0;k<3;++k) line(x+4*s,y-16+k,end,hand+k,palette_->clothing);
            box(end-1,hand,3,3,palette_->segment);
        }
    }
    void cargo(const crew::Pose& p) {
        if(!p.carrying) return;
        float c=cosf(p.angle),s=sinf(p.angle);
        scene::Point vertices[6];
        const scene::Point shape[]={{-16,-5},{16,-5},{21,0},{16,4},{-16,4},{-21,0}};
        for(int i=0;i<6;++i) vertices[i]={p.load.x+int(roundf(c*shape[i].x-s*shape[i].y)),
            p.load.y+int(roundf(s*shape[i].x+c*shape[i].y))};
        bar(vertices,0,0);
    }
    void render(scene::Face face,bool dots,const crew::Plan* plan=nullptr,int time=0) {
        box(0,0,320,240,transparent); digits(face,dots);
        // The floor gives the tiny crew a visual anchor on arbitrary wallpapers.
        box(8,225,304,1,palette_->ladder);
        if(!plan) return;
        crew::Pose actors[28];
        for(int i=0;i<plan->count;++i) { actors[i]=crew::pose(*plan,i,time); ladder(plan->jobs[i],actors[i]); }
        for(int lane=2;lane>=0;--lane) for(int i=0;i<plan->count;++i)
            if(plan->jobs[i].lane==lane) { cargo(actors[i]); worker(actors[i]); }
    }
    void paint(HDC target,int width,int height) {
        SetStretchBltMode(target,COLORONCOLOR);
        StretchBlt(target,0,0,width,height,dc_,0,40,320,192,SRCCOPY);
    }
    bool save(const wchar_t* path) {
        GdiFlush();
        BITMAPFILEHEADER file{}; file.bfType=0x4d42;
        file.bfOffBits=sizeof(file)+sizeof(BITMAPINFOHEADER);
        file.bfSize=file.bfOffBits+320*240*4;
        BITMAPINFOHEADER info{}; info.biSize=sizeof(info); info.biWidth=320;
        info.biHeight=-240; info.biPlanes=1; info.biBitCount=32;
        HANDLE out=CreateFileW(path,GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(out==INVALID_HANDLE_VALUE) return false;
        DWORD written;
        bool ok=WriteFile(out,&file,sizeof(file),&written,nullptr) &&
            WriteFile(out,&info,sizeof(info),&written,nullptr) &&
            WriteFile(out,pixels_,320*240*4,&written,nullptr);
        CloseHandle(out); return ok;
    }
};
