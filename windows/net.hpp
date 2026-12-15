#pragma once
#include "base.hpp"
namespace tini {
struct Link {u32 pc,phone;int rank;};
inline bool isPrivate(u32 n){n=ntohl(n);return (n>>24)==10||(n>>20)==0xac1||(n>>16)==0xc0a8;}
inline bool subnet(u32 a,u32 b,int prefix){if(!isPrivate(a)||!isPrivate(b)||a==b||prefix<8||prefix>31)return false;
    return ((ntohl(a)^ntohl(b))>>(32-prefix))==0;}
inline int rankLink(wstring name,ULONG type){
    for(wchar_t& c:name){if(c==L'İ'||c==L'ı')c=L'i';else if(c>=L'A'&&c<=L'Z')c+=L'a'-L'A';else if(c==L'Ş')c=L'ş';}
    if(type==IF_TYPE_IEEE80211||type==IF_TYPE_SOFTWARE_LOOPBACK||type==IF_TYPE_TUNNEL||type==IF_TYPE_PPP)return 0;
    auto has=[&](const wchar_t* term){return name.find(term)!=wstring::npos;};
    if(has(L"wi-fi")||has(L"wireless")||has(L"bluetooth")||has(L"vpn")||has(L"virtualbox")||has(L"vmware")||has(L"hyper-v"))return 0;
    if(has(L"rndis")||has(L"remote ndis")||has(L"uzak ndis")||has(L"uzaktan ndis")||has(L"uzak ağ sürücüsü")||has(L"tether")||has(L"usb network sharing")||has(L"usb paylaş")||has(L"android usb"))return 60;
    if(has(L"ncm")||has(L"mobile internet")||has(L"cdc ethernet")||has(L"android"))return 40;
    if(has(L"usb")&&(has(L"network")||has(L"ethernet")||has(L"internet")||has(L"ağ")))return 20;
    return 0;
}
inline vector<Link> usbLinks(){
    ULONG size=24576;vector<BYTE> buf;IP_ADAPTER_ADDRESSES* p=nullptr;ULONG rc=ERROR_BUFFER_OVERFLOW;
    for(int t=0;t<3 && rc==ERROR_BUFFER_OVERFLOW && size<=1024*1024;t++){
        buf.resize(size);p=(IP_ADAPTER_ADDRESSES*)buf.data();
        rc=GetAdaptersAddresses(AF_INET,GAA_FLAG_INCLUDE_GATEWAYS|GAA_FLAG_SKIP_DNS_SERVER|GAA_FLAG_SKIP_MULTICAST|GAA_FLAG_SKIP_ANYCAST,nullptr,p,&size);
    }
    vector<Link> out;if(rc!=NO_ERROR)return out;
    for(auto a=p;a;a=a->Next){
        if(a->OperStatus!=IfOperStatusUp)continue;
        wstring name=a->Description?a->Description:L"";name+=L" ";if(a->FriendlyName)name+=a->FriendlyName;
        int rank=rankLink(name,a->IfType);if(!rank)continue;
        for(auto u=a->FirstUnicastAddress;u;u=u->Next){
            if(!u->Address.lpSockaddr||u->Address.lpSockaddr->sa_family!=AF_INET)continue;
            auto self=((sockaddr_in*)u->Address.lpSockaddr)->sin_addr.s_addr;
            auto add=[&](const SOCKET_ADDRESS& addr,int weight){
                if(!addr.lpSockaddr||addr.lpSockaddr->sa_family!=AF_INET)return;
                u32 ip=((sockaddr_in*)addr.lpSockaddr)->sin_addr.s_addr;
                if(!subnet(self,ip,u->OnLinkPrefixLength))return;
                for(auto l:out)if(l.pc==self&&l.phone==ip)return;
                out.push_back({(u32)self,ip,rank+weight});
            };
            for(auto g=a->FirstGatewayAddress;g;g=g->Next)add(g->Address,3);
            add(a->Dhcpv4Server,2);
        }
    }
    std::sort(out.begin(),out.end(),[](auto a,auto b){return a.rank>b.rank;});return out;
}
class Socket {
    SOCKET s=INVALID_SOCKET;
    static sockaddr_in addr(u32 ip,int port){sockaddr_in a{};a.sin_family=AF_INET;a.sin_port=htons((USHORT)port);a.sin_addr.s_addr=ip;return a;}
    bool wait(bool reading,int timeout){
        fd_set list,err;FD_ZERO(&list);FD_SET(s,&list);FD_ZERO(&err);FD_SET(s,&err);timeval t{timeout/1000,(timeout%1000)*1000};
        int result=select(0,reading?&list:nullptr,reading?nullptr:&list,&err,&t);
        if(result==SOCKET_ERROR||FD_ISSET(s,&err))throw NetError();
        return result>0;
    }
    void io(BYTE* p,int left,bool input,int timeout,Model* cancel){
        u64 end=now()+timeout;
        while(left){
            if(cancel)cancel->check();
            int n=input?recv(s,(char*)p,left,0):send(s,(const char*)p,left,0);
            if(n>0){left-=n;p+=n;continue;}
            if(n==0||WSAGetLastError()!=WSAEWOULDBLOCK)throw NetError();
            if(now()>=end)throw NetError(L"Alıcı yanıt vermedi. USB bağlantısını kontrol et.");
            wait(input,20);
        }
    }
public:
    Socket()=default;~Socket(){close();}Socket(const Socket&)=delete;Socket& operator=(const Socket&)=delete;
    Socket(Socket&& x)noexcept:s(std::exchange(x.s,INVALID_SOCKET)){}
    Socket& operator=(Socket&& x)noexcept{if(this!=&x){close();s=std::exchange(x.s,INVALID_SOCKET);}return *this;}
    bool open()const{return s!=INVALID_SOCKET;}
    void close(){if(open()){shutdown(s,SD_BOTH);closesocket(s);s=INVALID_SOCKET;}}
    void connectTo(Link link,int port,int timeout,Model& cancel){
        close();s=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);if(!open())throw NetError();
        u_long on=1;if(ioctlsocket(s,FIONBIO,&on))throw NetError();
        int yes=1;setsockopt(s,IPPROTO_TCP,TCP_NODELAY,(char*)&yes,sizeof yes);
        int buf=32768;setsockopt(s,SOL_SOCKET,SO_SNDBUF,(char*)&buf,sizeof buf);
        auto source=addr(link.pc,0),target=addr(link.phone,port);
        if(bind(s,(sockaddr*)&source,sizeof source))throw NetError();
        if(!connect(s,(sockaddr*)&target,sizeof target))return;
        if(WSAGetLastError()!=WSAEWOULDBLOCK)throw NetError();
        u64 end=now()+timeout;
        while(now()<end){cancel.check();if(wait(false,30)){
            int e=0,len=sizeof e;if(getsockopt(s,SOL_SOCKET,SO_ERROR,(char*)&e,&len)||e)throw NetError();return;
        }}throw NetError();
    }
    void write(const BYTE* buf,int len,int ms=550,Model* check=nullptr){io(const_cast<BYTE*>(buf),len,false,ms,check);}
    void read(BYTE* buf,int len,int ms,Model* check=nullptr){io(buf,len,true,ms,check);}
    bool poll(){return wait(true,0);}
};
} // namespace tini
