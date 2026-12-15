#pragma once
#include "paint.hpp"
namespace tini {
/** Video öndeyken yenileme durumunu odağı veya medya tuşlarını almadan göster. */
class Banner {
    HWND tip=nullptr;
    static constexpr wchar_t cls[]=L"Tini_Status_100";
    static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
        if(m==WM_NCHITTEST)return HTTRANSPARENT;
        if(m==WM_MOUSEACTIVATE)return MA_NOACTIVATE;
        if(m==WM_ERASEBKGND)return 1;
        if(m==WM_PAINT){
            PAINTSTRUCT ps{};HDC dc=BeginPaint(h,&ps);RECT r{};GetClientRect(h,&r);
            {
                gd::Graphics g(dc);g.SetPageUnit(gd::UnitPixel);g.ScaleTransform(r.right/378.f,r.bottom/81.f);
                g.SetSmoothingMode(gd::SmoothingModeAntiAlias);g.SetTextRenderingHint(gd::TextRenderingHintAntiAliasGridFit);
                gd::FontFamily face(L"Segoe UI");Canvas c(g,face.IsAvailable()?L"Segoe UI":L"DejaVu Sans");
                g.Clear(color(ink));c.box(.5f,.5f,377,80,12,ink,0x536947,1);
                c.box(17,22,37,37,12,forest);c.refresh(35,40,0,green,10);
                c.txt(L"Port yenileniyor, lütfen bekleyin!",68,10,296,33,15.2f,paper,true);
                c.txt(L"Tını  ·  Ses otomatik devam edecek.",68,39,298,27,13,leaf);
            }
            EndPaint(h,&ps);return 0;
        }
        return DefWindowProcW(h,m,w,l);
    }
public:
    void sync(HWND parent,bool renewing){
        if(!renewing || (!IsIconic(parent)&&GetForegroundWindow()==parent)){hide();return;}
        if(tip)return;
        auto instance=GetModuleHandleW(nullptr);
        WNDCLASSW wc{};wc.lpfnWndProc=proc;wc.hInstance=instance;wc.lpszClassName=cls;RegisterClassW(&wc);
        MONITORINFO mon{};mon.cbSize=sizeof mon;
        if(!GetMonitorInfoW(MonitorFromWindow(GetForegroundWindow(),MONITOR_DEFAULTTOPRIMARY),&mon))return;
        auto area=mon.rcWork;HDC screen=GetDC(nullptr);float scale=std::max(1.f,GetDeviceCaps(screen,LOGPIXELSX)/96.f);ReleaseDC(nullptr,screen);
        int width=(int)(378*scale),height=(int)(81*scale);
        tip=CreateWindowExW(WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW|WS_EX_TOPMOST|WS_EX_TRANSPARENT,cls,L"Tını",WS_POPUP,
                area.right-width-20,area.bottom-height-20,width,height,nullptr,nullptr,instance,nullptr);
        if(tip){SetWindowRgn(tip,CreateRoundRectRgn(0,0,width+1,height+1,(int)(23*scale),(int)(23*scale)),TRUE);ShowWindow(tip,SW_SHOWNOACTIVATE);}
    }
    void hide(){if(tip){DestroyWindow(tip);tip=nullptr;}}
    ~Banner(){hide();}
};
}
