// GPL-3.0-or-later. Two logical endpoints, bounded camera samples, no game/SDL calls.
#pragma once
#include "MissionTemporal.hpp"
#include <algorithm>
#include <cmath>
#include <tuple>
namespace openfodder {
struct MissionVisualPlan {
    SealedMissionFrame first,second;
    double alpha=0,mapX=0,mapY=0;
    uint64_t visualNs=0,delayNs=0;
    bool ready=false;
};
inline int32_t MissionVisualFixedInteger(int32_t value) {
    const auto whole=value/65536;
    return whole-((value<0&&value%65536)?1:0);
}
template<class Birth>inline auto VisualBirthKey(const Birth& b) {
    return std::make_tuple(b.logicalTick,b.emitterSlot,b.effectSlot,b.nativeX,b.nativeY);
}
inline auto VisualNativeKey(const NativeAmiga8Frame& n) {
    return std::make_tuple(n.type,n.sheet,n.frame,n.segment,n.offset,n.columns,n.rows,n.modX,n.modY,
        n.scene,n.generation,n.slot,n.resourceGeneration,n.bytes,n.cf1,n.role,n.layout.format,
        n.layout.width,n.layout.height,n.layout.planes,n.palette,n.frameOffset,n.ownerSlot,
        n.ownerGeneration,n.ownerType,n.ownerPerson,n.ownerX,n.ownerY,n.ownerHeight);
}
inline bool SameVisualScope(const MissionFrame& a,const MissionFrame& b) {
    const auto& x=TemporalData(a);const auto& y=TemporalData(b);
    if(x.stamp.scene!=y.stamp.scene || a.classic.destination!=b.classic.destination ||
       a.classic.width!=b.classic.width || a.classic.height!=b.classic.height ||
       a.classic.stride!=b.classic.stride || x.stamp.viewWidth!=y.stamp.viewWidth ||
       x.stamp.viewHeight!=y.stamp.viewHeight || x.mapWidth!=y.mapWidth || x.mapHeight!=y.mapHeight ||
       a.orders.destinations.size()!=b.orders.destinations.size())return false;
    for(size_t i=0;i<a.orders.destinations.size();++i) {
        const auto& p=a.orders.destinations[i].initial;const auto& q=b.orders.destinations[i].initial;
        if(p.destination!=q.destination || p.indexed.width!=q.indexed.width ||
           p.indexed.height!=q.indexed.height || p.indexed.colors!=q.indexed.colors)return false;
    }
    return true;
}
inline bool SameLogicalVisualWorld(const MissionFrame& a,const MissionFrame& b) {
    const auto& x=TemporalData(a);const auto& y=TemporalData(b);
    if(*x.map!=*y.map)return false;
    size_t i=0,j=0;
    for(;;) {
        while(i<x.sprites.size()&&x.sprites[i].destination!=a.classic.destination)++i;
        while(j<y.sprites.size()&&y.sprites[j].destination!=b.classic.destination)++j;
        if(i==x.sprites.size()||j==y.sprites.size())return i==x.sprites.size()&&j==y.sprites.size();
        const auto& p=x.sprites[i].prepared;const auto& q=y.sprites[j].prepared;
        const auto& s=p.soldier;const auto& t=q.soldier;
        const auto& g=s.geometry;const auto& h=t.geometry;
        // Camera/clipped geometry and ordinal layer indices can change within
        // one logical state; source identity, pose and world anchors cannot.
        if(s.valid!=t.valid || s.segment!=t.segment ||
           p.isCursor!=q.isCursor || p.suppressCursorPixels!=q.suppressCursorPixels ||
           s.blood.valid!=t.blood.valid || s.blood.direction!=t.blood.direction ||
           VisualBirthKey(s.blood.birth)!=VisualBirthKey(t.blood.birth) ||
           s.impact.valid!=t.impact.valid || s.impact.variant!=t.impact.variant ||
           VisualBirthKey(s.impact.birth)!=VisualBirthKey(t.impact.birth) ||
           VisualNativeKey(p.nativeAmiga8)!=VisualNativeKey(q.nativeAmiga8) ||
           std::tie(s.scene,s.slot,s.generation,s.type,s.sheet,s.frame,s.animation,s.faceDirection,
                    s.direction,s.personType,s.inVehicle,s.pendingDestroy,s.xFraction,s.yFraction,s.heightFraction)!=
           std::tie(t.scene,t.slot,t.generation,t.type,t.sheet,t.frame,t.animation,t.faceDirection,
                    t.direction,t.personType,t.inVehicle,t.pendingDestroy,t.xFraction,t.yFraction,t.heightFraction) ||
           std::tie(g.spriteX,g.spriteY,g.height,g.modX,g.modY,g.columns,g.rows,g.rowsToSkip,g.xBias,g.palette,g.format)!=
           std::tie(h.spriteX,h.spriteY,h.height,h.modX,h.modY,h.columns,h.rows,h.rowsToSkip,h.xBias,h.palette,h.format) ||
           p.resource.bytes!=q.resource.bytes || p.resource.offset!=q.resource.offset ||
           p.resource.generation!=q.resource.generation || p.resource.palette!=q.resource.palette ||
           std::tie(p.resource.layout.format,p.resource.layout.width,p.resource.layout.height,p.resource.layout.planes)!=
           std::tie(q.resource.layout.format,q.resource.layout.width,q.resource.layout.height,q.resource.layout.planes) ||
           g.viewWidth!=h.viewWidth || g.viewHeight!=h.viewHeight ||
           int(g.mapX)-x.stamp.mapX!=int(h.mapX)-y.stamp.mapX ||
           int(g.mapY)-x.stamp.mapY!=int(h.mapY)-y.stamp.mapY)
            return false;
        ++i;++j;
    }
}
class MissionVisualTimeline {
    SealedMissionFrame first,last;
    std::weak_ptr<const MissionTemporalData> observedInput;
    MissionTemporalStamp observed;
    uint64_t observedInterval=0;
    std::array<MissionTemporalStamp,4> interval{},pending{};
    size_t intervalCount=0,pendingCount=0;
    void start(const SealedMissionFrame& frame) {
        first.reset();last=frame;intervalCount=0;pendingCount=1;
        pending[0]=TemporalData(*frame).stamp;
    }
    void remember(const SealedMissionFrame& frame) {
        observed=frame->temporal->stamp;observedInterval=frame->interval;observedInput=frame->temporal;
    }
public:
    std::array<SealedMissionFrame,2> endpoints() const{return {{first,last}};}
    std::array<int,4> cameraBounds() const {
        std::array<int,4> bounds{{32767,-32768,32767,-32768}};
        for(size_t n=0;n<intervalCount;++n){const auto& p=interval[n];
            bounds[0]=std::min(bounds[0],int(p.mapX));bounds[1]=std::max(bounds[1],int(p.mapX));
            bounds[2]=std::min(bounds[2],int(p.mapY));bounds[3]=std::max(bounds[3],int(p.mapY));}
        return bounds;
    }
    void reset(){first.reset();last.reset();observedInput.reset();observed={};observedInterval=0;intervalCount=pendingCount=0;}
    bool observe(const SealedMissionFrame& frame) {
        if(!frame){reset();return false;}
        try {
            const auto& data=TemporalData(*frame);const auto& stamp=data.stamp;
            if(last && stamp.scene==observed.scene && stamp.producer==observed.producer) {
                const std::weak_ptr<const MissionTemporalData> incoming=frame->temporal;
                if(frame->interval!=observedInterval || !SameVisualScope(*last,*frame) ||
                   incoming.owner_before(observedInput) || observedInput.owner_before(incoming))
                    throw std::invalid_argument("visual producer identity reused for another input");
                return bool(first); // A repeated presentation is never a clock observation.
            }
            if(!last || !SameVisualScope(*last,*frame) || observed.producer==std::numeric_limits<uint64_t>::max() ||
               MissionVisualFixedInteger(stamp.cameraX)-stamp.mapX!=MissionVisualFixedInteger(observed.cameraX)-observed.mapX ||
               MissionVisualFixedInteger(stamp.cameraY)-stamp.mapY!=MissionVisualFixedInteger(observed.cameraY)-observed.mapY ||
               stamp.producer!=observed.producer+1 || stamp.captureNs<=observed.captureNs ||
               stamp.logic<TemporalData(*last).stamp.logic || stamp.logic-TemporalData(*last).stamp.logic>1) {
                start(frame);remember(frame);return false;
            }
            const auto& current=TemporalData(*last).stamp;
            if(stamp.logic==current.logic) {
                if(!SameLogicalVisualWorld(*last,*frame) || pendingCount==pending.size()) {
                    start(frame);remember(frame);return false;
                }
                pending[pendingCount++]=stamp;
                // Do not retain this interrupt's full scene. The caller releases
                // its transient input before allowing the producer to capture again.
            } else {
                if(pendingCount==pending.size()) {start(frame);remember(frame);return false;}
                pending[pendingCount++]=stamp;
                first=last;last=frame;interval=pending;intervalCount=pendingCount;
                pendingCount=1;pending[0]=stamp;
            }
            remember(frame);return bool(first);
        } catch(const TemporalUnavailable&){reset();return false;}
        catch(...){reset();throw;}
    }
    MissionVisualPlan at(uint64_t nowNs) const {
        MissionVisualPlan plan;
        if(!first || !last || intervalCount<2)return plan;
        const auto& a=TemporalData(*first).stamp;const auto& b=TemporalData(*last).stamp;
        if(b.captureNs<=a.captureNs)return plan;
        plan.first=first;plan.second=last;plan.delayNs=b.captureNs-a.captureNs;
        const uint64_t target=nowNs>plan.delayNs ? nowNs-plan.delayNs : 0;
        plan.visualNs=std::max(a.captureNs,std::min(b.captureNs,target));
        plan.alpha=double(plan.visualNs-a.captureNs)/double(plan.delayNs);
        size_t right=1;while(right+1<intervalCount && interval[right].captureNs<plan.visualNs)++right;
        const auto& x=interval[right-1];const auto& y=interval[right];
        if(y.captureNs<=x.captureNs)return {};
        const double alpha=double(plan.visualNs-x.captureNs)/double(y.captureNs-x.captureNs);
        plan.mapX=x.mapX+(double(y.mapX)-x.mapX)*alpha;
        plan.mapY=x.mapY+(double(y.mapY)-x.mapY)*alpha;
        plan.ready=std::isfinite(plan.mapX)&&std::isfinite(plan.mapY);
        return plan;
    }
};
class MissionVisualDeadline {
    uint64_t origin=0,next=0;
    bool active=false;
public:
    void reset(){origin=next=0;active=false;}
    bool due(uint64_t nowNs) {
        if(!active || nowNs<origin){origin=next=nowNs;active=true;}
        if(nowNs<next)return false;
        // Rational 60 Hz deadlines. Missed slots are omitted, never caught up
        // by a burst of presents or by advancing the game clock.
        const uint64_t elapsed=nowNs-origin;
        if(elapsed>std::numeric_limits<uint64_t>::max()/60){reset();return false;}
        const uint64_t slot=elapsed*60/1000000000ull+1;
        if(slot>(std::numeric_limits<uint64_t>::max()-59)/1000000000ull){reset();return false;}
        const auto offset=(slot*1000000000ull+59)/60;
        if(origin>std::numeric_limits<uint64_t>::max()-offset){reset();return false;}
        next=origin+offset;
        return true;
    }
    uint64_t deadline() const{return next;}
};
} // namespace openfodder
