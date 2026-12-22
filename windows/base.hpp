#pragma once
#ifndef UNICODE
#define UNICODE
#define _UNICODE
#endif
#define TINI_VERSION_W L"1.0.0"
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0a00
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <shellapi.h>
#include <windowsx.h>
#include <objbase.h>
#include <objidl.h>
#include <bcrypt.h>
#include <iphlpapi.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <endpointvolume.h>
#include <avrt.h>
#include <mmsystem.h>
#include <roapi.h>
#include <winstring.h>
#include <inspectable.h>
#include <memory>
#include <vector>
#include <deque>
#include <array>
#include <string>
#include <utility>
#include <cmath>
#include <algorithm>
#include <cstdint>
#include <limits>
#include <cstring>
#include <cwctype>
#include <mutex>
#include <thread>
#include <atomic>
#include <condition_variable>
#include <chrono>
#include <stdexcept>
#include <cstdio>
namespace tini {
using std::wstring; using std::string;using std::vector;using std::array;
using Bytes=vector<BYTE>;using u32=std::uint32_t;using u64=std::uint64_t;
inline u64 now(){return GetTickCount64();}
inline u64 micros(){static const auto f=[](){LARGE_INTEGER n;QueryPerformanceFrequency(&n);return n.QuadPart;}();
    LARGE_INTEGER n;QueryPerformanceCounter(&n);return (u64)(n.QuadPart/f)*1000000+(n.QuadPart%f)*1000000/f;}
constexpr int kRate=48000,kFrames=480,kPcm=1920,kPort=45172;
constexpr double pi=3.14159265358979323846;
enum Kind:int {Offer=1,Ack=2,Media=3,Bye=4,Ping=5,Status=11,Renew=12,Result=13};
enum Cause:int {Initial=0,Noise=1,Buffer=2,Lost=3,Manual=4,CaptureReset=5};
enum MediaKey:int {Toggle=1,Play=2,Pause=3,Next=4,Previous=5,StopSong=6,Volume=7,Forward=8,Rewind=9};
struct Error{wstring what;};
struct Cancelled{};
struct NetError:Error{NetError(const wchar_t* text=L"Bağlantı kesildi. USB kablosunu ve Tını’yı kontrol et."):Error{text}{}};
struct CaptureError{};
inline void ensure(bool ok,const wchar_t* text){if(!ok)throw Error{text};}
inline void must(HRESULT hr,const wchar_t* message){if(FAILED(hr))throw Error{message};}
template<class T> class Ptr {
    T* ptr=nullptr;
public:
    Ptr()=default;explicit Ptr(T* p):ptr(p){}
    Ptr(const Ptr&)=delete; Ptr& operator=(const Ptr&)=delete;
    Ptr(Ptr&& x)noexcept:ptr(std::exchange(x.ptr,nullptr)){}
    Ptr& operator=(Ptr&& x)noexcept{if(this!=&x){reset();ptr=std::exchange(x.ptr,nullptr);}return *this;}
    ~Ptr(){reset();}
    void reset(){if(ptr){T* t=ptr;ptr=nullptr;t->Release();}}
    T* operator->()const{return ptr;} T* get()const{return ptr;}
    explicit operator bool() const{return ptr!=nullptr;}
    T** put(){reset();return &ptr;}
    void** pp(){return reinterpret_cast<void**>(put());}
};
class Handle {
    HANDLE h;
public:
    explicit Handle(HANDLE p=nullptr):h(p){}~Handle(){if(h&&h!=INVALID_HANDLE_VALUE)CloseHandle(h);}
    Handle(const Handle&)=delete;Handle& operator=(const Handle&)=delete;
    HANDLE get()const{return h;}
};
struct Com {
    Com(){must(CoInitializeEx(nullptr,COINIT_MULTITHREADED),L"Windows ses bileşenleri başlatılamadı.");}
    ~Com(){CoUninitialize();}
};
struct Winsock{WSADATA d{};Winsock(){ensure(!WSAStartup(MAKEWORD(2,2),&d),L"Windows ağ hizmeti başlatılamadı.");}~Winsock(){WSACleanup();}};
struct Timing {
    bool precise{};HANDLE mm{};
    Timing(){precise=timeBeginPeriod(1)==TIMERR_NOERROR;DWORD task=0;mm=AvSetMmThreadCharacteristicsW(L"Audio",&task);SetThreadExecutionState(ES_CONTINUOUS|ES_SYSTEM_REQUIRED);}
    ~Timing(){if(mm)AvRevertMmThreadCharacteristics(mm);if(precise)timeEndPeriod(1);SetThreadExecutionState(ES_CONTINUOUS);}
};
inline void put32(BYTE* d,u32 n){for(int i=3;i>=0;i--){d[i]=BYTE(n);n>>=8;}}
inline u32 get32(const BYTE* d){return (u32(d[0])<<24)|(u32(d[1])<<16)|(u32(d[2])<<8)|u32(d[3]);}
inline const wchar_t* keyName(int v){
    switch(v){case Toggle:return L"Oynat / Duraklat";case Play:return L"Oynat";case Pause:return L"Duraklat";
        case Next:return L"Sonraki parça";case Previous:return L"Önceki parça";case StopSong:return L"Oynatmayı durdur";
        case Forward:return L"İleri sar";case Rewind:return L"Geri sar";case Volume:return L"Windows sesi";default:return L"";}
}
struct Message {int kind=0,epoch=0,x=0,y=0;};
enum class State {Idle,Pairing,Preparing,Live,Repair,Stopping};
struct Model {
    std::atomic<State> stage{State::Idle};std::atomic<bool> stop{false},test{false},reset{false},allowKeys{true};
    std::atomic<int> cause{0},level{0},rebuilds{0},volume{-1},epoch{0};
    std::atomic<u64> since{0},lastSound{0};
    std::mutex lock;wstring message;u64 expires=0;bool bad=false;
    void note(wstring msg,bool error=false,int ms=3900){std::lock_guard<std::mutex> guard(lock);message=std::move(msg);bad=error;expires=now()+ms;}
    wstring text(bool& error){std::lock_guard<std::mutex> guard(lock);if(expires<now())return L"";error=bad;return message;}
    void begin(){stop=false;reset=false;test=false;cause=0;level=0;rebuilds=0;epoch=0;since=0;lastSound=0;volume=-1;note(L"");stage=State::Pairing;}
    void check()const{if(stop)throw Cancelled{};}
};
} // namespace tini
