#pragma once
#include "base.hpp"
namespace tini {
inline Ptr<IMMDeviceEnumerator> devices(){
    Ptr<IMMDeviceEnumerator> e;
    must(CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_ALL,__uuidof(IMMDeviceEnumerator),e.pp()),L"Windows ses aygıtları açılamadı.");return e;
}
inline wstring idOf(IMMDevice* d){LPWSTR p=nullptr;must(d->GetId(&p),L"Çıkış aygıtı tanınmadı.");wstring id=p?p:L"";CoTaskMemFree(p);return id;}
inline Ptr<IMMDevice> primary(IMMDeviceEnumerator* e){
    Ptr<IMMDevice> d;if(FAILED(e->GetDefaultAudioEndpoint(eRender,eConsole,d.put())))e->GetDefaultAudioEndpoint(eRender,eMultimedia,d.put());return d;
}
class Changes final: public IMMNotificationClient, public IAudioEndpointVolumeCallback {
    std::atomic<ULONG> refs{1};
    HRESULT changed(){topology=true;SetEvent(wake.get());return S_OK;}
public:
    Handle wake{CreateEventW(nullptr,FALSE,FALSE,nullptr)};
    std::atomic<bool> topology{true};
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void** v)override{
        if(!v)return E_POINTER;
        *v=nullptr;
        if(id==IID_IUnknown||id==__uuidof(IMMNotificationClient))*v=static_cast<IMMNotificationClient*>(this);
        else if(id==__uuidof(IAudioEndpointVolumeCallback))*v=static_cast<IAudioEndpointVolumeCallback*>(this);
        else return E_NOINTERFACE;
        AddRef();return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef()override{return ++refs;}
    ULONG STDMETHODCALLTYPE Release()override{ULONG left=--refs;if(!left)delete this;return left;}
    HRESULT STDMETHODCALLTYPE OnDeviceStateChanged(LPCWSTR,DWORD)override{return changed();}
    HRESULT STDMETHODCALLTYPE OnDeviceAdded(LPCWSTR)override{return changed();}
    HRESULT STDMETHODCALLTYPE OnDeviceRemoved(LPCWSTR)override{return changed();}
    HRESULT STDMETHODCALLTYPE OnDefaultDeviceChanged(EDataFlow f,ERole,LPCWSTR)override{return f==eRender?changed():S_OK;}
    HRESULT STDMETHODCALLTYPE OnPropertyValueChanged(LPCWSTR,const PROPERTYKEY)override{return S_OK;}
    HRESULT STDMETHODCALLTYPE OnNotify(PAUDIO_VOLUME_NOTIFICATION_DATA data)override{
        if(data&&!data->bMuted)SetEvent(wake.get());
        return S_OK;
    }
};
// Bir oturum, bir sessizlik koruması. Ses portu değişince korunur.
class Outputs {
    struct Line {
        wstring id;Ptr<IAudioEndpointVolume> v;bool connected=false,seen=false,subscribed=false;
        BOOL wasMuted=FALSE;bool touched=false,levelChanged=false,decibels=false;float oldLevel=0,oldDb=0;int applied=-1;
    };
    Ptr<IMMDeviceEnumerator> all;Ptr<Changes> events;vector<Line> lines;
    bool subscribed=false,closed=false;wstring def;
    void quiet(Line& line){
        BOOL mute=FALSE;
        must(line.v->GetMute(&mute),L"Bir ses çıkışının durumu okunamadı.");
        if(!mute){line.touched=true;must(line.v->SetMute(TRUE,nullptr),L"Windows sessize alınamadı.");}
        if(FAILED(line.v->GetMute(&mute))||!mute)throw Error{L"Bir ses çıkışı sessize alınamadı. Aktarım durduruldu."};
    }
    void unsubscribe(Line& line){if(line.subscribed&&line.v)line.v->UnregisterControlChangeNotify(events.get());line.subscribed=false;}
public:
    explicit Outputs(Changes* ev):all(devices()),events(ev){
        events->AddRef();subscribed=SUCCEEDED(all->RegisterEndpointNotificationCallback(ev));
    }
    ~Outputs(){restore();}
    wstring primaryId()const{return def;}
    void scan(){
        Ptr<IMMDeviceCollection> set;must(all->EnumAudioEndpoints(eRender,DEVICE_STATE_ACTIVE,set.put()),L"Ses aygıtları listelenemedi.");
        UINT count=0;must(set->GetCount(&count),L"Ses çıkışları okunamadı.");ensure(count>0,L"Windows’ta bir ses çıkışı etkinleştir.");
        for(auto& l:lines)l.seen=false;
        for(UINT i=0;i<count;i++){
            Ptr<IMMDevice> d;must(set->Item(i,d.put()),L"Ses aygıtı değişti. Yeniden bağlan.");auto id=idOf(d.get());
            auto it=std::find_if(lines.begin(),lines.end(),[&](const Line& a){return a.id==id;});
            bool fresh=it==lines.end();
            if(fresh){lines.emplace_back();it=lines.end()-1;it->id=id;}
            Line& l=*it;l.seen=true;
            if(!l.connected){
                Ptr<IAudioEndpointVolume> v;must(d->Activate(__uuidof(IAudioEndpointVolume),CLSCTX_ALL,nullptr,v.pp()),L"Ses çıkışı denetlenemiyor.");
                if(fresh)must(v->GetMute(&l.wasMuted),L"Başlangıç ses durumu okunamadı.");
                unsubscribe(l);l.v=std::move(v);l.subscribed=SUCCEEDED(l.v->RegisterControlChangeNotify(events.get()));l.connected=true;
            }
            quiet(l);
        }
        for(auto& l:lines)if(!l.seen&&l.connected){l.connected=false;unsubscribe(l);}
        auto d=primary(all.get());def=d?idOf(d.get()):L"";
    }
    void enforce(){for(auto& l:lines)if(l.connected)quiet(l);}
    int level(){for(auto& l:lines)if(l.connected&&l.id==def){if(l.decibels)return l.applied;float value=0;if(SUCCEEDED(l.v->GetMasterVolumeLevelScalar(&value)))return (int)std::lround(value*100);}
        return -1;}
    int setLevel(int n){
        if(n<0||n>100)return -1;
        for(auto& l:lines)if(l.connected&&l.id==def){
            if(!l.levelChanged&&FAILED(l.v->GetMasterVolumeLevelScalar(&l.oldLevel)))return -1;
            // VK_VOLUME_UP/DOWN/MUTE sistemi kendiliğinden açabilir. Özellikle
            // bu komutları göndermiyoruz; mevcut muted biti korunarak düzey ayarlanır.
            quiet(l);
            auto code=l.decibels?E_NOTIMPL:l.v->SetMasterVolumeLevelScalar(n/100.f,nullptr);
            if(code==E_NOTIMPL && (!l.levelChanged||l.decibels)){
                float low=0,high=0,step=0;
                if(FAILED(l.v->GetVolumeRange(&low,&high,&step)) || low>high ||
                   (!l.decibels && FAILED(l.v->GetMasterVolumeLevel(&l.oldDb))))return -1;
                float db=n==0?low:std::clamp(high+20.f*std::log10(n/100.f),low,high);
                if(FAILED(l.v->SetMasterVolumeLevel(db,nullptr)))return -1;
                l.decibels=true;l.applied=n;
            }else if(FAILED(code))return -1;
            l.levelChanged=true;quiet(l);return level();
        }return -1;
    }
    bool restore()noexcept{
        if(closed)return true;
        closed=true;bool ok=true;
        if(subscribed)all->UnregisterEndpointNotificationCallback(events.get());
        for(auto& l:lines){
            if(!l.v)continue;
            unsubscribe(l);
            if(l.levelChanged){
                auto r=l.decibels?l.v->SetMasterVolumeLevel(l.oldDb,nullptr):l.v->SetMasterVolumeLevelScalar(l.oldLevel,nullptr);
                if(FAILED(r)&&l.connected)ok=false;
            }
            if(FAILED(l.v->SetMute(l.wasMuted,nullptr))&&l.connected)ok=false;
        }return ok;
    }
};
// Bu iş parçacığı WASAPI, ağ veya yeni port açılışlarını beklemez.
class MuteGuard {
    Ptr<Changes> events{new Changes};std::thread th;
    std::atomic<bool> terminate{false},ready{false},failed{false};
    std::atomic<int> pending{-1},answer{-3};wstring fault;
    void run(){
        try{
            Com init;Outputs audio(events.get());u64 next=0;wstring old;
            try{
                while(!terminate){
                    if(events->topology.exchange(false)||now()>=next){
                        audio.scan();next=now()+950;auto current=audio.primaryId();
                        if(old!=current&&ready)defaultChanged=true;
                        old=current;level=audio.level();
                    }else audio.enforce();
                    int v=pending.exchange(-1);if(v>=0){int r=audio.setLevel(v);if(r>=0)level=r;answer=r;}
                    ready=true;WaitForSingleObject(events->wake.get(),75);
                }
            }catch(...){restored=audio.restore();throw;}
            restored=audio.restore();
        }catch(const Error& e){fault=e.what;failed=true;}catch(...){fault=L"Windows ses çıkışları korunamadı.";failed=true;}
    }
public:
    std::atomic<bool> defaultChanged{false},restored{true};std::atomic<int> level{-1};
    void start(Model& model){
        ensure(events->wake.get()!=nullptr,L"Ses denetimi başlatılamadı.");th=std::thread([this]{run();});
        while(!ready){model.check();check();Sleep(3);}check();
    }
    void check(){if(failed)throw Error{fault};}
    void finish(){terminate=true;SetEvent(events->wake.get());if(th.joinable())th.join();}
    void setLevel(int n){pending=n;SetEvent(events->wake.get());}
    int reply(){return answer.exchange(-3);}
    ~MuteGuard(){finish();}
};
} // namespace tini
