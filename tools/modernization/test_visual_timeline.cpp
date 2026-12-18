// GPL-3.0-or-later. Logical versus interrupt cadence, bounded lifetime and deadlines.
#include "Utils/MissionVisualTimeline.hpp"
#include <iostream>
using namespace openfodder;
static void require(bool b,const char* why){if(!b)throw std::runtime_error(why);}
static auto destination=std::make_shared<const PresentationDestination>();
static auto mapBytes=std::make_shared<const std::vector<uint8_t>>(96+46*36*2);
static SealedMissionFrame frame(uint64_t producer,uint64_t logic,uint64_t ms,int x,int y=0) {
    auto f=std::make_shared<MissionFrame>();f->interval=producer;
    f->classic.destination=destination;f->classic.width=352;f->classic.height=364;f->classic.stride=352;
    auto t=std::make_shared<MissionTemporalData>();f->temporal=t;t->lease=TryTemporalCaptureLease();
    require(bool(t->lease),"three input leases exhausted");
    t->stamp.scene=1;t->stamp.producer=producer;t->stamp.logic=logic;t->stamp.captureNs=1000000000+ms*1000000;
    t->stamp.mapX=x;t->stamp.mapY=y;t->stamp.viewWidth=288;t->stamp.viewHeight=225;
    t->stamp.cameraX=x*65536;t->stamp.cameraY=y*65536;
    t->interval=f->interval;t->map=mapBytes;t->mapWidth=46;t->mapHeight=36;t->hasTerrain=true;
    return f;
}
int main(){try{
    MissionVisualTimeline timeline;
    auto a=frame(1,0,0,16);require(!timeline.observe(a),"first state formed pair");a.reset();
    auto c=frame(2,0,20,20);require(!timeline.observe(c),"interrupt created a logical state");c.reset();
    c=frame(3,0,40,22,3);require(!timeline.observe(c),"interrupt created a logical state");c.reset();
    auto b=frame(4,1,60,28,8);require(timeline.observe(b),"logical pair absent");
    for(int i=0;i<5;++i)require(timeline.observe(b),"repeat lost logical pair");b.reset();
    auto p=timeline.at(1090000000ull);require(p.ready && p.delayNs==60000000 && p.alpha==.5,"logical delay/alpha");
    require(p.mapX==21 && p.mapY==1.5,"camera lost real 20 ms samples");p={};
    c=frame(5,1,80,30,9);require(timeline.observe(c),"same logical state lost pair");c.reset();
    c=frame(6,1,100,32,10);require(timeline.observe(c),"same logical state lost pair");c.reset();
    b=frame(7,2,120,34,11);require(timeline.observe(b),"next logical interval absent");b.reset();
    p=timeline.at(1180000000ull);require(p.ready && p.alpha==1 && p.mapX==34 && p.mapY==11,"known endpoint/extrapolation");p={};
    c=frame(9,3,140,38);require(!timeline.observe(c),"producer gap not reset");c.reset();
    require(!timeline.at(1200000000).ready,"discontinuous history still rendered");timeline.reset();
    // Same producer id attached to another input is a real error.
    a=frame(1,0,0,16);timeline.observe(a);a.reset();b=frame(1,0,0,16);
    bool rejected=false;try{timeline.observe(b);}catch(const std::invalid_argument&){rejected=true;}
    require(rejected,"reused producer identity accepted");b.reset();
    require(!timeline.at(1200000000).ready,"lineage error retained history");
    // A forged destination cannot borrow another publication's temporal input.
    a=frame(1,0,0,16);timeline.observe(a);
    auto forged=std::make_shared<MissionFrame>(*a);
    forged->classic.destination=std::make_shared<const PresentationDestination>();
    rejected=false;try{timeline.observe(forged);}catch(const std::invalid_argument&){rejected=true;}
    require(rejected,"duplicate producer changed destination");forged.reset();a.reset();
    // Missing capture is legitimate unavailability; allocation failure is a real
    // error. Both release all retained endpoints before returning to native.
    a=frame(1,0,0,16);timeline.observe(a);a.reset();
    auto unavailable=std::make_shared<MissionFrame>();
    require(!timeline.observe(unavailable),"missing capture created pair");
    unavailable->temporalAllocationFailed=true;rejected=false;
    try{timeline.observe(unavailable);}catch(const std::bad_alloc&){rejected=true;}
    require(rejected,"allocation failure hidden as missing pair");unavailable.reset();
    // Scene, dimensions, clock reversal and jumps in logical time restart the
    // pair. Observed camera samples alone never consume another full lease.
    for(int discontinuity=0;discontinuity<4;++discontinuity){
        a=frame(1,0,0,16);timeline.observe(a);a.reset();
        auto changed=std::const_pointer_cast<MissionFrame>(frame(2,1,20,20));
        auto temporal=std::const_pointer_cast<MissionTemporalData>(changed->temporal);
        if(discontinuity==0)++temporal->stamp.scene;
        if(discontinuity==1)++changed->classic.width;
        if(discontinuity==2)temporal->stamp.captureNs=999999999;
        if(discontinuity==3)temporal->stamp.logic=2;
        require(!timeline.observe(changed),"discontinuity created visual pair");
        changed.reset();temporal.reset();timeline.reset();
    }
    a=frame(1,0,0,16);timeline.observe(a);a.reset();
    for(uint64_t i=2;i<=5;++i){c=frame(i,0,i*20,20);timeline.observe(c);c.reset();}
    require(!timeline.at(1300000000).ready,"camera capacity created logical pair");
    timeline.reset();
    a=frame(1,0,0,16);timeline.observe(a);a.reset();c=frame(2,0,20,20);
    std::const_pointer_cast<MissionTemporalData>(c->temporal)->stamp.cameraX=19*65536;
    require(!timeline.observe(c),"logical/drawn camera lag formed pair");c.reset();timeline.reset();
    require(MissionVisualFixedInteger(-1)==-1&&MissionVisualFixedInteger(-65536)==-1,"signed fixed camera integer");
    // Frozen presentation metadata can change without changing position/pose.
    // These are discontinuities too: never reuse an old shadow owner, layout or
    // birth choice merely because the logical serial happens to match.
    a=frame(1,0,0,16);b=frame(2,0,20,16);
    auto ta=std::const_pointer_cast<MissionTemporalData>(a->temporal);
    auto tb=std::const_pointer_cast<MissionTemporalData>(b->temporal);
    ta->sprites.resize(1);ta->sprites.front().destination=destination;tb->sprites=ta->sprites;
    require(SameLogicalVisualWorld(*a,*b),"identical frozen world rejected");
    for(int change=0;change<8;++change){
        tb->sprites=ta->sprites;auto& p=tb->sprites.front().prepared;
        if(change==0)++p.resource.layout.planes;
        if(change==1)++p.soldier.segment;
        if(change==2)p.soldier.blood.direction=blood_direction::Direction::Left;
        if(change==3)p.soldier.impact.variant=impact_variant::Variant::B;
        if(change==4)++p.nativeAmiga8.ownerGeneration;
        if(change==5)++p.nativeAmiga8.ownerHeight;
        if(change==6)++p.soldier.geometry.mapX;
        if(change==7)tb->sprites.front().destination=std::make_shared<const PresentationDestination>();
        require(!SameLogicalVisualWorld(*a,*b),"changed frozen world accepted");
    }
    tb->sprites=ta->sprites;auto auxiliary=ta->sprites.front();
    auxiliary.destination=std::make_shared<const PresentationDestination>();auxiliary.prepared.soldier.geometry.spriteX=99;
    tb->sprites.push_back(auxiliary);
    require(SameLogicalVisualWorld(*a,*b),"late auxiliary draw created a primary world step");
    a.reset();b.reset();ta.reset();tb.reset();
    MissionVisualDeadline clock;size_t presents=0;
    for(uint64_t us=0;us<1000000;++us)if(clock.due(us*1000))++presents;
    require(presents==60,"not 60 rational deadlines in one second");
    require(clock.due(5000000000ull) && !clock.due(5000000000ull),"late deadline caused catchup burst");
    clock.reset();require(clock.due(0),"OFF/reset did not restart deadlines");
    std::cout<<"PASS visual timeline: two logical states, four camera samples, three leases, 60 deadlines, no extrapolation/catchup\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL visual timeline: "<<e.what()<<'\n';return 1;}}
