#pragma once
#include "player.hpp"
#include <gdiplus.h>
#include <dwmapi.h>
namespace tini {
namespace gd=Gdiplus;
constexpr int width=558,height=658;
using Col=unsigned;
constexpr Col ink=0x191919, panel=0x252525, lifted=0x2b2b2b, line=0x40413e, paper=0xfdfffb,
    muted=0xc9ccc4, green=0x8cd24e, leaf=0xaee377, forest=0x283721, warn=0xffc58c;
inline gd::Color color(Col c){return gd::Color(255,(c>>16)&255,(c>>8)&255,c&255);}
inline Col mix(Col a,Col b,float v){Col cc=0;for(int i:{0,8,16})cc|=(Col)(((a>>i)&255)*(1-v)+((b>>i)&255)*v)<<i;return cc;}
struct Rect {int x=0,y=0,w=0,h=0;bool has(int u,int v)const{return u>=x&&v>=y&&u<x+w&&v<y+h;}};
enum Zone {None,Help,Minimize,Close,Connect,About,Code,Start,Done,Keys,Test,Rebind,LeftNav};
struct Canvas {
    gd::Graphics& g;const wchar_t* family;
    explicit Canvas(gd::Graphics& graphics,const wchar_t* text):g(graphics),family(text){}
    static void geometry(gd::GraphicsPath& path,float x,float y,float w,float h,float r){
        if(r<1){path.AddRectangle(gd::RectF(x,y,w,h));return;}
        r=std::min(r,std::min(w,h)*.5f);float d=r*2;
        path.AddArc(x,y,d,d,180.f,90.f);path.AddArc(x+w-d,y,d,d,270.f,90.f);
        path.AddArc(x+w-d,y+h-d,d,d,0.f,90.f);path.AddArc(x,y+h-d,d,d,90.f,90.f);path.CloseFigure();
    }
    void box(float x,float y,float w,float h,float r,Col bg,Col edge=0,float sw=1){
        gd::GraphicsPath path;geometry(path,x,y,w,h,r);gd::SolidBrush brush(color(bg));g.FillPath(&brush,&path);
        if(edge){gd::Pen p(color(edge),sw);g.DrawPath(&p,&path);}
    }
    void dot(float x,float y,float r,Col col){gd::SolidBrush b(color(col));g.FillEllipse(&b,x-r,y-r,r*2,r*2);}
    void stroke(float x,float y,float u,float v,Col col,float size=1.8f){
        gd::Pen p(color(col),size);p.SetLineCap(gd::LineCapRound,gd::LineCapRound,gd::DashCapRound);g.DrawLine(&p,x,y,u,v);
    }
    void arc(float x,float y,float w,float h,float start,float sweep,Col col,float size=1.8f){
        gd::Pen p(color(col),size);p.SetLineCap(gd::LineCapRound,gd::LineCapRound,gd::DashCapRound);g.DrawArc(&p,x,y,w,h,start,sweep);
    }
    void txt(const wstring& text,float x,float y,float w,float h,float size,Col col,bool bold=false,int alignment=0,bool wrap=false){
        if(text.empty())return;
        gd::SolidBrush b(color(col));gd::StringFormat fmt(gd::StringFormat::GenericTypographic());
        fmt.SetAlignment(alignment==0?gd::StringAlignmentNear:alignment==1?gd::StringAlignmentCenter:gd::StringAlignmentFar);
        fmt.SetLineAlignment(gd::StringAlignmentCenter);
        fmt.SetFormatFlags(wrap?gd::StringFormatFlagsLineLimit:gd::StringFormatFlagsNoWrap);
        fmt.SetTrimming(gd::StringTrimmingEllipsisCharacter);
        gd::RectF area(x,y,w,h);int style=bold?gd::FontStyleBold:gd::FontStyleRegular;
        gd::Font font(family,size,style,gd::UnitPixel);
        if(!wrap){
            gd::RectF m;g.MeasureString(text.c_str(),-1,&font,gd::PointF(0,0),&fmt,&m);
            if(m.Width>w-1){
                float s=std::max(10.4f,size*(w-3)/m.Width);gd::Font resized(family,s,style,gd::UnitPixel);
                g.DrawString(text.c_str(),-1,&resized,area,&fmt,&b);return;
            }
        }
        g.DrawString(text.c_str(),-1,&font,area,&fmt,&b);
    }
    void mid(const wstring& t,float y,float h,float sz,Col c,bool bold=false){txt(t,21,y,width-42,h,sz,c,bold,1);}
    void bars(float x,float y,float spacing,float size,Col col,float sw){
        constexpr int a[]={5,12,20,13,7};for(int i=-2;i<=2;i++)stroke(x+spacing*i,y-a[i+2]*size,x+spacing*i,y+a[i+2]*size,col,sw);
    }
    void lock(float x,float y,Col col){arc(x-4,y-7,8,9,180,180,col,1.7f);stroke(x-4,y-3,x-4,y,col);stroke(x+4,y-3,x+4,y,col);
        box(x-6,y-1,12,9,2,ink,col,1.6f);dot(x,y+3,1.25f,col);}
    void headphones(float x,float y,float s,Col c){
        arc(x-13*s,y-11*s,26*s,25*s,180.f,180.f,c,2.7f*s);
        for(int i:{-1,1}){stroke(x+i*13*s,y,x+i*13*s,y+6*s,c,2.7f*s);box(x+i*10.8f*s-4*s,y+1*s,8*s,12*s,3*s,c);}
    }
    void speaker(float x,float y,Col c,bool off){
        gd::PointF pts[]={{x-10,y-3},{x-6,y-3},{x,y-8},{x,y+8},{x-6,y+3},{x-10,y+3}};
        gd::SolidBrush brush(color(c));g.FillPolygon(&brush,pts,6);
        if(off){stroke(x+5,y-4,x+12,y+4,green,2.2f);stroke(x+5,y+4,x+12,y-4,green,2.2f);}
        else{arc(x-4,y-8,12,16,-45,90,c);arc(x-7,y-12,20,24,-45,90,c);}
    }
    void refresh(float x,float y,float angle,Col c,float r){
        arc(x-r,y-r,r*2,r*2,angle+33.f,285.f,c,2.f);
        float a=(angle+318)*pi/180.f;float u=std::cos(a),v=std::sin(a);float endX=x+u*r,endY=y+v*r;
        stroke(endX,endY,endX+v*4+u*3,endY-u*4+v*3,c,2.f);stroke(endX,endY,endX+v*4-u*3,endY-u*4-v*3,c,2.f);
    }
    void picture(State s,float peak){
        bool live=s==State::Live,repair=s==State::Repair;
        float t=(now()%30000)*.004f;
        for(int y=82;y<230;y+=12)for(int x=62;x<=496;x+=13){
            float dx=(x-279)/225.f,dy=(y-151)/83.f,q=dx*dx+dy*dy;
            if(q<1)dot(x,y,.86f,mix(ink,0x74a654,.15f*(1-q)));
        }
        box(106,120,91,62,9,ink,0xc8ccc4,2.6f);box(112,126,79,50,4,lifted);
        stroke(151,183,151,192,muted,2.7f);stroke(132,193,170,193,muted,2.7f);
        if(live||repair)speaker(151,151,paper,true);else bars(151,151,6.6f,.60f,paper,3.7f);
        box(377,103,55,100,11,ink,green,2.9f);box(382,109,45,88,6,0x26341f);
        stroke(399,112,411,112,green,1.9f);stroke(398,193,412,193,green,1.9f);
        if(live)headphones(404.5f,152,1.02f,green);
        else if(repair)refresh(405,152,(now()%1000)*.36f,leaf,11.0f);
        else bars(405,153,5.5f,.68f,green,2.9f);
        if(!repair){arc(428,141,22,24,-41,82,green,2.1f);arc(418,134,40,38,-41,82,0x548a32,2.1f);}
        constexpr int aa[]={4,9,16,12,5,10,22,40,29,16,8,19,37,62,43,22,13,7,15,22,34,24,11,6,10,5,3};
        for(int i=0;i<27;i++){
            float u=214+i*5.56f,h=aa[i];
            if(live)h=3+(5+h)*peak*(.43f+.57f*(float)std::abs(std::sin(t*1.65+i*.57)));
            else if(s!=State::Idle)h=4+(repair?16:h)*(.4f+.4f*std::sin(t*1.9f-i*.42f));
            stroke(u,153-h/2,u,153+h/2,mix(0x46861f,leaf,i/26.f),2.85f);
        }
    }
};
struct Screen {
    Model m;std::thread worker;
    bool help=false,connected=false,closing=false,selectAll=false;
    int hover=None,down=None,cursor=0,tab=Code;
    string pin;float power=0;u64 checkedAt=0,lastDraw=0;State prev=State::Idle;
    vector<Link> links;
    const wchar_t* font=L"Segoe UI";
    static Rect rect(int zone){
        switch(zone){
            case Help:return {408,13,40,44};case Minimize:return {461,9,41,51};case Close:return {503,9,44,51};
            case Start:case Done:return {49,544,460,55};case Code:return {49,424,460,65};case About:return {360,386,151,36};
            case Connect:return {49,319,460,56};case Keys:return {49,365,460,55};
            case Test:return {49,441,224,53};case Rebind:return {285,441,224,53};default:return {};
        }
    }
    vector<int> enabled()const{
        if(help)return {Done,Help,Minimize,Close};
        State s=m.stage;if(s==State::Idle)return {Code,Start,About,Connect,Help,Minimize,Close};
        if(s==State::Live)return {Start,Keys,Test,Rebind,Help,Minimize,Close};
        return {Start,Help,Minimize,Close};
    }
    int hit(int x,int y)const{for(int id:enabled())if(rect(id).has(x,y))return id;return None;}
    Col tile(int id)const{return down==id?0x303d26:hover==id?0x323929:panel;}
    Col edge(int id)const{return hover==id||tab==id?0x77b34a:line;}
    void bar(Canvas& c){
        c.stroke(1,69,557,69,0x373737,1);
        c.box(24,18,34,34,10,green);c.bars(41,35,4.f,.5f,ink,2.55f);
        c.txt(L"Tını",68,14,65,42,24,paper,true);c.stroke(136,24,136,46,line,1);
        c.txt(L"USB ses aktarımı",153,16,227,38,14,muted);
        for(int z:{Help,Minimize,Close})if(z==hover||z==tab||(z==Help&&help)){
            auto r=rect(z);c.box(r.x+4,18,r.w-8,34,10,z==Close?0x71352e:forest);
        }
        c.arc(419,26,18,18,0,360,help?green:muted,1.8f);c.txt(L"?",418,24,20,22,14,help?green:paper,true,1);
        c.stroke(454,24,454,46,line,1);c.stroke(476,35,488,35,muted,2);
        c.stroke(518,30,528,40,muted,2.1f);c.stroke(528,30,518,40,muted,2.1f);
    }
    void mainButton(Canvas& c,const wstring& caption,bool arrow,int zone){
        Col bg=down==zone?0x75b73c:hover==zone?0xa0de68:green;
        c.box(49,544,460,55,14,bg,tab==zone?leaf:0,2);
        if(arrow){
            c.txt(caption,185,545,120,53,17,ink,true,2);
            c.stroke(321,571,337,571,ink,2);c.stroke(331,565,337,571,ink,2);c.stroke(331,577,337,571,ink,2);
        }else c.mid(caption,543,56,16.5f,ink,true);
    }
    void footer(Canvas& c,State s){
        bool error=false;auto msg=m.text(error);
        if(!msg.empty()&&(s==State::Idle||s==State::Live)){
            c.txt(msg,32,603,494,48,13.4f,error?warn:leaf,false,1,true);return;
        }
        c.lock(124,624,green);
        c.txt(s==State::Idle?L"Bağlanınca bilgisayar sessize alınır.":L"Durdurunca önceki ses ayarın geri yüklenir.",145,606,334,37,13.8f,muted);
    }
    void idle(Canvas& c){
        c.mid(L"Sesi telefona aktar",242,49,27,paper,true);
        c.mid(L"USB internet paylaşımını aç ve Android’de Tını’dan kod al.",281,38,14.2f,muted);
        c.box(49,319,460,56,15,hover==Connect?0x30382b:lifted,connected?0x507b34:edge(Connect));
        Col accent=connected?green:muted;
        c.stroke(75,336,75,341,accent);c.stroke(81,336,81,341,accent);
        c.box(72,341,12,9,2,hover==Connect?0x30382b:lifted,accent,1.8f);c.stroke(78,351,78,358,accent,1.8f);
        c.txt(connected?L"USB bağlantısı hazır":L"USB bağlantısı bekleniyor",100,321,295,52,14.5f,connected?leaf:paper,true);
        c.txt(L"Yardım",405,323,64,48,13.8f,hover==Connect?leaf:muted,false,2);
        c.stroke(481,342,486,347,muted,2);c.stroke(486,347,481,352,muted,2);
        c.txt(L"Eşleştirme kodu",49,386,255,36,15,paper,true);
        c.txt(L"Nasıl alırım?",350,386,159,36,14,hover==About||tab==About?leaf:green,false,2);
        for(int i=0;i<6;i++){
            float x=49+i*78.8f;bool active=tab==Code&&(selectAll||i==std::min(cursor,5));bool exists=i<(int)pin.size();
            c.box(x,425,66,62,12,active?0x212d1b:0x242424,active?green:exists?0x658353:0x454640,active?1.75f:1.f);
            if(exists)c.txt(wstring(1,pin[i]),x,425,66,62,26,active?leaf:paper,true,1);
            else c.dot(x+33,456,1.9f,active?green:0x62675f);
        }
        mainButton(c,L"Sesi aktar",true,Start);
    }
    void live(Canvas& c){
        c.mid(L"Ses aktarılıyor",225,44,26,paper,true);
        u64 start=m.since,t=start?(now()-start)/1000:0;
        wchar_t time[100]{};swprintf(time,100,L"%02llu:%02llu:%02llu   ·   48 kHz   ·   Stereo",t/3600,(t/60)%60,t%60);
        c.mid(time,264,32,14.5f,leaf);
        c.box(49,309,460,111,15,panel,line);
        if(hover==Keys||tab==Keys)c.box(51,366,456,52,13,0x2d3429);
        c.stroke(68,364,490,364,line,1);c.bars(78,337,4.f,.47f,green,2.2f);
        c.txt(L"Ses izleyicisi",101,315,222,44,14.8f,paper,true);
        auto r=m.rebuilds.load();wstring text=r>0?L"Etkin  ·  "+std::to_wstring(r)+L" yenileme":L"Etkin";
        c.txt(text,290,317,198,40,13.8f,leaf,false,2);
        c.headphones(78,392,.72f,muted);c.txt(L"Kulaklık tuşları",101,370,250,44,14.6f,paper,true);
        bool enabled=m.allowKeys;c.txt(enabled?L"Açık":L"Kapalı",344,371,94,42,13.6f,enabled?leaf:muted,false,2);
        c.box(449,381,40,22,11,enabled?green:line);c.dot(enabled?478:460,392,8,enabled?ink:paper);
        for(int z:{Test,Rebind}){
            Rect r=rect(z);c.box(r.x,r.y,r.w,r.h,13,tile(z),edge(z));
            if(z==Test)c.speaker(105,467,leaf,false);else c.refresh(337,467,-5,leaf,8.2f);
            c.txt(z==Test?L"Test sesi":L"Portu yenile",z==Test?129:360,441,132,53,14.3f,paper,true);
        }
        if(now()-m.lastSound>1800||!m.lastSound)c.mid(L"Ses bekleniyor. Bir video veya müzik başlat.",495,43,13.4f,muted);
        else c.mid(L"Bilgisayar sessizde. Ses Android’e aktarılıyor.",495,43,13.4f,muted);
        mainButton(c,L"Aktarımı durdur",false,Start);
    }
    void waiting(Canvas& c,State state){
        bool renewing=state==State::Repair;wstring title,note;
        if(renewing){
            title=L"Port yenileniyor, lütfen bekleyin!";
            switch(m.cause.load()){
                case Noise:note=L"Cızırtı belirtisi algılandı.";break;
                case Buffer:note=L"Ses tamponu yenileniyor.";break;
                case CaptureReset:note=L"Windows ses akışı yeniden açılıyor.";break;
                case Manual:note=L"Yeni bir ses portuna geçiliyor.";break;
                default:note=L"Ses hattında kısa bir kesinti algılandı.";
            }
        }else if(state==State::Stopping){title=L"Durduruluyor…";note=L"Önceki ses ayarların geri yükleniyor.";}
        else{title=L"Bağlanıyor…";note=state==State::Pairing?L"Eşleştirme kodu doğrulanıyor.":L"Ses çıkışları hazırlanıyor.";}
        c.mid(title,244,49,renewing?23:26,renewing?leaf:paper,true);
        c.mid(note,294,37,15,muted);
        float x=(float)(1+std::sin(now()*.0045))*.5f;c.box(76,370,406,6,3,0x383f34);c.box(76+x*304,370,102,6,3,green);
        if(renewing){
            c.mid(L"Bilgisayar sessizde kalacak.",403,27,14,paper,true);
            c.mid(L"Ses hazır olduğunda aktarım otomatik devam edecek.",430,27,14,muted);
        }
        if(state!=State::Stopping)mainButton(c,renewing?L"Aktarımı durdur":L"Vazgeç",false,Start);
    }
    void guide(Canvas& c){
        c.txt(L"Nasıl bağlanırım?",43,85,408,49,25,paper,true);
        auto row=[&](int num,int y,const wchar_t* title,const wchar_t* note){
            c.box(44,y+2,31,31,11,forest);c.txt(std::to_wstring(num),44,y+1,31,33,14,leaf,true,1);
            c.txt(title,89,y-4,430,26,15,paper,true);
            c.txt(note,89,y+19,422,45,13.6f,muted,false,0,true);
        };
        row(1,151,L"Kabloyu bağla",L"Veri kablosu kullan. Android’de USB internet paylaşımını aç. PC’deki diğer uygulamalar mobil veri kullanabilir.");
        row(2,228,L"Tını " TINI_VERSION_W L" ile kod al",L"“Eşleştirme kodu al” düğmesine dokun. Altı rakamı bu pencereye yaz ve “Sesi aktar” düğmesine tıkla.");
        row(3,305,L"Kulaklığını Android’e bağla",L"Oynat, parça ve ses tuşları desteklenen oynatıcıyı denetler. PC sesi aktarım boyunca kapalı kalır.");
        c.box(44,387,470,124,15,panel,line);
        c.txt(L"Ses izleyicisi",63,396,407,27,14,leaf,true);
        c.txt(L"Uzun süren parazit veya kesintide ses portu yenilenir. Gerekirse “Portu yenile”yi kullan. Korumalı içerik ve bazı sürücüler ses aktarımını engelleyebilir. Durdurunca veya kablo çıkınca PC sesi geri gelebilir.",63,424,430,77,13.2f,muted,false,0,true);
        mainButton(c,L"Anladım",false,Done);c.mid(L"Tını " TINI_VERSION_W L"   ·   Windows göndericisi",608,33,13,muted);
    }
    void paint(Canvas& c){
        c.g.Clear(color(ink));c.box(.5f,.5f,width-1,height-1,0,ink,0x40413e);
        bar(c);if(help){guide(c);return;}
        State s=m.stage.load();float value=(now()-m.lastSound>180)?0:std::min(1.f,std::sqrt(m.level.load()/17500.f));power=power*.55f+value*.45f;
        picture(c,s);if(s==State::Idle)idle(c);else if(s==State::Live)live(c);else waiting(c,s);
        footer(c,s);
    }
    void picture(Canvas& c,State s){c.picture(s,power);}
};
} // namespace tini
