#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <string>
#include <cstring>
int main(int argc,char** argv){
 auto w=FindWindowW(L"Tini_USB_Sender_100",nullptr);if(!w)return 2;
 for(int j=1;j<argc;j++){
  std::string s=argv[j];
  if(s=="paste"||s=="invalid"){
    const wchar_t* digits=s=="paste"?L"012 345":L"01 23 45 67";
    int n=(wcslen(digits)+1)*2;HANDLE h=GlobalAlloc(GMEM_MOVEABLE,n);void* p=GlobalLock(h);std::memcpy(p,digits,n);GlobalUnlock(h);
    if(!OpenClipboard(nullptr))return 3;
    EmptyClipboard();if(!SetClipboardData(CF_UNICODETEXT,h))return 4;
    CloseClipboard();SendMessageW(w,WM_PASTE,0,0);
  }else if(s=="enter")SendMessageW(w,WM_KEYDOWN,VK_RETURN,1);
  else if(s=="reset")SendMessageW(w,WM_KEYDOWN,VK_ESCAPE,1);
  else if(s=="help")SendMessageW(w,WM_KEYDOWN,VK_F1,1);
  else if(s=="close")PostMessageW(w,WM_CLOSE,0,0);
  else if(s=="mini")ShowWindow(w,SW_MINIMIZE);
  else if(s=="open"){ShowWindow(w,SW_RESTORE);SetForegroundWindow(w);}
  else if(s=="active")SetForegroundWindow(w);
  else if(s=="back")SendMessageW(w,WM_KEYDOWN,VK_BACK,1);
  else if(s=="left")SendMessageW(w,WM_KEYDOWN,VK_LEFT,1);
  else if(s=="tab")SendMessageW(w,WM_KEYDOWN,VK_TAB,1);
  else if(s=="banner"){HWND t=FindWindowW(L"Tini_Status_100",nullptr);if(!t)return 7;RECT r{};GetWindowRect(t,&r);printf("%ld %ld %ld %ld\n",r.left,r.top,r.right,r.bottom);}
  else if(s.find(',')!=std::string::npos){int x=0,y=0;sscanf(s.c_str(),"%d,%d",&x,&y);auto pos=MAKELPARAM(x,y);SendMessageW(w,WM_LBUTTONDOWN,MK_LBUTTON,pos);Sleep(38);SendMessageW(w,WM_LBUTTONUP,0,pos);}
  else for(const char c:s){if(c>='0'&&c<='9')SendMessageW(w,WM_CHAR,c,0);else return 5;}
 }
 return 0;
}
