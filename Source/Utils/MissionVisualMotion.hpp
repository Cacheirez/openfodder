// GPL-3.0-or-later. Qualified HD translations only; native poses/height stay discrete.
#pragma once
#include "MissionTemporal.hpp"
#include <map>
#include <tuple>
#include <functional>
#include <cmath>
namespace openfodder {
using MissionMotionIdentity=std::tuple<uint64_t,size_t,uint64_t>;
inline MissionMotionIdentity MissionMotionKey(const PreparedSpriteDraw& p){
    return {p.soldier.scene,p.soldier.slot,p.soldier.generation};
}
using MissionMotionMap=std::map<MissionMotionIdentity,std::pair<double,double>>;
inline MissionMotionMap PrepareMissionVisualMotion(const MissionFrame& a,const MissionFrame& b,
        int mapX,int mapY,double alpha,unsigned density,
        const std::function<bool(const PreparedSpriteDraw&)>& modern){
    MissionMotionMap result;
    if(!std::isfinite(alpha) || alpha<0 || alpha>1 || (density!=8 && density!=12))throw std::invalid_argument("visual motion parameters");
    if(alpha==0 || alpha==1)return result;
    const auto& first=TemporalData(a);const auto& second=TemporalData(b);
    std::map<MissionMotionIdentity,const MissionTemporalSprite*> later;
    std::map<MissionMotionIdentity,size_t> earlierCount;
    for(const auto& raw:second.sprites)if(raw.destination==b.classic.destination){
        const auto key=MissionMotionKey(raw.prepared);
        if(later.count(key))later[key]=nullptr;else later[key]=&raw;
    }
    for(const auto& raw:first.sprites)if(raw.destination==a.classic.destination)++earlierCount[MissionMotionKey(raw.prepared)];
    auto counterpart=[&](const MissionTemporalSprite& raw)->const MissionTemporalSprite*{
        const auto key=MissionMotionKey(raw.prepared);const auto found=later.find(key);
        return earlierCount[key]==1 && found!=later.end()?found->second:nullptr;
    };
    auto full=[&](const MissionTemporalSprite& raw,int dx,int dy){
        const auto p=ProjectMissionVisualSprite(a,raw,mapX,mapY);const auto& g=p.soldier.geometry;const auto& d=p.draw;
        if(!d.visible || d.sourceOffset || g.rowsToSkip || d.rows!=g.rows || !modern(p))return false;
        const int width=g.format==SpriteDrawFormat::Amiga8?(g.columns-1)*16:g.columns;
        const auto registers=PrepareSpriteRasterRegisters(d,p.resource.layout,a.classic.width);
        if(registers.columns*(g.format==SpriteDrawFormat::Amiga8?8:2)!=width)return false;
        const int margin=std::max(std::abs(dx),std::abs(dy))+1;
        const int right=std::min(int(a.classic.width),int(g.viewWidth)+32);
        const int bottom=std::min(int(a.classic.height),int(g.viewHeight)+32);
        return d.x>=16+margin && d.y>=16+margin && d.x+width<=right-margin && d.y+d.rows<=bottom-margin;
    };
    for(const auto& body:first.sprites){
        if(body.destination!=a.classic.destination)continue;
        const auto& p=body.prepared;const auto& s=p.soldier;const auto& g=s.geometry;
        if((s.type!=0 && s.type!=5 && s.type!=36) || s.animation || s.sheet<0 || s.sheet>7 ||
           s.inVehicle || s.pendingDestroy || g.height || g.rowsToSkip || s.heightFraction)continue;
        const auto* other=counterpart(body);if(!other)continue;
        const auto& t=other->prepared.soldier;const auto& h=t.geometry;
        if(t.type!=s.type || t.personType!=s.personType || t.animation || t.sheet<0 || t.sheet>7 ||
           t.inVehicle || t.pendingDestroy || h.height || h.rowsToSkip || t.heightFraction)continue;
        const int dx=int(h.spriteX)-g.spriteX,dy=int(h.spriteY)-g.spriteY;
        if((!dx&&!dy) || std::abs(dx)>16 || std::abs(dy)>16 || !full(body,dx,dy))continue;
        std::vector<MissionMotionIdentity> shadows;bool compatible=true;
        for(const auto& shadow:first.sprites){
            if(shadow.destination!=a.classic.destination)continue;
            const auto& n=shadow.prepared.nativeAmiga8;
            if(!n.cf1 || (n.role!=3 && n.role!=4) || n.ownerSlot!=s.slot || n.ownerGeneration!=s.generation)continue;
            const auto* target=counterpart(shadow);
            if(!target){compatible=false;break;}
            const auto& q=target->prepared;const auto& owner=q.nativeAmiga8;
            const auto& before=shadow.prepared.soldier.geometry;const auto& after=q.soldier.geometry;
            if(owner.role!=n.role || owner.ownerSlot!=n.ownerSlot || owner.ownerGeneration!=n.ownerGeneration ||
               n.ownerHeight || owner.ownerHeight || after.height!=before.height ||
               int(after.spriteX)-before.spriteX!=dx || int(after.spriteY)-before.spriteY!=dy ||
               !full(shadow,dx,dy)){compatible=false;break;}
            shadows.push_back(MissionMotionKey(shadow.prepared));
        }
        if(!compatible)continue; // Independent body/shadow freeze together.
        const std::pair<double,double> shift{std::round(dx*alpha*density)/density,std::round(dy*alpha*density)/density};
        result[MissionMotionKey(p)]=shift;
        for(const auto& key:shadows)result[key]=shift;
    }
    return result;
}
} // namespace openfodder
