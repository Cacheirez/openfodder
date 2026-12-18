// GPL-3.0-or-later. Native private map + controlled actors, no new art signatures.
#define main Scr60NativeBaselineMain
#include "validate_scr60_native.cpp"
#undef main
#include "Utils/MissionTemporal.hpp"
using namespace openfodder;
template<class F>static void mustReject(F f){bool rejected=false;try{f();}catch(const std::exception&){rejected=true;}require(rejected,"expected rejection");}
static MissionLayerDestination target(){
    const size_t w=352,h=364;
    std::vector<uint8_t> indices(w*h,7);std::vector<uint32_t> backing(w*h,0xdeadbeef);
    uint32_t colors[255]{};for(size_t i=0;i<255;++i)colors[i]=uint32_t(0x10101*i);
    MissionLayerDestination d;
    d.initial={CaptureSurfaceDraw(indices.data(),indices.size(),colors,w,h,16,16),
        CaptureLayer(backing.data(),backing.size(),w,h,w),std::make_shared<const PresentationDestination>()};
    d.saved=CaptureLayer(indices.data(),indices.size(),w,h,w);return d;
}
struct Fixture {
    std::shared_ptr<const std::vector<uint8_t>> map,bank;
    MissionLayerDestination dest=target();
    std::vector<PreparedSpriteDraw> actors;
    Fixture(const std::string& root){
        std::vector<uint8_t> m,b;
        if(root.empty()) {
            // Public CI control: generated indices/planar bytes, no commercial data.
            m.resize(96+46*36*2);for(size_t i=96;i<m.size();i+=2)m[i]=uint8_t((i/2)%3);
            b.resize(3*128);for(size_t i=0;i<b.size();++i)b[i]=uint8_t(i*17+9);
        } else {
            m=load(root+"/mapm2.map");require(m.size()==96+46*36*2,"map geometry");
            for(size_t i=96;i<m.size();i+=2)std::swap(m[i],m[i+1]);
            b=unpack(root+"/junbase.blk");const auto sub=unpack(root+"/junsub0.blk");
            b.insert(b.end(),sub.begin(),sub.end());
        }
        map=std::make_shared<const std::vector<uint8_t>>(std::move(m));
        bank=std::make_shared<const std::vector<uint8_t>>(std::move(b));
        auto bytes=std::make_shared<std::vector<uint8_t>>(320*64/8*4);
        for(size_t i=0;i<bytes->size();++i)(*bytes)[i]=uint8_t(i*37+13);
        // Two bodies, an independent shadow, and objects at all four bands.
        const std::pair<int,int> positions[]={{112,120},{112,124},{118,127},{-32,32},
            {352,32},{64,-16},{64,280},{480,400}};
        for(size_t i=0;i<8;++i){
            PreparedSpriteDraw p;p.resource.bytes=bytes;p.resource.offset=i*40;
            p.resource.layout={SpriteDrawFormat::Amiga8,320,64,4};p.resource.generation=1;p.resource.palette=uint8_t(i*16);
            p.soldier.valid=true;p.soldier.scene=1;p.soldier.slot=i;p.soldier.generation=i+1;
            p.soldier.type=i==2?22:0;p.soldier.sheet=i==2?0x97:0x7c;p.soldier.interval=10;
            auto& g=p.soldier.geometry;g.format=SpriteDrawFormat::Amiga8;
            g.spriteX=positions[i].first;g.spriteY=positions[i].second;g.columns=2;g.rows=12;
            g.viewWidth=320;g.viewHeight=225;g.xBias=64;g.palette=p.resource.palette;
            actors.push_back(p);
        }
    }
    MissionFrame frame(int x,int y,uint64_t serial=1,int viewWidth=288){
        MissionFrame f;f.interval=10;f.orders.destinations={dest};
        auto temporal=std::make_shared<MissionTemporalData>();f.temporal=temporal;
        auto& t=*temporal;t.interval=10;t.stamp.scene=1;t.stamp.logic=1;t.stamp.producer=serial;t.stamp.captureNs=serial*20000000;
        t.stamp.mapX=x;t.stamp.mapY=y;t.stamp.cameraX=x*65536;t.stamp.cameraY=y*65536;
        t.stamp.viewWidth=int16_t(viewWidth);t.stamp.viewHeight=225;t.map=map;t.mapWidth=46;t.mapHeight=36;
        t.mapOffset=96-8-92+(x/16)*2+(y/16)*92;t.rows=16;t.columns=21;t.rowOffset=y%16;t.columnOffset=x%16;t.hasTerrain=true;
        auto emit=[&](MissionLayer layer){layer.destination=dest.initial.destination;f.orders.layers.push_back(std::move(layer));};
        auto operation=[&](MissionLayerOperation op){MissionLayer layer;layer.operation=op;emit(layer);};
        operation(MissionLayerOperation::Clear);
        MissionLayer terrain;terrain.operation=MissionLayerOperation::Terrain;
        terrain.terrain=PrepareTerrain(*map,t.mapOffset,46,16,21,y%16,x%16,TerrainFormat::Amiga,bank);emit(terrain);
        operation(MissionLayerOperation::Save);
        // Restore after a diagnostic write proves background restoration, not diff-overlays.
        MissionLayer write;write.role=MissionLayerRole::Sidebar;write.pixels.put(30000,0);emit(write);
        operation(MissionLayerOperation::Restore);
        for(auto p:actors){
            auto& g=p.soldier.geometry;g.mapX=x;g.mapY=y;p.draw=PrepareSpriteDraw(g);
            MissionTemporalSprite raw;raw.beforeLayer=f.orders.layers.size();raw.destination=dest.initial.destination;
            raw.nativeVisible=p.draw.visible;raw.prepared=p;t.sprites.push_back(raw);
            if(p.draw.visible){MissionLayer layer;layer.operation=MissionLayerOperation::Soldier;layer.soldier=p;emit(layer);}
        }
        MissionLayer hud;hud.role=MissionLayerRole::Sidebar;hud.pixels.put(32*352+20,0);hud.pixels.addBits(32*352+21,3);emit(hud);
        f.classic=RasterizeMissionLayers(f.orders,dest.initial.destination);return f;
    }
};
#ifndef SCR60_TEMPORAL_FIXTURE_ONLY
int main(int argc,char** argv){try{
    require(argc==1 || argc==2,"usage: temporal-fixture [verified-private-CD32-directory]");
    Fixture fixture(argc==2?argv[1]:"");size_t exact=0,shifted=0,rejected=0;
    const std::pair<int,int> points[]={{16,0},{31,0},{32,0},{64,0},{64,15},{64,16},{64,64},
        {96,96},{128,128},{128,128},{96,96},{16,0},{416,0},{432,0},{432,351},{16,351},{16,0}};
    for(const auto& p:points){
        const auto frame=fixture.frame(p.first,p.second);
        require(RasterizeTemporalMission(frame,p.first,p.second).pixels==frame.classic.pixels,"native endpoint differs");++exact;
        for(int dx:{-8,-1,0,1,8})for(int dy:{-8,-1,0,1,8}) {
            const int x=p.first+dx,y=p.second+dy;
            if(x<16 || x>432 || y<0 || y>351)continue;
            // Independent native command production at the requested camera.
            const auto oracle=fixture.frame(x,y);
            require(RasterizeTemporalMission(frame,x,y).pixels==oracle.classic.pixels,"retained region differs from fresh native producer");++shifted;
        }
    }
    auto a=fixture.frame(64,64),b=fixture.frame(65,65,2);
    require(TemporalPairCompatible(a,b),"consecutive temporal pair");
    auto changed=std::make_shared<MissionTemporalData>(*b.temporal);b.temporal=changed;
    changed->stamp.scene=2;require(!TemporalPairCompatible(a,b),"scene discontinuity");changed->stamp.scene=1;
    changed->stamp.producer=4;require(!TemporalPairCompatible(a,b),"producer gap");changed->stamp.producer=2;
    b.classic.destination=std::make_shared<const PresentationDestination>();require(!TemporalPairCompatible(a,b),"replaced destination");
    auto corrupt=std::make_shared<MissionTemporalData>(*a.temporal);auto bad=a;bad.temporal=corrupt;
    auto check=[&](auto f){mustReject(f);++rejected;};
    corrupt->interval=11;check([&]{RasterizeTemporalMission(bad,64,64);});corrupt->interval=10;
    corrupt->mapWidth=0;check([&]{RasterizeTemporalMission(bad,64,64);});corrupt->mapWidth=46;
    corrupt->sprites[0].beforeLayer=999;check([&]{RasterizeTemporalMission(bad,64,64);});corrupt->sprites=a.temporal->sprites;
    corrupt->sprites[0].prepared.resource.bytes.reset();check([&]{RasterizeTemporalMission(bad,64,64);});corrupt->sprites=a.temporal->sprites;
    check([&]{RasterizeTemporalMission(a,15,64);});check([&]{RasterizeTemporalMission(a,64,352);});
    auto shortAtlas=a;shortAtlas.orders.layers[1].terrain.base=std::make_shared<const std::vector<uint8_t>>(4);
    check([&]{RasterizeTemporalMission(shortAtlas,64,64);});
    auto unknown=a;MissionLayer unknownLayer;unknownLayer.destination=a.classic.destination;
    unknownLayer.role=MissionLayerRole::Sprite;unknown.orders.layers.push_back(unknownLayer);
    check([&]{RasterizeTemporalMission(unknown,64,64);});
    auto memoryFailure=a;memoryFailure.temporalAllocationFailed=true;
    bool realMemory=false;try{TemporalData(memoryFailure);}catch(const std::bad_alloc&){realMemory=true;}
    require(realMemory,"real allocation error classified as missing temporal pair");
    ++rejected;
    memoryFailure.temporal.reset();MissionTemporalHistory failedCapture;
    realMemory=false;try{failedCapture.publish(std::make_shared<MissionFrame>(memoryFailure));}catch(const std::bad_alloc&){realMemory=true;}
    require(realMemory && !failedCapture.pair()[1],"failed capture lost its real allocation error");++rejected;
    auto invalid=std::make_shared<MissionTemporalData>(*a.temporal);auto invalidFrame=a;invalidFrame.temporal=invalid;
    invalid->unavailable="temporal-map-bounds";bool realData=false;
    try{TemporalData(invalidFrame);}catch(const TemporalUnavailable&){}catch(const std::invalid_argument&){realData=true;}
    require(realData,"real data error classified as missing temporal pair");
    ++rejected;
    {
        MissionTemporalHistory history;
        std::array<std::shared_ptr<MissionFrame>,3> frames;
        for(size_t i=0;i<3;++i){
            frames[i]=std::make_shared<MissionFrame>(fixture.frame(64+i,64+i,i+1));
            auto t=std::make_shared<MissionTemporalData>(*frames[i]->temporal);
            t->lease=TryTemporalCaptureLease();require(bool(t->lease),"three capture leases");frames[i]->temporal=t;
        }
        require(!TryTemporalCaptureLease(),"fourth capture must not allocate");
        require(!history.publish(frames[0]),"first native state has no pair");
        auto duplicate=std::make_shared<MissionFrame>(*frames[0]);
        for(int i=0;i<5;++i)require(!history.publish(duplicate),"duplicate presentation created a pair");
        require(history.pair()[1]==frames[0],"same producer replaced its retained identity");duplicate.reset();
        auto forged=std::make_shared<MissionFrame>(*frames[0]);
        forged->temporal=std::make_shared<MissionTemporalData>(*frames[0]->temporal);
        check([&]{history.publish(forged);});forged.reset();
        require(!history.pair()[0] && !history.pair()[1],"real lineage error must release history");
        require(!history.publish(frames[0]),"restart after rejected lineage");
        require(history.publish(frames[1]),"second consecutive state forms pair");
        auto inFlight=history.pair();
        require(history.publish(frames[2]),"third consecutive state forms pair");
        history.reset();for(auto& f:frames)f.reset();
        auto third=TryTemporalCaptureLease();require(bool(third),"free third slot");
        require(!TryTemporalCaptureLease(),"in-flight consumers still occupy two slots");
        inFlight={};third.reset();
        std::array<std::shared_ptr<const TemporalCaptureLease>,3> released;
        for(auto& lease:released){lease=TryTemporalCaptureLease();require(bool(lease),"capture leases released");}
    }
    // Mutate/release all producer-side sources after capture: consumers have owners.
    fixture.actors.clear();fixture.map.reset();fixture.bank.reset();
    require(RasterizeTemporalMission(a,64,64).pixels==a.classic.pixels,"consumer retained producer dependency");
    std::cout<<"PASS temporal retained fixture: endpoints="<<exact<<" shifted-oracles="<<shifted<<" rejections="<<rejected<<" leases=3/3 duplicate-presentations=5\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL temporal retained fixture: "<<e.what()<<'\n';return 1;}}
#endif
