#pragma once
#include "base.hpp"
// Windows.Media.Control (1809+). Arayüzlerin imzaları Windows SDK winrt/windows.media.control.h
// sırasındadır. Şarkı başlığı, uygulama adı veya özel içerik okunmaz.
namespace tini::transport {
struct Info: IInspectable {
    virtual HRESULT STDMETHODCALLTYPE Id(UINT*)=0;
    virtual HRESULT STDMETHODCALLTYPE Status(INT*)=0;
    virtual HRESULT STDMETHODCALLTYPE ErrorCode(HRESULT*)=0;
    virtual HRESULT STDMETHODCALLTYPE Cancel()=0;
};
template<class T> struct Operation: IInspectable {
    virtual HRESULT STDMETHODCALLTYPE PutCompleted(IUnknown*)=0;
    virtual HRESULT STDMETHODCALLTYPE GetCompleted(IUnknown**)=0;
    virtual HRESULT STDMETHODCALLTYPE GetResults(T*)=0;
};
using Action=Operation<unsigned char>;
struct Playback: IInspectable {
    virtual HRESULT STDMETHODCALLTYPE Controls(IInspectable**)=0;
    virtual HRESULT STDMETHODCALLTYPE PlaybackStatus(INT*)=0;
};
struct Timeline: IInspectable {
    virtual HRESULT STDMETHODCALLTYPE Start(INT64*)=0;
    virtual HRESULT STDMETHODCALLTYPE End(INT64*)=0;
    virtual HRESULT STDMETHODCALLTYPE MinSeek(INT64*)=0;
    virtual HRESULT STDMETHODCALLTYPE MaxSeek(INT64*)=0;
    virtual HRESULT STDMETHODCALLTYPE Position(INT64*)=0;
};
struct Session: IInspectable {
    virtual HRESULT STDMETHODCALLTYPE App(HSTRING*)=0;
    virtual HRESULT STDMETHODCALLTYPE Properties(IInspectable**)=0;
    virtual HRESULT STDMETHODCALLTYPE GetTimeline(Timeline**)=0;
    virtual HRESULT STDMETHODCALLTYPE GetPlayback(Playback**)=0;
    virtual HRESULT STDMETHODCALLTYPE Play(Action**)=0;
    virtual HRESULT STDMETHODCALLTYPE Pause(Action**)=0;
    virtual HRESULT STDMETHODCALLTYPE Stop(Action**)=0;
    virtual HRESULT STDMETHODCALLTYPE Record(Action**)=0;
    virtual HRESULT STDMETHODCALLTYPE Forward(Action**)=0;
    virtual HRESULT STDMETHODCALLTYPE Rewind(Action**)=0;
    virtual HRESULT STDMETHODCALLTYPE SkipNext(Action**)=0;
    virtual HRESULT STDMETHODCALLTYPE SkipPrev(Action**)=0;
    virtual HRESULT STDMETHODCALLTYPE ChannelUp(Action**)=0;
    virtual HRESULT STDMETHODCALLTYPE ChannelDown(Action**)=0;
    virtual HRESULT STDMETHODCALLTYPE Toggle(Action**)=0;
    virtual HRESULT STDMETHODCALLTYPE Repeat(INT,Action**)=0;
    virtual HRESULT STDMETHODCALLTYPE Speed(double,Action**)=0;
    virtual HRESULT STDMETHODCALLTYPE Shuffle(unsigned char,Action**)=0;
    virtual HRESULT STDMETHODCALLTYPE Position(INT64,Action**)=0;
};
struct Manager: IInspectable {virtual HRESULT STDMETHODCALLTYPE Current(Session**)=0;};
struct Factory: IInspectable {virtual HRESULT STDMETHODCALLTYPE Request(Operation<Manager*>**)=0;};
constexpr GUID statics{0x2050c4ee,0x11a0,0x57de,{0xae,0xd7,0xc9,0x7c,0x70,0x33,0x82,0x45}};
constexpr GUID infoId{0x00000036,0,0,{0xc0,0,0,0,0,0,0,0x46}};
// Dönüş: -1 zaman aşımı (uygulama komutu almış olabilir), 0 desteklenmiyor, 1 tamam.
template<class T> int wait(Operation<T>* op,T* out,const std::atomic<bool>& ending){
    Ptr<Info> info;if(!op||FAILED(op->QueryInterface(infoId,info.pp()))||!info)return 0;
    u64 limit=now()+1150;
    for(;;){INT status=0;if(FAILED(info->Status(&status)))return 0;
        if(status==1)return SUCCEEDED(op->GetResults(out))?1:0;
        if(status>=2)return 0;
        if(ending||now()>=limit){info->Cancel();return -1;}Sleep(12);
    }
}
inline Ptr<Manager> manager(const std::atomic<bool>& ending){
    Ptr<Manager> output;Ptr<Factory> factory;Ptr<Operation<Manager*>> ask;
    const wchar_t name[]=L"Windows.Media.Control.GlobalSystemMediaTransportControlsSessionManager";
    HSTRING value=nullptr;if(FAILED(WindowsCreateString(name,(UINT32)(std::size(name)-1),&value)))return output;
    HRESULT r=RoGetActivationFactory(value,statics,factory.pp());WindowsDeleteString(value);
    if(SUCCEEDED(r)&&factory&&SUCCEEDED(factory->Request(ask.put())))wait(ask.get(),output.put(),ending);
    return output;
}
inline int status(Session* s){
    if(!s)return 0;
    Ptr<Playback> p;INT status=0;
    if(FAILED(s->GetPlayback(p.put()))||!p||FAILED(p->PlaybackStatus(&status)))return 0;
    return status==4?1:(status==3||status==5?2:0);
}
inline bool standard(int command){
    // Sabit medya tuşları dışında hiçbir tuş kodu, metin veya yol kabul edilmez.
    WORD key=0;
    switch(command){
        case Toggle:case Play:case Pause:key=VK_MEDIA_PLAY_PAUSE;break;
        case Next:key=VK_MEDIA_NEXT_TRACK;break;
        case Previous:key=VK_MEDIA_PREV_TRACK;break;
        case StopSong:key=VK_MEDIA_STOP;break;
        default:return false;
    }
    INPUT in[2]{};
    for(int i=0;i<2;i++){
        in[i].type=INPUT_KEYBOARD;in[i].ki.wVk=key;
        in[i].ki.wScan=(WORD)MapVirtualKeyW(key,MAPVK_VK_TO_VSC);in[i].ki.dwFlags=KEYEVENTF_EXTENDEDKEY|(i?KEYEVENTF_KEYUP:0);
    }
    UINT sent=SendInput(2,in,sizeof(INPUT));if(sent==1)SendInput(1,in+1,sizeof(INPUT));return sent==2;
}
inline bool perform(Session* s,int key,const std::atomic<bool>& ending){
    if(ending)return false;
    if(s){
        Ptr<Action> act;HRESULT r=E_NOTIMPL;
        switch(key){
            case Toggle:r=s->Toggle(act.put());break;
            case Play:if(status(s)==1)return true;r=s->Play(act.put());break;
            case Pause:if(status(s)==2)return true;r=s->Pause(act.put());break;
            case Next:r=s->SkipNext(act.put());break;
            case Previous:r=s->SkipPrev(act.put());break;
            case StopSong:r=s->Stop(act.put());break;
            case Forward:case Rewind:{
                Ptr<Timeline> tl;INT64 pos=0,lo=0,hi=0;
                if(SUCCEEDED(s->GetTimeline(tl.put()))&&tl&&SUCCEEDED(tl->Position(&pos))&&SUCCEEDED(tl->MinSeek(&lo))&&
                   SUCCEEDED(tl->MaxSeek(&hi))&&hi>lo&&pos>=0&&pos<INT64_MAX-100000000){
                    pos=std::clamp(pos+INT64(key==Forward?100000000:-100000000),lo,hi);
                    r=s->Position(pos,act.put());
                }else r=key==Forward?s->Forward(act.put()):s->Rewind(act.put());
                break;
            }
            default:return false;
        }
        if(SUCCEEDED(r)&&act){unsigned char yes=0;int completed=wait(act.get(),&yes,ending);
            if(completed<0)return false;
            if(completed==1&&yes)return true;
        }
    }
    return !ending&&standard(key);
}
} // namespace tini::transport
namespace tini {
// Medya oturumunu ayrı iş parçacığında kullan: yavaş bir video oynatıcısı
// WASAPI yakalamasını, ağdaki doğrulamayı veya sessizlik korumasını durduramaz.
class Remote {
    std::mutex mutex;std::condition_variable cv;std::deque<Message> pending,results;
    std::atomic<bool> end{false};Model& model;std::thread worker;
    void run(){
        HRESULT init=RoInitialize(RO_INIT_MULTITHREADED);
        try{
            Ptr<transport::Manager> manager;
            if(SUCCEEDED(init)&&buildNumber()>=17763)manager=transport::manager(end);
            while(!end){
                Message task;
                {
                    std::unique_lock<std::mutex> lock(mutex);
                    cv.wait_for(lock,std::chrono::milliseconds(475),[&]{return end||!pending.empty();});
                    if(end)break;
                    if(!pending.empty()){task=pending.front();pending.pop_front();}
                }
                if(!model.allowKeys){state=0;continue;}
                Ptr<transport::Session> session;
                if(manager)manager->Current(session.put());
                if(task.kind && !end && !model.stop && task.epoch==model.epoch){
                    bool ok=transport::perform(session.get(),task.x,end);
                    std::lock_guard<std::mutex> lock(mutex);if(results.size()<24)results.push_back({Result,task.epoch,task.x,ok?1:-1});
                }
                state=transport::status(session.get());
            }
        }catch(...){}
        if(SUCCEEDED(init))RoUninitialize();
    }
public:
    std::atomic<int> state{0};
    explicit Remote(Model& m):model(m){}
    void start(){worker=std::thread([this]{run();});}
    bool add(const Message& m){
        if(m.x<Toggle||m.x>Rewind||m.x==Volume||m.y!=0)return false;
        std::lock_guard<std::mutex> lock(mutex);if(pending.size()>=12)return false;
        pending.push_back(m);cv.notify_one();return true;
    }
    bool poll(Message& r){std::lock_guard<std::mutex> lock(mutex);if(results.empty())return false;r=results.front();results.pop_front();return true;}
    void finish(){end=true;cv.notify_all();if(worker.joinable())worker.join();}
    ~Remote(){finish();}
};
} // namespace tini
