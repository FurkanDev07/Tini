#include "../player.hpp"
using namespace tini;
int main(int argc,char** argv){
    Winsock net;Model m;m.begin();bool repaired=false;u64 start=now(),live=0;
    Link link{inet_addr("127.0.0.1"),inet_addr("127.0.0.1"),0};
    std::thread sender([&]{Sender s(m);s.run({link},argc>1?argv[1]:"012345");});
    State stage=State::Idle;wstring text;
    while(m.stage!=State::Idle){
        State s=m.stage.load();
        if(s!=stage){printf("state=%d gen=%d renewals=%d cause=%d at %llums\n",(int)s,m.epoch.load(),m.rebuilds.load(),m.cause.load(),now()-start);fflush(stdout);stage=s;}
        if(s==State::Live){
            if(!live){live=now();if(argc>2 && string(argv[2])=="chime")m.test=true;}
            if(argc>2&&string(argv[2])=="manual"&&!repaired&&now()-live>=2600){repaired=true;m.reset=true;}
        }
        if((live&&now()-live>(argc>3?strtoull(argv[3],nullptr,10):27000))||now()-start>70000)m.stop=true;
        Sleep(10);
    }
    sender.join();bool bad=false;wstring r=m.text(bad);char utf8[500]{};
    WideCharToMultiByte(CP_UTF8,0,r.c_str(),-1,utf8,500,nullptr,nullptr);
    printf("closed bad=%d msg=%s vol=%d epochs=%d real=%llums\n",bad,utf8,m.volume.load(),m.epoch.load(),now()-start);
    return bad?1:0;
}
