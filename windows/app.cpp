#include "banner.hpp"
namespace tini {
static constexpr wchar_t className[]=L"Tini_USB_Sender_100";
class Window:public Screen {
    static constexpr UINT trayMsg=WM_APP+1;
    HWND hwnd=nullptr;float scale=1;Banner banner;bool inTray=false;
    HBITMAP off=nullptr;HDC memory=nullptr;HGDIOBJ original=nullptr;int bw=0,bh=0;
    void clear(){if(memory){SelectObject(memory,original);DeleteObject(off);DeleteDC(memory);memory=nullptr;}}
    void repaint(){InvalidateRect(hwnd,nullptr,FALSE);}
    int unscale(int x)const{return (int)std::lround(x/scale);}
    int px(float x)const{return int(std::lround(x*scale));}
    void draw(){
        PAINTSTRUCT ps;HDC output=BeginPaint(hwnd,&ps);RECT rc{};GetClientRect(hwnd,&rc);
        int w=rc.right,h=rc.bottom;
        if(w>0&&h>0){
            int factor=w<970?2:1;
            if(bw!=w*factor||bh!=h*factor||!memory){
                clear();bw=w*factor;bh=h*factor;memory=CreateCompatibleDC(output);
                off=CreateCompatibleBitmap(output,bw,bh);original=SelectObject(memory,off);
            }
            {
                gd::Graphics graphics(memory);graphics.SetPageUnit(gd::UnitPixel);
                graphics.ScaleTransform(bw/(float)width,bh/(float)height);
                graphics.SetSmoothingMode(gd::SmoothingModeAntiAlias);graphics.SetTextRenderingHint(gd::TextRenderingHintAntiAliasGridFit);
                Canvas canvas(graphics,font);paint(canvas);
            }
            SetStretchBltMode(output,HALFTONE);SetBrushOrgEx(output,0,0,nullptr);
            StretchBlt(output,0,0,w,h,memory,0,0,bw,bh,SRCCOPY);
        }
        EndPaint(hwnd,&ps);lastDraw=now();
    }
    void detect(){checkedAt=now();links=usbLinks();connected=!links.empty();}
    void timer(){
        State s=m.stage;
        banner.sync(hwnd,s==State::Repair && !closing);
        if(s!=prev){if(s==State::Repair)help=false;if(!help)tab=s==State::Idle?Code:0;prev=s;repaint();}
        if(s==State::Idle){
            if(worker.joinable()){worker.join();cursor=0;pin.clear();selectAll=false;}
            if(closing){DestroyWindow(hwnd);return;}
            if(now()-checkedAt>=1200){detect();repaint();}
        }else if(!help&&now()-lastDraw>65&&!IsIconic(hwnd)&&IsWindowVisible(hwnd))repaint();
    }
    void quit(){closing=true;m.stop=true;if(m.stage==State::Idle)DestroyWindow(hwnd);else{help=false;repaint();}}
    void tray(bool add){
        NOTIFYICONDATAW nid{};nid.cbSize=sizeof nid;nid.hWnd=hwnd;nid.uID=1;
        if(add){
            nid.uFlags=NIF_MESSAGE|NIF_ICON|NIF_TIP;
            nid.uCallbackMessage=trayMsg;
            nid.hIcon=LoadIconW(GetModuleHandleW(nullptr),MAKEINTRESOURCE(101));
            lstrcpynW(nid.szTip,L"Tını · USB ses aktarımı",ARRAYSIZE(nid.szTip));
            inTray=Shell_NotifyIconW(NIM_ADD,&nid)!=FALSE;
        }else if(inTray){Shell_NotifyIconW(NIM_DELETE,&nid);inTray=false;}
    }
    void toTray(){
        if(inTray||!IsWindowVisible(hwnd))return;
        tray(true);
        if(inTray)ShowWindow(hwnd,SW_HIDE); // Simge eklenemediyse pencere açık kalır.
    }
    void restore(){ShowWindow(hwnd,SW_SHOW);ShowWindow(hwnd,SW_RESTORE);SetForegroundWindow(hwnd);repaint();}
    void trayMenu(){
        POINT p{};GetCursorPos(&p);
        HMENU pop=CreatePopupMenu();if(!pop)return;
        AppendMenuW(pop,MF_STRING,1,L"Tını’yı geri aç");
        AppendMenuW(pop,MF_SEPARATOR,0,nullptr);
        AppendMenuW(pop,MF_STRING,2,L"Çıkış");
        SetForegroundWindow(hwnd);
        UINT chosen=TrackPopupMenu(pop,TPM_RIGHTBUTTON|TPM_RETURNCMD|TPM_NONOTIFY,p.x,p.y,0,hwnd,nullptr);
        DestroyMenu(pop);PostMessageW(hwnd,WM_NULL,0,0);
        if(chosen==1)restore();else if(chosen==2)quit();
    }
    void paste(){
        if(m.stage!=State::Idle||help||!OpenClipboard(hwnd))return;
        string temp;bool valid=false;HANDLE h=GetClipboardData(CF_UNICODETEXT);
        if(h){size_t max=std::min<size_t>(64,GlobalSize(h)/sizeof(wchar_t));auto text=(wchar_t*)GlobalLock(h);
            if(text){for(size_t i=0;i<max;i++){
                wchar_t c=text[i];if(!c){valid=temp.size()==6;break;}
                if(c>=L'0'&&c<=L'9')temp.push_back((char)c);
                else if(c!=L'-'&&c!=L' '&&c!=L'\t'&&c!=L'\n'&&c!=L'\r'&&c!=160)break;
                if(temp.size()>6)break;
            }GlobalUnlock(h);}
        }
        CloseClipboard();tab=Code;selectAll=false;
        if(valid){pin=temp;cursor=(int)pin.size();m.note(L"");}else m.note(L"Yalnızca altı haneli eşleştirme kodunu yapıştır.",true);
        repaint();
    }
    void digit(char c){
        if(m.stage!=State::Idle||help)return;
        if(c<'0'||c>'9')return;
        if(selectAll){selectAll=false;cursor=0;pin.clear();}
        m.note(L"");tab=Code;
        if(cursor<(int)pin.size()){pin[cursor++]=c;}else if(pin.size()<6){pin.push_back(c);cursor=(int)pin.size();}
        repaint();
    }
    void start(){
        if(m.stage!=State::Idle){m.stop=true;return;}
        detect();
        if(!connected){m.note(L"Kabloyu tak ve Android’de USB internet paylaşımını aç.",true,6200);tab=Code;return;}
        if(pin.size()!=6){m.note(L"Android’deki Tını’dan altı haneli kod alıp buraya gir.",true,5400);tab=Code;return;}
        if(worker.joinable())worker.join();
        m.begin();tab=None;
        try{worker=std::thread([this,paths=links,secret=pin]()mutable{
            try{Sender sender(m);sender.run(paths,secret);}
            catch(...){m.note(L"Aktarım başlatılamadı. Yeniden bağlan.",true);m.stage=State::Idle;}
            SecureZeroMemory(secret.data(),secret.size());
        });}catch(...){m.stage=State::Idle;m.note(L"Ses hizmeti başlatılamadı.",true);}
        SecureZeroMemory(pin.data(),pin.size());pin.clear();cursor=0;
    }
    void click(int z,int x=0){
        switch(z){
            case Close:toTray();return;
            case Minimize:ShowWindow(hwnd,SW_MINIMIZE);return;
            case Help:case About:case Connect:case Done:help=!help;tab=help?Done:m.stage==State::Idle?Code:None;break;
            case Code:selectAll=false;cursor=std::clamp((x-46)/79,0,std::min(5,(int)pin.size()));tab=Code;break;
            case Start:start();break;
            case Test:if(m.stage==State::Live){m.test=true;m.note(L"Test sesi yalnızca Android’de çalıyor.",false,2000);}break;
            case Rebind:if(m.stage==State::Live)m.reset=true;break;
            case Keys:m.allowKeys=!m.allowKeys;m.note(m.allowKeys?L"Kulaklık tuşları etkin.":L"Kulaklık komutları artık PC’ye uygulanmayacak.");break;
        }
        repaint();
    }
    void key(int k){
        if(k==VK_F1){click(Help);return;}
        if(k==VK_ESCAPE){if(help)click(Done);else if(m.stage==State::Idle){pin.clear();selectAll=false;cursor=0;tab=Code;m.note(L"");repaint();}else if(m.stage!=State::Stopping)m.stop=true;return;}
        if(k==VK_TAB){auto ids=enabled();auto it=std::find(ids.begin(),ids.end(),tab);int pos=it==ids.end()?-1:int(it-ids.begin());
            pos=(pos+int(ids.size())+((GetKeyState(VK_SHIFT)&0x8000)?-1:1))%int(ids.size());tab=ids[pos];repaint();return;}
        if(k==VK_RETURN||k==VK_SPACE){if(help)click(tab==None?Done:tab);else if(tab!=None&&tab!=Code)click(tab);else if(k==VK_RETURN&&m.stage==State::Idle)click(Start);return;}
        if(m.stage!=State::Idle||help)return;
        if((GetKeyState(VK_CONTROL)&0x8000)&&k=='V'){paste();return;}
        if((GetKeyState(VK_CONTROL)&0x8000)&&k=='A'){selectAll=true;tab=Code;repaint();return;}
        if(k==VK_INSERT&&(GetKeyState(VK_SHIFT)&0x8000)){paste();return;}
        if(k==VK_BACK||k==VK_DELETE){
            if(selectAll){pin.clear();cursor=0;}
            else if(k==VK_BACK&&cursor>0)pin.erase(--cursor,1);
            else if(k==VK_DELETE&&cursor<(int)pin.size())pin.erase(cursor,1);
            tab=Code;selectAll=false;m.note(L"");
        }
        if(k==VK_LEFT||k==VK_RIGHT||k==VK_HOME||k==VK_END){tab=Code;selectAll=false;cursor=std::clamp(k==VK_HOME?0:k==VK_END?6:cursor+(k==VK_RIGHT?1:-1),0,(int)pin.size());}
        repaint();
    }
    void sizing(UINT dpi,HMONITOR mon,int x=0,int y=0,bool center=false){
        MONITORINFO info{};info.cbSize=sizeof info;GetMonitorInfoW(mon,&info);auto wa=info.rcWork;
        scale=std::max(.62f,std::min({dpi/96.f,(wa.bottom-wa.top-16.f)/height,(wa.right-wa.left-16.f)/width}));
        int w=px(width),h=px(height);
        if(center){x=(wa.left+wa.right-w)/2;y=(wa.top+wa.bottom-h)/2;}
        SetWindowPos(hwnd,nullptr,x,y,w,h,SWP_NOZORDER|SWP_NOACTIVATE);
    }
    LRESULT process(UINT message,WPARAM wp,LPARAM lp){
        static const UINT taskbarCreated=RegisterWindowMessageW(L"TaskbarCreated");
        if(message==taskbarCreated){if(inTray){inTray=false;tray(true);}return 0;}
        int x=unscale(GET_X_LPARAM(lp)),y=unscale(GET_Y_LPARAM(lp));
        switch(message){
            case WM_CREATE:{
                gd::FontFamily f(L"Segoe UI");if(!f.IsAvailable())font=L"DejaVu Sans";
                int corner=2;DwmSetWindowAttribute(hwnd,33,&corner,sizeof corner);detect();SetTimer(hwnd,1,78,nullptr);return 0;
            }
            case WM_PAINT:draw();return 0;
            case WM_ERASEBKGND:return 1;
            case WM_TIMER:timer();return 0;
            case WM_DPICHANGED:{auto r=(RECT*)lp;sizing(HIWORD(wp),MonitorFromRect(r,MONITOR_DEFAULTTONEAREST),r->left,r->top);repaint();return 0;}
            case WM_KEYDOWN:if(!(lp&(1LL<<30))||wp==VK_LEFT||wp==VK_RIGHT||wp==VK_BACK||wp==VK_DELETE)key((int)wp);return 0;
            case WM_CHAR:if(wp>=L'0'&&wp<=L'9')digit((char)wp);return 0;
            case WM_PASTE:paste();return 0;
            case WM_LBUTTONDOWN:{
                int z=hit(x,y);if(z==None&&y<70){ReleaseCapture();SendMessageW(hwnd,WM_NCLBUTTONDOWN,HTCAPTION,lp);return 0;}
                down=z;if(z!=None){SetCapture(hwnd);repaint();}return 0;
            }
            case WM_LBUTTONUP:{int z=hit(x,y),was=down;down=None;ReleaseCapture();if(z!=None&&was==z)click(z,x);return 0;}
            case WM_CAPTURECHANGED:down=None;repaint();return 0;
            case WM_MOUSEMOVE:{int z=hit(x,y);if(z!=hover){hover=z;repaint();}
                TRACKMOUSEEVENT tme{sizeof tme,TME_LEAVE,hwnd,0};TrackMouseEvent(&tme);
                SetCursor(LoadCursor(nullptr,z==Code?IDC_IBEAM:z?IDC_HAND:IDC_ARROW));return 0;}
            case WM_MOUSELEAVE:hover=None;repaint();return 0;
            case WM_QUERYENDSESSION:m.stop=true;return TRUE;
            case WM_ENDSESSION:if(wp){m.stop=true;if(worker.joinable())worker.join();}return 0;
            case WM_SHOWWINDOW:if(wp)tray(false);return 0;
            case trayMsg:
                if(lp==WM_LBUTTONUP||lp==WM_LBUTTONDBLCLK)restore();
                else if(lp==WM_RBUTTONUP)trayMenu();
                return 0;
            case WM_CLOSE:if(inTray)quit();else toTray();return 0;
            case WM_DESTROY:tray(false);banner.hide();KillTimer(hwnd,1);m.stop=true;if(worker.joinable())worker.join();clear();PostQuitMessage(0);return 0;
        }
        return DefWindowProcW(hwnd,message,wp,lp);
    }
    static LRESULT CALLBACK procedure(HWND h,UINT m,WPARAM w,LPARAM l){
        auto app=(Window*)GetWindowLongPtrW(h,GWLP_USERDATA);
        if(m==WM_NCCREATE){app=(Window*)((CREATESTRUCTW*)l)->lpCreateParams;app->hwnd=h;SetWindowLongPtrW(h,GWLP_USERDATA,(LONG_PTR)app);}
        if(!app)return DefWindowProcW(h,m,w,l);
        return app->process(m,w,l);
    }
public:
    int show(HINSTANCE instance,int show){
        WNDCLASSEXW cls{};cls.cbSize=sizeof cls;cls.lpfnWndProc=procedure;cls.hInstance=instance;cls.lpszClassName=className;
        cls.hCursor=LoadCursor(nullptr,IDC_ARROW);cls.hIcon=LoadIconW(instance,MAKEINTRESOURCE(101));cls.hIconSm=(HICON)LoadImageW(instance,MAKEINTRESOURCE(101),IMAGE_ICON,16,16,LR_DEFAULTCOLOR);
        ensure(RegisterClassExW(&cls)!=0,L"Pencere açılamadı.");
        auto w=CreateWindowExW(WS_EX_APPWINDOW,className,L"Tını · USB ses aktarımı",WS_POPUP|WS_SYSMENU|WS_MINIMIZEBOX,
                CW_USEDEFAULT,CW_USEDEFAULT,width,height,nullptr,nullptr,instance,this);
        ensure(!!w,L"Uygulama açılamadı.");
        HDC d=GetDC(w);UINT dpi=GetDeviceCaps(d,LOGPIXELSX);ReleaseDC(w,d);
        auto p=GetProcAddress(GetModuleHandleW(L"user32.dll"),"GetDpiForWindow");UINT(WINAPI* dpiFor)(HWND)=nullptr;std::memcpy(&dpiFor,&p,sizeof p);if(dpiFor)dpi=dpiFor(w);
        sizing(dpi,MonitorFromWindow(w,MONITOR_DEFAULTTONEAREST),0,0,true);ShowWindow(w,show);UpdateWindow(w);
        MSG msg;while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}return 0;
    }
};
} // namespace tini
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int show){
    using namespace tini;
    Handle gate(CreateMutexW(nullptr,FALSE,L"Local\\Tini_Sender_v1_EE3C0995"));
    if(GetLastError()==ERROR_ALREADY_EXISTS){
        HWND prev=FindWindowW(className,nullptr);
        if(prev){ShowWindow(prev,SW_RESTORE);SetForegroundWindow(prev);}return 0;
    }
    ULONG_PTR cookie=0;gd::GdiplusStartupInput init;
    if(gd::GdiplusStartup(&cookie,&init,nullptr)!=gd::Ok)return 1;
    int code=1;
    try{Winsock tcp;Window app;code=app.show(instance,show);}
    catch(const tini::Error& e){MessageBoxW(nullptr,e.what.c_str(),L"Tını",MB_OK|MB_ICONWARNING);}
    catch(...){MessageBoxW(nullptr,L"Uygulama başlatılamadı.",L"Tını",MB_OK|MB_ICONERROR);}
    gd::GdiplusShutdown(cookie);return code;
}
