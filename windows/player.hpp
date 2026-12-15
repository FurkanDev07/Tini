#pragma once
#include "capture.hpp"
#include "crypto.hpp"
#include "remote.hpp"
namespace tini {
class Sender {
    Model& view;Control ctrl;MuteGuard silence;Remote remote;
    Link link{};
    std::unique_ptr<AudioPort> port;std::unique_ptr<Capture> capture;
    Chime chime;Block frame{};
    int epoch=0,commands=0,previousPort=0,pendingCause=0;
    u64 lastRx=0,pingAt=0,limit=0,lastCollect=0,nextSilence=0,mediaWindow=0,qualityAt=0,
        lastLoss=0,lossCount=0,previousFaults=0,lastRepair=0,driverFaults=0;
    bool otherEnd=false,wasLive=false,linked=false,lossLatched=false,overflowWindow=false;
    void connect(const vector<Link>& links,string& pin){
        ensure(!links.empty(),L"Kabloyu bağla ve Android’de USB internet paylaşımını aç.");
        bool opened=false;
        for(auto candidate:links){
            view.check();
            try{ctrl.sock.connectTo(candidate,kPort,candidate.rank>=40?1800:930,view);link=candidate;opened=true;break;}
            catch(const NetError&){ctrl.sock.close();}
        }
        ensure(opened,L"Alıcıya ulaşılamadı. USB paylaşımını açıp yeni bir kod al.");
        ctrl.authenticate(pin,view);SecureZeroMemory(pin.data(),pin.size());
        view.stage=State::Preparing;silence.start(view);remote.start();
        linked=true;lastRx=now();limit=lastRx+16500;
    }
    void request(int why){
        if(pendingCause||!epoch)return;
        view.cause=why;view.stage=State::Repair;view.level=0;view.lastSound=0;
        pendingCause=why;ctrl.send(Renew,epoch,why);capture.reset();limit=now()+12000;
    }
    void status(){ctrl.send(Status,epoch,remote.state.load(),silence.level.load());pingAt=now()+280;}
    void open(const Message& m){
        ensure(m.epoch>0 && m.epoch==epoch+1 && m.x>1023 && m.x<=65535 && m.x!=previousPort && m.y>=0 && m.y<=CaptureReset,
            L"Alıcının yeni ses portu doğrulanamadı.");
        if(epoch!=0){view.cause=m.y;view.stage=State::Repair;view.level=0;view.lastSound=0;view.rebuilds++;lastRepair=now();}
        if(m.y==Buffer||m.y==CaptureReset)lossLatched=true;
        capture.reset();port.reset();pendingCause=0;epoch=m.epoch;view.epoch=epoch;previousPort=m.x;
        status();
        auto next=std::make_unique<AudioPort>();
        try{next->attach(ctrl,view,link,m.x,epoch);}
        catch(const NetError&){request(Lost);return;}
        port=std::move(next);auto source=std::make_unique<Capture>();
        try{source->open(view);}catch(const Error&){
            if(wasLive && epoch>1){request(CaptureReset);return;}throw;
        }
        capture=std::move(source);view.check();silence.check();silence.defaultChanged=false;
        lastRx=qualityAt=now();limit=lastRx+16000;lastCollect=nextSilence=micros();
        driverFaults=previousFaults=lossCount=0;overflowWindow=false;lastLoss=lastRx;
        chime=Chime{};status();port->heard=lastRx;
    }
    void result(int key,int value){
        ctrl.send(Result,epoch,key,value);
        if(value<0){view.note(value==-2?L"Kulaklık denetimi kapalı.":L"Oynatıcı bu komutu desteklemiyor.",true);return;}
        wstring msg=L"Kulaklık  ·  ";msg+=keyName(key);
        if(key==Volume){msg+=L"  %"+std::to_wstring(value);view.volume=value;}
        view.note(msg,false,2550);
    }
    void command(const Message& m){
        if(!wasLive || m.x<Toggle || m.x>Rewind)return;
        if(now()-mediaWindow>1000){mediaWindow=now();commands=0;}
        if(++commands>22)return;
        if(!view.allowKeys){result(m.x,-2);return;}
        if(m.x==Volume){if(m.y>=0 && m.y<=100)silence.setLevel(m.y);}
        else if(!remote.add(m))result(m.x,-1);
    }
    void progress(const Message& m){
        if(m.kind==Bye){otherEnd=true;return;}
        if(m.kind==Offer){open(m);return;}
        ensure(m.epoch>=0 && m.epoch<=epoch,L"Alıcının ses sırası değişti. Yeniden bağlan.");
        if(m.epoch!=epoch||!epoch)return;
        if(m.kind==Media){command(m);return;}
        if(m.kind!=Ack&&m.kind!=Ping)throw Error{L"Alıcı sürümü uyumsuz. İki tarafta da Tını " TINI_VERSION_W L" kullan."};
        if(port&&m.x>=0)port->acknowledge((u32)m.x);
        if(!pendingCause && port && capture && m.y==1 && m.x>0 && view.stage!=State::Live){
            if(!wasLive){view.since=now();wasLive=true;}
            if(epoch>1)view.note(L"Port yenilendi. Ses aktarımı sürüyor.",false,2900);
            view.stage=State::Live;view.volume=silence.level.load();limit=0;
        }
    }
    void monitor(){
        if(!capture||!port||pendingCause)return;
        if(silence.defaultChanged.exchange(false)&&!capture->systemWide()){request(CaptureReset);return;}
        if(port->count>port->acked&&now()-port->heard>(port->acked?3650:9300)){request(Lost);return;}
        u64 errors=capture->discontinuities+capture->mix.drops;
        if(errors>previousFaults){
            previousFaults=errors;
            if(now()-lastLoss>220 && view.lastSound>0 && now()-view.lastSound<1200){lastLoss=now();lossCount++;}
        }
        // Kuyruk dolması, kaynak sürücüsünün kesilmesiyle aynı şey değil.
        // Alıcıya önce paraziti / tamponu kendi PCM ölçümüyle değerlendirme
        // fırsatı ver. Aynı kesintide iki taraf birden portu yenilemesin.
        if(lossLatched && now()-lastLoss>=16000)lossLatched=false;
        if(now()-qualityAt>=7500){
            bool driver=capture->discontinuities-driverFaults>=5;
            bool pressure=lossCount>=10;
            bool repair=pressure && (driver||overflowWindow) && !lossLatched && view.stage==State::Live &&
                        (!lastRepair||now()-lastRepair>=35000);
            driverFaults=capture->discontinuities;overflowWindow=pressure;
            qualityAt=now();lossCount=0;
            if(repair)request(driver?CaptureReset:Buffer);
        }
    }
    void media(){
        if(!capture||!port||pendingCause){Sleep(4);return;}
        try{
            if(capture->collect())lastCollect=micros();
            if(view.test.exchange(false))chime.start();
            for(int i=0;i<5&&port->space();i++){
                u64 t=micros();bool fill=t>=nextSilence && (capture->packets==0||t-lastCollect>26000);
                bool has=capture->mix.size()>=kFrames;
                if(!capture->mix.pop(frame,fill))break;
                if(has||t>nextSilence+42000)nextSilence=t+10000;
                else nextSilence+=10000;
                int peak=chime.apply(frame);view.level=peak;if(peak>28)view.lastSound=now();
                port->send(frame.data());
            }
            capture->wait(3);
        }catch(const CaptureError&){request(CaptureReset);}
        catch(const NetError&){request(Lost);}
    }
    void receive(){
        while(!otherEnd){
            view.check();silence.check();Message m;
            for(int n=0;n<48&&ctrl.read(m);n++){lastRx=now();progress(m);if(otherEnd)return;}
            if(view.reset.exchange(false)&&view.stage==State::Live)request(Manual);
            if(limit && now()>=limit)throw Error{L"Ses portu açılamadı. Alıcıyı ve USB bağlantısını kontrol et."};
            if(now()-lastRx>(view.stage==State::Live?4100:15000))throw NetError();
            if(now()>=pingAt)status();
            if(remote.poll(m)&&m.epoch==epoch)result(m.x,m.y);
            int value=silence.reply();if(value!=-3)result(Volume,value);
            monitor();media();
        }
    }
public:
    explicit Sender(Model& shared):view(shared),remote(shared){}
    void run(const vector<Link>& links,string pin){
        wstring message;bool bad=false;
        try{
            Com init;Timing timer;
            try{
                connect(links,pin);receive();
            }catch(const Cancelled&){}catch(const Error& ex){if(!view.stop){bad=true;message=ex.what;}}
            catch(...){if(!view.stop){bad=true;message=L"Aktarım durdu. Alıcıyı kontrol edip tekrar bağlan.";}}
            view.stage=State::Stopping;view.level=0;
            capture.reset();ctrl.shutdown(epoch,otherEnd);port.reset();silence.finish();remote.finish();
        }catch(const Error& e){bad=true;message=e.what;}catch(...){bad=true;message=L"Aktarım başlatılamadı.";}
        if(pin.size())SecureZeroMemory(pin.data(),pin.size());
        if(!silence.restored){bad=true;message=L"Bir çıkışın ayarı geri yüklenemedi. Windows sesini kontrol et.";}
        if(!bad)message=otherEnd?L"Aktarım Android’den durduruldu. Ses ayarların geri yüklendi.":linked?L"Aktarım durdu. Önceki ses ayarların geri yüklendi.":L"Bağlantı iptal edildi.";
        view.note(message,bad,bad?9100:5200);view.stage=State::Idle;
    }
};
} // namespace tini
