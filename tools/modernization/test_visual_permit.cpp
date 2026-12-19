// GPL-3.0-or-later. Publication epoch, bounded age, lineage and capture lifetime.
#include "Utils/MissionVisualPermit.hpp"
#include <iostream>
using namespace openfodder;
static void require(bool b,const char* why){if(!b)throw std::runtime_error(why);}
static auto destination=std::make_shared<const PresentationDestination>();
static auto map=std::make_shared<const std::vector<uint8_t>>(96+46*36*2);
static SealedMissionFrame frame(uint64_t producer,uint64_t logic,uint64_t ms){
    auto f=std::make_shared<MissionFrame>();f->interval=producer;
    f->classic.destination=destination;f->classic.width=f->classic.stride=352;f->classic.height=364;
    f->classic.pixels.resize(352*364);
    MissionLayerDestination palette;palette.initial.destination=destination;
    f->orders.destinations.push_back(palette);
    auto t=std::make_shared<MissionTemporalData>();f->temporal=t;t->lease=TryTemporalCaptureLease();
    require(bool(t->lease),"capture lease exhausted");t->map=map;t->hasTerrain=true;t->interval=f->interval;
    t->stamp.scene=1;t->stamp.producer=producer;t->stamp.logic=logic;t->stamp.captureNs=1000000000+ms*1000000;
    t->stamp.viewWidth=288;t->stamp.viewHeight=225;return f;
}
int main(){try{
    auto a=frame(1,0,0),b=frame(4,1,60),c=frame(5,1,80);
    MissionVisualPlan plan;plan.first=a;plan.second=b;plan.ready=true;plan.delayNs=60000000;
    plan.alpha=.5;plan.visualNs=1030000000;plan.mapX=20.5;plan.mapY=8.25;
    auto permit=PrepareMissionVisualPermit(plan,*c,7,1100000000);
    require(permit.valid&&permit.firstInterval==1&&permit.secondInterval==4&&permit.parent.interval==5,"endpoint relabel or absent permit");
    auto current=std::make_shared<MissionVisualScope>(VisualScopeFor(*c));c.reset();
    require(MissionVisualPermitCurrent(permit,current,7,1100000000),"current native parent rejected");
    auto d=frame(6,2,100);current=std::make_shared<MissionVisualScope>(VisualScopeFor(*d));d.reset();
    require(MissionVisualPermitCurrent(permit,current,7,1110000000),"one IRQ in flight rejected");
    MissionVisualGate gate;gate.publish(current);
    require(MissionVisualPermitCurrent(permit,gate.snapshot(),7,1110000000),"gate lost current scope");
    gate.invalidate();require(!MissionVisualPermitCurrent(permit,gate.snapshot(),7,1110000000),"destroyed/inactive gate remained live");
    size_t rejected=0;
    auto deny=[&](auto scope,uint64_t epoch=7,uint64_t now=1110000000){require(!MissionVisualPermitCurrent(permit,scope,epoch,now),"invalid scope published");++rejected;};
    deny(current,8);deny(current,7,1099999999);deny(current,7,1180000001);
    deny(std::shared_ptr<const MissionVisualScope>{});
    for(int change=0;change<9;++change){auto bad=std::make_shared<MissionVisualScope>(*current);
        if(change==0)++bad->stamp.scene;if(change==1)bad->destination=std::make_shared<const PresentationDestination>();
        if(change==2)++bad->width;if(change==3)++bad->stamp.producer;
        if(change==4)++bad->stamp.logic;if(change==5)bad->stamp.captureNs=1000000000;
        if(change==6)bad->interval=permit.parent.interval;
        if(change==7)bad->stamp.captureNs=1120000000;
        if(change==8)bad->colors[17]=0x123456;
        deny(bad);
    }
    auto same=std::make_shared<MissionVisualScope>(permit.parent);++same->interval;deny(same);
    same=std::make_shared<MissionVisualScope>(permit.parent);++same->stamp.mapX;deny(same);
    c=frame(5,1,80);require(!PrepareMissionVisualPermit(plan,*c,7,1180000001).valid,"expired permit issued");
    auto paletteChange=std::make_shared<MissionFrame>(*c);paletteChange->orders.destinations[0].initial.indexed.colors[17]=0x123456;
    require(!PrepareMissionVisualPermit(plan,*paletteChange,7,1100000000).valid,"different native parent palette admitted");paletteChange.reset();
    auto missingPalette=std::make_shared<MissionFrame>(*c);missingPalette->orders.destinations.clear();bool missingRejected=false;
    try{VisualScopeFor(*missingPalette);}catch(const std::invalid_argument&){missingRejected=true;}
    require(missingRejected,"unverifiable palette admitted");missingPalette.reset();
    auto duplicatePalette=std::make_shared<MissionFrame>(*c);duplicatePalette->orders.destinations.push_back(duplicatePalette->orders.destinations.front());
    bool duplicateRejected=false;try{VisualScopeFor(*duplicatePalette);}catch(const std::invalid_argument&){duplicateRejected=true;}
    require(duplicateRejected,"ambiguous palette admitted");duplicatePalette.reset();
    require(!PrepareMissionVisualPermit(plan,*c,0,1100000000).valid,"missing window epoch accepted");
    auto padded=std::make_shared<MissionFrame>(*c);padded->classic.stride=360;padded->classic.pixels.resize(360*364);
    bool layoutUnavailable=false;try{VisualScopeFor(*padded);}catch(const TemporalUnavailable&){layoutUnavailable=true;}
    require(layoutUnavailable,"valid padded layout classified as corrupt");padded.reset();
    auto broken=plan;broken.alpha=std::numeric_limits<double>::quiet_NaN();bool real=false;
    try{PrepareMissionVisualPermit(broken,*c,7,1100000000);}catch(const std::invalid_argument&){real=true;}
    require(real,"invalid plan hidden as unavailable");c.reset();
    c=frame(5,1,1000);require(!PrepareMissionVisualPermit(plan,*c,7,2000000000).valid,"suspended pair revived");c.reset();
    plan={};a.reset();b.reset();broken={};
    auto first=TryTemporalCaptureLease(),second=TryTemporalCaptureLease(),third=TryTemporalCaptureLease();
    require(first&&second&&third,"permit retained capture leases");
    std::cout<<"PASS visual permit: explicit endpoint/native identities, epoch/age/scene checks="<<rejected<<", three leases released\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL visual permit: "<<e.what()<<'\n';return 1;}}
