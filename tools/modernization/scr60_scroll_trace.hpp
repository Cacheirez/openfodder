// Private diagnostic only. Never included by production Source or CMake.
// Record buffer bounded below 8 MiB; no per-frame file writes or resource leases.
#pragma once
#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <string>
#include <cstdint>
#include <atomic>
#include <new>
namespace scr60trace {
inline uint64_t now(){return uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(
    std::chrono::steady_clock::now().time_since_epoch()).count());}
struct Entry {
    uint64_t ns=0,duration=0,epoch=0,scene=0,publication=0,producer=0,logic=0;
    double alpha=0,x=0,y=0,a=0,b=0;
    unsigned kind=0;
};
struct MapEntry {uint64_t ns=0,scene=0;char edition[48]{},name[48]{},sha[65]{};};
class Recorder {
    std::atomic<bool> closing{false};
    std::mutex mutex;
    std::array<Entry,65536> entries{};
    std::array<MapEntry,16> maps{};
    size_t count=0,mapCount=0,dropped=0,mapDropped=0;
    uint64_t writeNs=0,writeMaxNs=0;
    std::string directory;
public:
    Recorder(){const char* path=std::getenv("SCR60_SCROLL_TRACE_DIR");if(path)directory=path;}
    void add(Entry entry){
        if(closing.load(std::memory_order_acquire) || directory.empty())return;
        const auto begin=now();
        std::lock_guard<std::mutex> lock(mutex);
        if(closing.load(std::memory_order_relaxed))return;
        if(count<entries.size())entries[count++]=entry;else ++dropped;
        const auto cost=now()-begin;writeNs+=cost;if(cost>writeMaxNs)writeMaxNs=cost;
    }
    void map(uint64_t scene,const std::string& edition,const std::string& name,const std::string& sha){
        if(closing.load(std::memory_order_acquire) || directory.empty())return;
        std::lock_guard<std::mutex> lock(mutex);
        if(closing.load(std::memory_order_relaxed))return;
        if(mapCount==maps.size()){++mapDropped;return;}
        auto& m=maps[mapCount++];m.ns=now();m.scene=scene;
        std::snprintf(m.edition,sizeof(m.edition),"%s",edition.c_str());
        std::snprintf(m.name,sizeof(m.name),"%s",name.c_str());
        std::snprintf(m.sha,sizeof(m.sha),"%s",sha.c_str());
    }
    void close(){
        const auto closedAt=now();
        if(closing.exchange(true,std::memory_order_acq_rel) || directory.empty())return;
        std::lock_guard<std::mutex> lock(mutex);
        FILE* file=std::fopen((directory+"/scroll.csv").c_str(),"wx");
        if(!file){std::fprintf(stderr,"SCR60_TRACE: cannot create new scroll.csv; no trace PASS\n");return;}
        std::fprintf(file,"kind,ns,duration_ns,epoch,scene,publication,producer,logic,alpha,x,y,a,b\n");
        for(size_t n=0;n<count;++n){const auto& e=entries[n];
            std::fprintf(file,"%u,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%.9f,%.9f,%.9f,%.9f,%.9f\n",e.kind,
                (unsigned long long)e.ns,(unsigned long long)e.duration,(unsigned long long)e.epoch,
                (unsigned long long)e.scene,(unsigned long long)e.publication,(unsigned long long)e.producer,
                (unsigned long long)e.logic,e.alpha,e.x,e.y,e.a,e.b);
        }
        const bool csvOK=std::fclose(file)==0;
        file=std::fopen((directory+"/maps.csv").c_str(),"wx");
        bool mapsOK=false;
        if(file){
            std::fprintf(file,"ns,scene,edition,map,decoded_map_sha256\n");
            for(size_t n=0;n<mapCount;++n){const auto& m=maps[n];std::fprintf(file,"%llu,%llu,%s,%s,%s\n",
                (unsigned long long)m.ns,(unsigned long long)m.scene,m.edition,m.name,m.sha);}
            mapsOK=std::fclose(file)==0;
        }
        file=std::fopen((directory+"/trace-summary.json").c_str(),"wx");
        if(file){std::fprintf(file,"{\"schema\":2,\"records\":%zu,\"dropped\":%zu,\"maps\":%zu,\"maps_dropped\":%zu,\"buffer_bytes\":%zu,\"internal_write_ns\":%llu,\"internal_write_max_ns\":%llu,\"closed_at_ns\":%llu,\"shutdown_tail_may_be_unobserved\":true,\"files_closed_ok\":%s}\n",
            count,dropped,mapCount,mapDropped,sizeof(*this),(unsigned long long)writeNs,
            (unsigned long long)writeMaxNs,(unsigned long long)closedAt,csvOK&&mapsOK?"true":"false");std::fclose(file);}
    }
};
static_assert(sizeof(Recorder)<8u*1024u*1024u,"Bound diagnostic memory");
inline Recorder& recorder(){
    // exit() can originate on the native worker while SDL still unwinds. Keep
    // the bounded storage/mutex alive until process termination, close once,
    // and reject late writers instead of destroying an object they may enter.
    alignas(Recorder) static unsigned char storage[sizeof(Recorder)];
    static Recorder* const value=new (storage) Recorder;
    static const int hook=std::atexit([]{value->close();});(void)hook;
    return *value;
}
inline void add(Entry e){recorder().add(e);}
struct Span {unsigned kind;uint64_t begin;~Span(){Entry e;e.kind=kind;e.ns=now();e.duration=e.ns-begin;add(e);}};
} // namespace scr60trace
