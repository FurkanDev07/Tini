#include "../crypto.hpp"
using namespace tini;
int main(int argc,char** argv){
    try{
        Winsock w;Model m;Control c;Link link{inet_addr("127.0.0.1"),inet_addr("127.0.0.1"),0};
        c.sock.connectTo(link,argc>1?atoi(argv[1]):45172,1000,m);c.authenticate(argc>2?argv[2]:"012345",m);
        printf("AUTH\n");fflush(stdout);
        std::unique_ptr<AudioPort> port;int gen=0;int commands=0;
        u64 limit=now()+40000;u64 next=now();
        while(now()<limit){
            Message r;
            while(c.read(r)){
                if(r.kind==Offer){port.reset();gen=r.epoch;port=std::make_unique<AudioPort>();port->attach(c,m,link,r.x,gen);printf("OFFER %d %d %d\n",gen,r.x,r.y);fflush(stdout);}
                else if(r.kind==Ack)port->acknowledge(r.x);
                else if(r.kind==Media){printf("KEY %d %d\n",r.x,r.y);fflush(stdout);commands++;c.send(Result,gen,r.x,r.y);}
                else if(r.kind==Bye){c.shutdown(gen,true);printf("BYE %d %d\n",gen,commands);return 0;}
            }
            if(port && port->space() && now()>=next){
                short pcm[960];for(int i=0;i<960;i++)pcm[i]=short((i*31+gen+port->count)%8192-4096);
                port->send(pcm);next=now()+2;if(port->count%20==1)c.send(Status,gen,1,67);
            }else Sleep(1);
        }return 18;
    }catch(Error& e){fwprintf(stderr,L"Error: %ls\n",e.what.c_str());return 8;}
    catch(...){return 9;}
}
