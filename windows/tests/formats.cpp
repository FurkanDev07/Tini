#include "../capture.hpp"
#include "../net.hpp"
#include <cassert>
using namespace tini;
int main(){
    assert(rankLink(L"Remote NDIS based Internet Sharing Device",6)>0);
    assert(rankLink(L"Uzaktan NDIS tabanlı Internet Paylaşım Aygıtı",6)>0);
    assert(rankLink(L"USB NCM",6)>0 && rankLink(L"Samsung Android USB RNDIS",6)>0);
    assert(rankLink(L"USB RNDIS",IF_TYPE_IEEE80211)==0&&rankLink(L"Wi-Fi",6)==0&&rankLink(L"Bluetooth",6)==0);
    assert(!subnet(0,0,24));
    Winsock sock;
    assert(subnet(inet_addr("192.168.42.129"),inet_addr("192.168.42.132"),24));
    assert(!subnet(inet_addr("192.168.43.129"),inet_addr("192.168.42.132"),24));
    assert(!subnet(inet_addr("127.0.0.1"),inet_addr("127.0.0.2"),8));
    assert(!subnet(inet_addr("100.16.0.34"),inet_addr("100.16.0.2"),24));
    printf("PASS: USB filtering, Turkish adapter, private subnet\n");
    for(int rate:{32000,44100,48000,88200,96000,192000}){
        Mix mixer;WAVEFORMATEX format{3,2,(DWORD)rate,(DWORD)rate*8,8,32,0};mixer.configure(&format);
        int n=0,used=0;double error=0;Block block{};size_t k=0;float input[4300];
        while(n<rate*7){int frames=std::min(rate*7-n,197+int(n%1835));
            for(int i=0;i<frames;i++){
                input[i*2]=float(.7*std::sin(440.*2*pi*(i+n)/rate));input[i*2+1]=float(.45*std::sin(660.*2*pi*(i+n)/rate));
            }
            n+=frames;mixer.push((BYTE*)input,frames);
            while(mixer.pop(block)){
                for(int i=0;i<480;i++,k++){
                    double l=.7*std::sin(440.*2*pi*k/48000),r=.45*std::sin(660.*2*pi*k/48000);
                    error=std::max({error,std::abs(block[2*i]/32768.-l),std::abs(block[2*i+1]/32768.-r)});
                }
                used+=480;
            }
        }
        assert(mixer.drops==0);assert(std::abs(used+mixer.size()-7*48000)<=2);assert(error<.0013);
        printf("PASS: %d Hz | %d frames, max diff %.7f\n",rate,used+mixer.size(),error);
    }
    for(int bits:{16,24,32}){
        WAVEFORMATEX f{1,1,48000,(DWORD)(48000*bits/8),(WORD)(bits/8),(WORD)bits,0};Mix m;m.configure(&f);
        Bytes b(480*bits/8);for(int j=0;j<480;j++)b[(j+1)*bits/8-1]=0xc0;
        m.push(b.data(),480);Block out{};assert(m.pop(out));for(auto sample:out)assert(sample==-16384);
        m.push(nullptr,480);assert(m.pop(out));for(auto sample:out)assert(sample==0);
    }
    puts("PASS: mono PCM16/24/32 and silence");
}
