// GPL-3.0-or-later. Synthetic ordered scenes; no commercial resources.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "Utils/OrderedSoldierRegistry.hpp"
#include <cstdio>
using namespace openfodder;
static size_t cases=0;
#define CHECK(x) do{++cases;if(!(x))throw std::runtime_error("check line "+std::to_string(__LINE__));}while(0)
template<class F>static void rejects(F f){bool caught=false;try{f();}catch(const std::exception&){caught=true;}CHECK(caught);}
static void option(const char* key,const char* value){
#ifdef _WIN32
 _putenv_s(key,value);
#else
 setenv(key,value,1);
#endif
}
static void prepare(PreparedSpriteDraw& p){auto g=p.soldier.geometry;g.source=p.resource.source();p.draw=PrepareSpriteDraw(g);p.draw.source=nullptr;}
static PreparedSpriteDraw fixture(int fmt,int frame){
 PreparedSpriteDraw p;auto& s=p.soldier;auto& g=s.geometry;auto& r=p.resource;auto& n=p.nativeAmiga8;
 s.valid=true;s.scene=1;s.generation=2;s.interval=3;s.slot=4;s.type=23;s.sheet=150;s.frame=frame;s.segment=1;
 g.format=SpriteDrawFormat(fmt);g.columns=fmt?2:16;g.rows=6;g.palette=fmt?0:176;g.spriteX=30;g.spriteY=30;g.xBias=0;
 r.offset=(fmt?2272:9088)+frame*(fmt?2:8);r.layout={g.format,320,256,uint8_t(fmt?4:1)};r.palette=g.palette;r.generation=5;
 static const auto bank=std::make_shared<const std::vector<uint8_t>>(50000,255);r.bytes=bank;
 n={s.type,s.sheet,s.frame,s.segment,uint16_t(r.offset),g.columns,g.rows,g.modX,g.modY,s.scene,s.generation,s.slot,r.generation,r.bytes};
 n.cf1=true;n.role=0;n.layout=r.layout;n.palette=r.palette;n.frameOffset=r.offset;prepare(p);return p;
}
static blood_direction::Emission emission(unsigned dir,size_t slot=4){
 for(unsigned tick=0;tick<256;++tick){auto e=blood_direction::create({uint16_t(tick),1,uint16_t(slot),30,30});if(unsigned(e.direction)==dir)return e;}
 throw std::runtime_error("birth selection did not vary");
}
static MissionLayerDestination surface(){
 MissionLayerDestination s;std::vector<uint8_t> pixels(384*272,5);std::vector<uint32_t> backing(384*272,0);uint32_t colors[255]{};
 colors[0]=0xff010101;colors[5]=0xff112233;colors[15]=colors[191]=0xff888888;
 s.initial={CaptureSurfaceDraw(pixels.data(),pixels.size(),colors,384,272,0,0),CaptureLayer(backing.data(),backing.size(),384,272,384),std::make_shared<const PresentationDestination>()};
 s.saved=CaptureLayer(pixels.data(),pixels.size(),384,272,384);return s;
}
static uint32_t at(const OrderedSoldierFrame& f,size_t x,size_t y){const auto n=y*384+x;auto i=f.cells.find(n);return i==f.cells.end()?f.background.pixels[n]:i->second[0];}
int main(){try{
 option("OPENFODDER_PLAYER_CATALOG","1");option("OPENFODDER_BLOOD_CATALOG","1");option("OPENFODDER_BLOOD_DIRECTIONS","1");
 for(unsigned d:{8u,12u}){
  nlohmann::json catalog={{"schema",2},{"density",d},{"poses",nlohmann::json::array()}};
  nlohmann::json player={{"schema",2},{"density",d},{"complete",false},{"keep_verified_native",true},{"poses",nlohmann::json::array()},{"native_resources",nlohmann::json::array()}};
  nlohmann::json assets=nlohmann::json::array();std::map<std::string,OrderedSoldierAsset> art;
  for(int dir=0;dir<2;++dir)for(int frame=0;frame<4;++frame){
   const auto id="blood-direction-fixture-"+std::to_string(dir)+"-"+std::to_string(frame);const int root=dir?13:3,outer=dir?1:15;
   auto pixels=std::make_shared<std::vector<uint32_t>>(96*d*d,0);
   for(unsigned sy=0;sy<d;++sy)for(unsigned sx=0;sx<d;++sx){
    (*pixels)[(5*d+sy)*16*d+root*d+sx]=0xffff0000;
    (*pixels)[(4*d+sy)*16*d+outer*d+sx]=0xff00ff00;
   }
   OrderedSoldierAsset a;a.decision=SoldierArtDecision::Replace;a.width=16;a.height=6;a.density=d;a.pixels=pixels;art[id]=a;
   std::vector<uint8_t> raw;for(auto c:*pixels)for(auto v:{uint8_t(c>>16),uint8_t(c>>8),uint8_t(c),uint8_t(c>>24)})raw.push_back(v);
   const auto file=id+".rgba";std::ofstream stream(file,std::ios::binary);stream.write(reinterpret_cast<const char*>(raw.data()),raw.size());stream.close();CHECK(stream);
   assets.push_back({{"id",id},{"file",file},{"width",16},{"height",6},{"density",d},{"sha256",SoldierSHA256(raw)}});
   for(int fmt=0;fmt<2;++fmt){auto p=fixture(fmt,frame);
    catalog["poses"].push_back({{"format",fmt},{"type",23},{"sheet",150},{"frame",frame},{"direction",dir},{"native_signatures",nlohmann::json::array({CF1NativePoseSignature(p)})},{"assets",{{std::to_string(d),id}}}});
    if(!dir && !frame)player["native_resources"].push_back({{"format",fmt},{"segment",1},{"sha256",SoldierSHA256(*p.resource.bytes)}});
   }
  }
  nlohmann::json manifest={{"version",4},{"density",d},{"assets",assets},{"bindings",nlohmann::json::array()},{"player_catalog",player},{"blood_catalog",catalog}};
  OrderedSoldierRegistry registry(manifest);
  for(int fmt=0;fmt<2;++fmt)for(unsigned dir:{0u,1u})for(int frame=0;frame<4;++frame){
   auto p=fixture(fmt,frame);p.soldier.blood=emission(dir);
   auto resolve=[&](const PreparedSpriteDraw& draw){return registry.resolve(draw,"",d,true,384,384*272);};
   for(int tick:{0,1,100}){p.soldier.tick=tick;auto asset=resolve(p);CHECK(asset.directionalBlood && unsigned(asset.bloodDirection)==dir);}
   MissionLayerSequence scene;scene.destinations={surface()};auto id=scene.destinations[0].initial.destination;
   MissionLayer layer;layer.destination=id;layer.operation=MissionLayerOperation::Soldier;layer.soldier=p;scene.layers={layer};
   auto compose=[&](){return ComposeOrderedSoldierArt(scene,id,d,resolve);};
   auto f=compose();CHECK(f.complete() && f.replaced==1);CHECK(at(f,33,45)==0xffff0000);
   const size_t outerX=dir?21:45;CHECK(at(f,outerX,44)==0xff00ff00);
   for(uint8_t index:{uint8_t(0),uint8_t(5)}){
    MissionLayer cover;cover.destination=id;cover.operation=MissionLayerOperation::Pixels;cover.pixels.writes.push_back({ptrdiff_t(44*384+outerX),index,false});
    scene.layers={layer,cover};f=compose();CHECK(at(f,outerX,44)==(index?0xff112233:0u));
    scene.layers={cover,layer};f=compose();
    // SoldierBlend preserves destination alpha, including a prior zero write.
    CHECK(at(f,outerX,44)==(index?0xff00ff00:0x0000ff00));
    MissionLayer save;save.destination=id;save.operation=MissionLayerOperation::Save;
    auto restore=save;restore.operation=MissionLayerOperation::Restore;
    scene.layers={layer,save,cover,restore};f=compose();CHECK(at(f,outerX,44)==0xff00ff00);
   }
   auto second=layer;second.soldier.soldier.slot=second.soldier.nativeAmiga8.slot=5;second.soldier.soldier.blood=emission(1-dir,5);
   scene.layers={layer,second};f=compose();CHECK(f.complete() && f.replaced==2);
   for(int edge=0;edge<6;++edge){auto other=layer;auto& g=other.soldier.soldier.geometry;
    if(edge==0)g.spriteX=-1;if(edge==1)g.spriteX=340;if(edge==2)g.spriteY=-12;if(edge==3)g.spriteY=220;
    if(edge==4)g.height=3;if(edge==5)g.rowsToSkip=1;prepare(other.soldier);CHECK(other.soldier.draw.visible);
    scene.layers={other};f=compose();CHECK(f.complete());for(const auto& cell:f.cells){CHECK(cell.first%384<352 && cell.first/384<232);}
    if(edge==5)CHECK(at(f,33,46)==0xff112233); // Native bottom crop removes root row5.
   }
   scene.layers={layer};rejects([&](){ComposeOrderedSoldierArt(scene,id,d,resolve,0);});
   auto bad=p;bad.soldier.blood.valid=false;rejects([&](){resolve(bad);});
   bad=p;bad.soldier.blood.birth.effectSlot=9;rejects([&](){resolve(bad);});
   bad=p;bad.soldier.blood.direction=blood_direction::Direction(1-dir);rejects([&](){resolve(bad);});
  }
  for(int which=0;which<3;++which){auto bad=manifest;
   if(which==0)bad["blood_catalog"]["poses"].erase(bad["blood_catalog"]["poses"].begin());
   if(which==1)bad["blood_catalog"]["poses"].back()=bad["blood_catalog"]["poses"].front();
   if(which==2)bad["blood_catalog"]["poses"][0]["direction"]=2;
   rejects([&](){OrderedSoldierRegistry invalid(bad);});
  }
  option("OPENFODDER_BLOOD_DIRECTIONS","0");auto p=fixture(0,0);CHECK(!registry.resolve(p,"",d,true,384,384*272).directionalBlood);
  option("OPENFODDER_BLOOD_DIRECTIONS","1");
  for(const auto& row:assets)std::remove(row["file"].get<std::string>().c_str());
 }
 option("OPENFODDER_BLOOD_DIRECTIONS","0");
 std::printf("PASS blood direction integration: %zu checks; PC/Amiga8x/12x, birth/four-frame stability, common root, outside-native paint, zero/same-color occlusion, Save/Restore, two effects, signed edges/height/water crop, budget and invalid metadata\n",cases);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"FAIL blood direction integration: %s\n",e.what());return 1;}}
