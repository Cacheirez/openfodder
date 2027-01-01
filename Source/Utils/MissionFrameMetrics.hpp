// GPL-3.0-or-later. Opt-in bounded diagnostics, never simulation input.
#pragma once
#include "MissionHDInput.hpp"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <cstring>
#include <type_traits>

namespace openfodder {
class MissionFrameMetrics {
    struct Samples {
        std::vector<uint64_t> values;
        uint64_t count=0, maximum=0, first=0;
        void add(uint64_t ns) {
            if(!count)first=ns;
            ++count;maximum=std::max(maximum,ns);
            if(values.size()<16384)values.push_back(ns);
        }
        void print(const char* name) {
            std::sort(values.begin(),values.end());
            auto percentile=[&](double p){return values.empty()?0:values[size_t(std::ceil(p*values.size()))-1];};
            std::fprintf(stderr,"\"%s\":{\"count\":%llu,\"samples\":%zu,\"first_ns\":%llu,\"max_ns\":%llu,\"p95_ns\":%llu,\"p99_ns\":%llu}",
                name,(unsigned long long)count,values.size(),(unsigned long long)first,
                (unsigned long long)maximum,(unsigned long long)percentile(.95),(unsigned long long)percentile(.99));
        }
    } seal,consume,compose;
    std::weak_ptr<const MissionFrame> previous;
    size_t inputPeak=0,sharedPeak=0,resolvedArtPeak=0,outputPeak=0,texturePayloadPeak=0;
    uint64_t sealed=0,retainedBetweenCalls=0;
    bool active=false,incomplete=false;
    MissionFrameMetrics() {
        const auto* value=std::getenv("OPENFODDER_H4_METRICS");
        active=value && std::strcmp(value,"1")==0;
    }
public:
    static MissionFrameMetrics& get(){static MissionFrameMetrics value;return value;}
    uint64_t now() const {
        return active?uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count()):0;
    }
    void recordSeal(const SealedMissionFrame& frame,const MissionHDInput& input,uint64_t start) noexcept {
        if(!active || incomplete)return;
        try {
        seal.add(now()-start);
        if(!previous.expired())++retainedBetweenCalls;
        previous=frame;
        if(!frame)return;
        ++sealed;
        size_t owned=sizeof(MissionFrame)+sizeof(MissionHDInput)+
            frame->classic.pixels.capacity()*sizeof(uint32_t)+
            frame->orders.layers.capacity()*sizeof(MissionLayer)+
            frame->orders.destinations.capacity()*sizeof(MissionLayerDestination)+input.art.capacity()*sizeof(MissionArtCommand);
        for(const auto& command:input.art)owned+=command.key.capacity()+1;
        size_t shared=0;std::set<const void*> seen;
        auto bytes=[&](const auto& ptr){
            if(ptr && seen.insert(ptr.get()).second)
                shared+=sizeof(*ptr)+ptr->capacity()*sizeof(typename std::decay<decltype(*ptr)>::type::value_type);
        };
        for(const auto& d:frame->orders.destinations){bytes(d.initial.indexed.indices);bytes(d.initial.backing.pixels);bytes(d.saved.pixels);}
        if(frame->temporal) {
            owned+=sizeof(MissionTemporalData)+frame->temporal->sprites.capacity()*sizeof(MissionTemporalSprite);
            bytes(frame->temporal->map);
            for(const auto& s:frame->temporal->sprites){bytes(s.prepared.resource.bytes);bytes(s.prepared.nativeAmiga8.bytes);}
        }
        for(const auto& l:frame->orders.layers){
            owned+=l.pixels.writes.capacity()*sizeof(IndexedWrite)+l.terrain.tiles.capacity()*sizeof(TerrainTile);
            bytes(l.terrain.base);bytes(l.terrain.sub);bytes(l.sidebar.pixels);bytes(l.soldier.resource.bytes);bytes(l.soldier.nativeAmiga8.bytes);
            if(l.pose && seen.insert(l.pose.get()).second){
                shared+=sizeof(SoldierPose)+l.pose->indices.capacity();bytes(l.pose->origin.resource.bytes);
            }
        }
        size_t artBytes=0;
        auto artwork=[&](const std::shared_ptr<const std::vector<uint32_t>>& ptr){
            if(ptr && seen.insert(ptr.get()).second)artBytes+=ptr->capacity()*sizeof(uint32_t);
        };
        for(const auto& command:input.art){artwork(command.asset.pixels);artwork(command.asset.groundShadow.pixels);}
        artwork(input.terrain.pixels);
        resolvedArtPeak=std::max(resolvedArtPeak,artBytes);
        inputPeak=std::max(inputPeak,owned);sharedPeak=std::max(sharedPeak,shared);
        }catch(...){incomplete=true;}
    }
    void recordConsume(uint64_t start) noexcept {
        if(active && !incomplete)try{consume.add(now()-start);}catch(...){incomplete=true;}
    }
    void recordComposition(const OrderedSoldierFrame& frame,uint64_t start) noexcept {
        if(!active || incomplete)return;
        try {
        compose.add(now()-start);
        size_t pixels=0;for(const auto& cell:frame.cells)pixels+=cell.second.capacity()*sizeof(uint32_t);
        const size_t background=frame.background.pixels.capacity()*sizeof(uint32_t);
        outputPeak=std::max(outputPeak,background+pixels);
        texturePayloadPeak=std::max(texturePayloadPeak,frame.background.width*frame.background.height*4+pixels);
        }catch(...){incomplete=true;}
    }
    ~MissionFrameMetrics() {
        if(!active)return;
        std::fprintf(stderr,"H4_SEALED_METRICS: {\"incomplete\":%d,\"sealed\":%llu,\"retained_between_calls\":%llu,\"retained_at_exit\":%d,\"input_owned_peak_bytes\":%zu,\"input_shared_peak_bytes\":%zu,\"resolved_art_payload_peak_bytes\":%zu,\"output_pixel_peak_bytes\":%zu,\"sdl_texture_payload_peak_bytes\":%zu,",
            incomplete,(unsigned long long)sealed,(unsigned long long)retainedBetweenCalls,!previous.expired(),inputPeak,sharedPeak,resolvedArtPeak,outputPeak,texturePayloadPeak);
        seal.print("seal");std::fprintf(stderr,",");consume.print("consume");std::fprintf(stderr,",");compose.print("compose");std::fprintf(stderr,"}\n");
    }
};
} // namespace openfodder
