// GPL-3.0-or-later. Explicit permission for older visual endpoints; never a relabelled frame.
#pragma once
#include "MissionVisualTimeline.hpp"
namespace openfodder {
struct MissionVisualScope {
    MissionTemporalStamp stamp;
    uint64_t interval=0;
    PresentationDestinationId destination;
    size_t width=0,height=0,stride=0;
    std::array<uint32_t,255> colors{};
};
inline MissionVisualScope VisualScopeFor(const MissionFrame& frame) {
    const auto& t=TemporalData(frame);const auto& c=frame.classic;
    if(!c.destination||!c.width||!c.height||c.stride<c.width||
       c.pixels.size()/c.height!=c.stride||c.pixels.size()%c.height!=0||t.stamp.viewWidth<=0||t.stamp.viewHeight<=0)
        throw std::invalid_argument("visual scope extent");
    if(c.width>4096||c.height>4096||c.stride!=c.width)throw TemporalUnavailable("visual-scope-layout-not-qualified");
    MissionVisualScope scope{t.stamp,frame.interval,c.destination,c.width,c.height,c.stride};
    bool found=false;
    for(const auto& destination:frame.orders.destinations)if(destination.initial.destination==c.destination){
        if(found)throw std::invalid_argument("visual scope duplicate palette destination");
        scope.colors=destination.initial.indexed.colors;found=true;
    }
    if(!found)throw std::invalid_argument("visual scope missing palette destination");
    return scope;
}
inline bool SameVisualScopeExtent(const MissionVisualScope& a,const MissionVisualScope& b) {
    return a.destination==b.destination&&a.width==b.width&&a.height==b.height&&a.stride==b.stride&&
        a.stamp.scene==b.stamp.scene&&a.stamp.viewWidth==b.stamp.viewWidth&&a.stamp.viewHeight==b.stamp.viewHeight&&
        a.colors==b.colors;
}
class MissionVisualGate {
    std::shared_ptr<const MissionVisualScope> current;
public:
    MissionVisualGate()=default;
    MissionVisualGate(const MissionVisualGate&)=delete;
    MissionVisualGate& operator=(const MissionVisualGate&)=delete;
    void publish(const std::shared_ptr<const MissionVisualScope>& scope){std::atomic_store(&current,scope);}
    void invalidate(){publish({});}
    std::shared_ptr<const MissionVisualScope> snapshot() const{return std::atomic_load(&current);}
};
inline auto VisualStampKey(const MissionTemporalStamp& s) {
    return std::make_tuple(s.scene,s.logic,s.producer,s.captureNs,s.cameraX,s.cameraY,
        s.nativeLogic,s.nativeInterrupt,s.mapX,s.mapY,s.viewWidth,s.viewHeight);
}
struct MissionVisualPermit {
    MissionVisualScope parent;
    MissionTemporalStamp first,second;
    uint64_t firstInterval=0,secondInterval=0,windowEpoch=0,issuedNs=0,expiresNs=0;
    uint64_t visualNs=0;
    double mapX=0,mapY=0,alpha=0;
    bool valid=false;
    const char* unavailable="visual-no-pair";
};
inline MissionVisualPermit PrepareMissionVisualPermitForScope(const MissionVisualPlan& plan,
        const MissionVisualScope& parent,uint64_t windowEpoch,uint64_t nowNs) {
    MissionVisualPermit permit;
    if(!plan.ready||!plan.first||!plan.second)return permit;
    const auto a=VisualScopeFor(*plan.first),b=VisualScopeFor(*plan.second);
    if(!SameVisualScope(*plan.first,*plan.second)||
       !SameVisualScopeExtent(a,b)||!SameVisualScopeExtent(b,parent)){
        permit.unavailable="visual-scope-changed";return permit;
    }
    if(a.stamp.logic==std::numeric_limits<uint64_t>::max()||b.stamp.logic!=a.stamp.logic+1||
       b.stamp.producer<=a.stamp.producer||b.stamp.producer-a.stamp.producer>3||
       parent.stamp.logic!=b.stamp.logic||parent.stamp.producer<b.stamp.producer||
       parent.stamp.producer-b.stamp.producer>2||parent.stamp.captureNs<b.stamp.captureNs||
       b.stamp.captureNs<=a.stamp.captureNs){permit.unavailable="visual-lineage-gap";return permit;}
    const uint64_t period=b.stamp.captureNs-a.stamp.captureNs;
    // A suspended/blocked desktop cannot turn a very old pair into a new one.
    // This is a conservative presentation limit, not a game-clock adjustment.
    if(period>250000000ull||parent.stamp.captureNs-b.stamp.captureNs>period||
       b.stamp.captureNs>std::numeric_limits<uint64_t>::max()-2*period||
       nowNs<parent.stamp.captureNs||nowNs>b.stamp.captureNs+2*period||!windowEpoch){
        permit.unavailable="visual-expired-or-clock-gap";return permit;
    }
    if(!std::isfinite(plan.alpha)||!std::isfinite(plan.mapX)||!std::isfinite(plan.mapY)||
       plan.alpha<0||plan.alpha>1||plan.delayNs!=period||
       plan.visualNs<a.stamp.captureNs||plan.visualNs>b.stamp.captureNs)
        throw std::invalid_argument("visual plan time/coordinates");
    permit.parent=parent;permit.first=a.stamp;permit.second=b.stamp;
    permit.firstInterval=a.interval;permit.secondInterval=b.interval;permit.windowEpoch=windowEpoch;
    permit.issuedNs=nowNs;permit.expiresNs=b.stamp.captureNs+2*period;permit.visualNs=plan.visualNs;
    permit.mapX=plan.mapX;permit.mapY=plan.mapY;permit.alpha=plan.alpha;
    permit.valid=true;permit.unavailable=nullptr;return permit;
}
inline MissionVisualPermit PrepareMissionVisualPermit(const MissionVisualPlan& plan,
        const MissionFrame& native,uint64_t windowEpoch,uint64_t nowNs) {
    if(!plan.ready || !plan.first || !plan.second)return {};
    if(plan.ready && plan.second && !SameVisualScope(*plan.second,native)){
        MissionVisualPermit unavailable;unavailable.unavailable="visual-scope-changed";return unavailable;
    }
    return PrepareMissionVisualPermitForScope(plan,VisualScopeFor(native),windowEpoch,nowNs);
}
inline bool MissionVisualPermitCurrent(const MissionVisualPermit& permit,
        const std::shared_ptr<const MissionVisualScope>& current,uint64_t windowEpoch,uint64_t nowNs) {
    if(!permit.valid||!current||windowEpoch!=permit.windowEpoch||nowNs<permit.issuedNs||nowNs>permit.expiresNs||
       !SameVisualScopeExtent(permit.parent,*current))return false;
    const auto& a=permit.parent;const auto& b=*current;
    if(b.stamp.captureNs>nowNs)return false;
    if(b.stamp.producer<a.stamp.producer||b.stamp.producer-a.stamp.producer>1)return false;
    if(b.stamp.producer==a.stamp.producer)
        return b.interval==a.interval&&VisualStampKey(b.stamp)==VisualStampKey(a.stamp);
    // One IRQ can complete while the main thread prepares an owned image. It
    // cannot change scene/destination, skip captures or move the logical clock
    // by more than one. Endpoints keep their own producer/interval identities.
    return b.interval>a.interval&&b.stamp.captureNs>a.stamp.captureNs&&
        b.stamp.captureNs-a.stamp.captureNs<=permit.second.captureNs-permit.first.captureNs&&
        b.stamp.logic>=a.stamp.logic&&b.stamp.logic-a.stamp.logic<=1;
}
} // namespace openfodder
