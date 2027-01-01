// Bounded diagnostic recorder only; synthetic records, no game/resource claim.
#include "scr60_scroll_trace.hpp"
#include <thread>
int main(int argc,char** argv){
    if(argc!=2 && argc!=3)return 2;
#ifdef _WIN32
    _putenv_s("SCR60_SCROLL_TRACE_DIR",argv[1]);
#else
    setenv("SCR60_SCROLL_TRACE_DIR",argv[1],1);
#endif
    std::atomic<unsigned> ready{0};std::atomic<bool> go{false};
    const bool closeRace=argc==3;
    auto write=[&](unsigned start){for(unsigned n=0;n<35000;++n){
        if(closeRace && n==1){++ready;while(!go.load())std::this_thread::yield();}
        scr60trace::Entry e;e.kind=5;e.ns=scr60trace::now();e.logic=start+n;e.a=1;scr60trace::add(e);
    }};
    std::thread first(write,0),second(write,35000);
    if(closeRace){while(ready.load()!=2)std::this_thread::yield();go.store(true);scr60trace::recorder().close();}
    first.join();second.join();
    scr60trace::recorder().map(1,"synthetic_fixture","buffer-test",std::string(64,'a'));
    return 0;
}
