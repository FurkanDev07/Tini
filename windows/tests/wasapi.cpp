#include "../capture.hpp"
using namespace tini;
int main(){try{
    Com c;Model m;Timing t;MuteGuard guard;guard.start(m);Capture cap;cap.open(m);
    printf("init process=%d vol=%d\n",cap.systemWide(),guard.level.load());guard.setLevel(37);
    u64 end=now()+2300;int frames=0,peak=0;Block block;Chime meter;
    while(now()<end){guard.check();cap.collect();while(cap.mix.pop(block)){frames++;peak=std::max(peak,meter.apply(block));}cap.wait();}
    printf("audio: %d chunks %d peak %llu samplesets; jumps=%llu vol=%d reply=%d\n",frames,peak,cap.packets,cap.discontinuities,guard.level.load(),guard.reply());
    guard.finish();printf("restored=%d\n",guard.restored.load());return 0;
}catch(const Error& err){fwprintf(stderr,L"%ls\n",err.what.c_str());return 1;}catch(...){return 2;}}
