#pragma once
#include "silence.hpp"
namespace tini {
using Block=array<int16_t,kFrames*2>;
struct Stereo {float l=0,r=0;};
inline int16_t pcm16(float x){if(!std::isfinite(x))return 0;return (int16_t)std::lround(std::clamp(x,-1.f,.99996948242f)*32768.f);}
// Tam sayılı faz. Yakalama paketi sınırlarında yeniden örnekleme sıfırlanmaz.
class Mix {
    bool first=true,floating=false;int channels=2,rate=kRate,stride=4,bps=2;DWORD mask=3;
    Stereo prev{};int next=0;
    static constexpr int Capacity=480*18;array<int16_t,2*Capacity> ring{};
    int start=0,available=0;
    void put(float l,float r){
        if(available==Capacity){start=(start+480)%Capacity;available-=480;drops++;}
        int i=2*((start+available)%Capacity);ring[i]=pcm16(l);ring[i+1]=pcm16(r);available++;
    }
    float sample(const BYTE* bytes)const{
        if(floating){float f;std::memcpy(&f,bytes,4);return std::isfinite(f)?std::clamp(f,-4.f,4.f):0.f;}
        if(bps==1)return (int(bytes[0])-128)*(1.f/128);
        if(bps==2){int16_t s;std::memcpy(&s,bytes,2);return s*(1.f/32768);}
        if(bps==3){int v=(int8_t(bytes[2])*65536)+(int(bytes[1])<<8)+bytes[0];return v*(1.f/8388608);}
        int32_t s;std::memcpy(&s,bytes,4);return s*(1.f/2147483648.f);
    }
    Stereo read(const BYTE* p)const{
        if(!p)return {};
        if(channels<3){float l=sample(p);return {l,channels==1?l:sample(p+bps)};}
        float l=0,r=0;DWORD left=mask;
        for(int i=0;i<channels;i++){
            DWORD pos=left?(left&(~left+1)):(1u<<i);left&=left-1;
            float s=sample(p+i*bps);
            switch(pos){
                case 1:l+=s;break;case 2:r+=s;break;
                case 4:l+=.707f*s;r+=.707f*s;break;
                case 8:l+=.24f*s;r+=.24f*s;break;
                case 16:case 64:case 512:l+=.67f*s;break;
                case 32:case 128:case 1024:r+=.67f*s;break;
                default:l+=.35f*s;r+=.35f*s;
            }
        }return {l*.72f,r*.72f};
    }
public:
    u64 drops=0;
    void configure(const WAVEFORMATEX* f){
        WORD type=f->wFormatTag;channels=f->nChannels;rate=(int)f->nSamplesPerSec;stride=f->nBlockAlign;bps=f->wBitsPerSample/8;mask=0;
        if(type==WAVE_FORMAT_EXTENSIBLE && f->cbSize>=22){auto e=(const WAVEFORMATEXTENSIBLE*)f;mask=e->dwChannelMask;type=(WORD)e->SubFormat.Data1;}
        floating=type==3;
        ensure((type==1||(floating&&bps==4)) && bps>=1 && bps<=4 && channels>=1 && channels<=16 && rate>=8000 && rate<=384000 && stride>=channels*bps,
               L"Desteklenmeyen ses biçimi. Windows çıkışını 48 kHz stereo yap.");
        first=true;available=start=next=0;prev={};
    }
    void push(const BYTE* data,UINT32 n){
        for(UINT32 i=0;i<n;i++){
            Stereo x=read(data?data+i*stride:nullptr);
            if(rate==kRate){put(x.l,x.r);continue;}
            if(first){put(x.l,x.r);next=rate;first=false;}
            else{
                while(next<=kRate){
                    float w=(float)next/kRate;put(prev.l+(x.l-prev.l)*w,prev.r+(x.r-prev.r)*w);next+=rate;
                }next-=kRate;
            }prev=x;
        }
    }
    int size()const{return available;}
    bool pop(Block& samples,bool padded=false){
        if(available<kFrames&&!padded)return false;
        int n=std::min(available,kFrames),a=std::min(n,Capacity-start);
        std::memcpy(samples.data(),ring.data()+2*start,4*a);if(n>a)std::memcpy(samples.data()+2*a,ring.data(),4*(n-a));
        if(n<kFrames)std::memset(samples.data()+2*n,0,4*(kFrames-n));
        available-=n;start=(start+n)%Capacity;return true;
    }
};
class Activation final:public IActivateAudioInterfaceCompletionHandler {
    std::atomic<ULONG> refs{1};
public:
    struct Parameters{DWORD type,pid,mode;}params{1,GetCurrentProcessId(),1};
    PROPVARIANT v{};Handle ready{CreateEventW(nullptr,TRUE,FALSE,nullptr)};Ptr<IAudioClient> client;
    Activation(){v.vt=VT_BLOB;v.blob.cbSize=sizeof params;v.blob.pBlobData=(BYTE*)&params;}
    ULONG STDMETHODCALLTYPE AddRef()override{return ++refs;}
    ULONG STDMETHODCALLTYPE Release()override{ULONG n=--refs;if(!n)delete this;return n;}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid,void** out)override{
        if(!out)return E_POINTER;
        *out=nullptr;
        if(iid!=IID_IUnknown&&iid!=__uuidof(IActivateAudioInterfaceCompletionHandler)&&iid!=__uuidof(IAgileObject))return E_NOINTERFACE;
        *out=static_cast<IActivateAudioInterfaceCompletionHandler*>(this);AddRef();return S_OK;
    }
    HRESULT STDMETHODCALLTYPE ActivateCompleted(IActivateAudioInterfaceAsyncOperation* op)override{
        Ptr<IUnknown> unk;HRESULT hr=E_FAIL;
        if(SUCCEEDED(op->GetActivateResult(&hr,unk.put()))&&SUCCEEDED(hr)&&unk)unk->QueryInterface(__uuidof(IAudioClient),client.pp());
        SetEvent(ready.get());return S_OK;
    }
};
inline DWORD buildNumber(){
    HMODULE h=GetModuleHandleW(L"ntdll.dll");using Fn=LONG(WINAPI*)(OSVERSIONINFOW*);
    Fn fn{};auto ptr=GetProcAddress(h,"RtlGetVersion");std::memcpy(&fn,&ptr,sizeof(fn));
    OSVERSIONINFOW os{};os.dwOSVersionInfoSize=sizeof os;return fn&&fn(&os)>=0?os.dwBuildNumber:0;
}
class Capture {
    Handle event{CreateEventW(nullptr,FALSE,FALSE,nullptr)};Ptr<IAudioClient> client;Ptr<IAudioCaptureClient> capt;
    bool useEvent=false,playing=false,process=false;
    bool active(WAVEFORMATEX* format,bool callback,bool convert){
        DWORD flags=AUDCLNT_STREAMFLAGS_LOOPBACK;
        if(callback)flags|=AUDCLNT_STREAMFLAGS_EVENTCALLBACK;
        if(convert)flags|=AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM;
        if(FAILED(client->Initialize(AUDCLNT_SHAREMODE_SHARED,flags,convert?0:800000,0,format,nullptr)))return false;
        if(callback&&FAILED(client->SetEventHandle(event.get())))return false;
        if(FAILED(client->GetService(__uuidof(IAudioCaptureClient),capt.pp())))return false;
        mix.configure(format);if(FAILED(client->Start()))return false;
        playing=true;useEvent=callback;return true;
    }
    bool processAudio(Model& state){
        if(buildNumber()<20348)return false;
        Ptr<Activation> handler(new Activation);Ptr<IActivateAudioInterfaceAsyncOperation> op;
        if(!handler->ready.get()||FAILED(ActivateAudioInterfaceAsync(L"VAD\\Process_Loopback",__uuidof(IAudioClient),&handler->v,handler.get(),op.put())))return false;
        u64 end=now()+3300;
        while(WaitForSingleObject(handler->ready.get(),35)!=WAIT_OBJECT_0){state.check();if(now()>=end)return false;}
        if(!handler->client)return false;
        client=std::move(handler->client);WAVEFORMATEX fmt{WAVE_FORMAT_PCM,2,kRate,kRate*4,4,16,0};
        return active(&fmt,true,true);
    }
public:
    Mix mix;u64 discontinuities=0,packets=0;
    void open(Model& state){
        ensure(event.get()!=nullptr,L"Ses bildirimi açılamadı.");
        if(processAudio(state)){process=true;return;}
        capt.reset();client.reset();auto en=devices();auto d=primary(en.get());ensure(!!d,L"Varsayılan bir Windows ses çıkışı seç.");
        for(int attempt=0;attempt<2;attempt++){
            must(d->Activate(__uuidof(IAudioClient),CLSCTX_ALL,nullptr,client.pp()),L"Windows ses motoruna erişilemedi.");
            WAVEFORMATEX* f=nullptr;must(client->GetMixFormat(&f),L"Windows ses biçimi okunamadı.");
            std::unique_ptr<WAVEFORMATEX,decltype(&CoTaskMemFree)> storage(f,CoTaskMemFree);
            if(active(f,attempt==0,false))return;
            capt.reset();client.reset();
        }throw Error{L"Windows paylaşımlı sesi açılamadı. Özel moddaki oynatıcıyı kapat."};
    }
    ~Capture(){if(playing)client->Stop();}
    bool systemWide()const{return process;}
    void wait(int ms=3){if(useEvent)WaitForSingleObject(event.get(),ms);else Sleep(ms);}
    bool collect(){
        bool some=false;
        for(int i=0;i<32;i++){
            UINT32 n=0;if(FAILED(capt->GetNextPacketSize(&n)))throw CaptureError{};
            if(!n)break;
            BYTE* p=nullptr;DWORD flags=0;UINT64 dev=0,qpc=0;
            auto hr=capt->GetBuffer(&p,&n,&flags,&dev,&qpc);if(hr==AUDCLNT_S_BUFFER_EMPTY)break;
            if(FAILED(hr))throw CaptureError{};
            if((flags&AUDCLNT_BUFFERFLAGS_DATA_DISCONTINUITY)&&packets>2)discontinuities++;
            mix.push((flags&AUDCLNT_BUFFERFLAGS_SILENT)?nullptr:p,n);packets++;some=true;
            if(FAILED(capt->ReleaseBuffer(n)))throw CaptureError{};
        }
        return some;
    }
};
// Eşleşme sınaması PC'ye ses yazmaz; yalnız şifrelenmek üzere ayrılmış ses paketine eklenir.
class Chime {
    int pos=28800;
public:
    void start(){pos=0;}
    int apply(Block& pcm){int peak=0;
        for(int i=0;i<kFrames;i++){
            int x=0;
            if(pos<28800){double t=(pos%14400)/(double)kRate;double env=std::min({1.,t*75,(.30-t)*14});x=(int)(std::sin(2*pi*t*(pos<14400?660:880))*env*6500);pos++;}
            for(int c=0;c<2;c++){int k=i*2+c;int n=std::clamp((int)pcm[k]+x,-32768,32767);pcm[k]=(short)n;peak=std::max(peak,std::abs(n));}
        }return peak;
    }
};
} // namespace tini
