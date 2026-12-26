// GPL-3.0-or-later. Synthetic banks only; full impact dispatch, corruption and crop checks.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "Utils/OrderedSoldierRegistry.hpp"
#include <cassert>
#include <cstdio>
using namespace openfodder;
static unsigned chosen=0;
template<class F> static void rejectsAt(F f,int line){bool caught=false;try{f();}catch(const std::exception&){caught=true;}
    if(!caught)throw std::runtime_error("expected rejection at line "+std::to_string(line));}
#define rejects(f) rejectsAt((f),__LINE__)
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
    for(unsigned tick=0;tick<256;++tick){s.impact=impact_variant::create({uint16_t(tick),1,4,30,30});if(unsigned(s.impact.variant)==chosen)break;}
    s.valid=true;s.scene=1;s.generation=2;s.interval=3;s.slot=4;s.type=6;s.sheet=0x96;s.frame=frame;s.segment=1;
    g.format=SpriteDrawFormat(fmt);g.columns=fmt?2:16;g.rows=6;g.palette=fmt?0:176;g.spriteX=30;g.spriteY=30;g.xBias=0;
    r.offset=(fmt?2272:9088)+frame*(fmt?2:8);r.layout={g.format,320,256,uint8_t(fmt?4:1)};r.palette=g.palette;r.generation=5;
    static const auto bank=std::make_shared<const std::vector<uint8_t>>(50000,255);r.bytes=bank;
    n={s.type,s.sheet,s.frame,s.segment,uint16_t(r.offset),g.columns,g.rows,g.modX,g.modY,s.scene,s.generation,s.slot,r.generation,r.bytes};
    n.cf1=true;n.role=0;n.layout=r.layout;n.palette=r.palette;n.frameOffset=r.offset;prepare(p);return p;
}
static int run(){size_t cases=0;
 for(unsigned d:{8u,12u}){
    nlohmann::json catalog={{"schema",1},{"density",d},{"poses",nlohmann::json::array()}};
    nlohmann::json player={{"schema",2},{"density",d},{"complete",false},{"keep_verified_native",true},
        {"poses",nlohmann::json::array()},{"native_resources",nlohmann::json::array()}};
    std::map<std::string,OrderedSoldierAsset> art;
    for(int f=0;f<4;++f){const auto id="impact-variants-fixture-"+std::to_string(f);OrderedSoldierAsset a;
        a.decision=SoldierArtDecision::Replace;a.width=16;a.height=6;a.density=d;
        a.pixels=std::make_shared<const std::vector<uint32_t>>(96*d*d,0xffff0000u);art[id]=a;
        for(int fmt=0;fmt<2;++fmt){auto p=fixture(fmt,f);
            catalog["poses"].push_back({{"format",fmt},{"type",6},{"sheet",150},{"frame",f},
                {"native_signatures",nlohmann::json::array({CF1NativePoseSignature(p)})},{"assets",{{std::to_string(d),id}}}});
            if(!f)player["native_resources"].push_back({{"format",fmt},{"segment",1},{"sha256",SoldierSHA256(*p.resource.bytes)}});
        }
    }
    auto originals=catalog["poses"];catalog["schema"]=2;catalog["poses"]=nlohmann::json::array();
    for(auto entry:originals){entry["variant"]=0;catalog["poses"].push_back(entry);entry["variant"]=1;
        auto id=entry["assets"][std::to_string(d)].get<std::string>();auto b=art.at(id);b.pixels=std::make_shared<const std::vector<uint32_t>>(96*d*d,0xff00ff00u);id+="-b";art[id]=b;entry["assets"][std::to_string(d)]=id;catalog["poses"].push_back(entry);}
    NativePlayerCatalog native(player,art,d);NativeImpactCatalog impact(catalog,art,d);
    nlohmann::json manifest={{"version",4},{"density",d},{"assets",nlohmann::json::array()},
        {"bindings",nlohmann::json::array()},{"player_catalog",player},{"impact_catalog",catalog}};
    for(const auto& item:art){const auto& a=item.second;std::vector<uint8_t> bytes(a.pixels->size()*4);
        for(size_t i=0;i<a.pixels->size();++i){auto c=(*a.pixels)[i];bytes[4*i]=uint8_t(c>>16);bytes[4*i+1]=uint8_t(c>>8);bytes[4*i+2]=uint8_t(c);bytes[4*i+3]=uint8_t(c>>24);}
        const auto file=item.first+".rgba";std::ofstream stream(file,std::ios::binary);
        stream.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());stream.close();assert(stream);
        manifest["assets"].push_back({{"id",item.first},{"file",file},{"width",16},{"height",6},{"density",d},{"sha256",SoldierSHA256(bytes)}});
    }
    OrderedSoldierRegistry registry(manifest);option("OPENFODDER_PLAYER_CATALOG","1");
    for(chosen=0;chosen<2;++chosen)for(int fmt=0;fmt<2;++fmt)for(int f=0;f<4;++f){
        option("OPENFODDER_IMPACT_VARIANTS","1");
        auto p=fixture(fmt,f);auto resolve=[&](){return registry.resolve(p,"",d,true,384,384*272);};
        option("OPENFODDER_IMPACT_CATALOG","0");assert(resolve().decision==SoldierArtDecision::KeepClassic);++cases;
        option("OPENFODDER_IMPACT_CATALOG","1");assert(resolve().decision==SoldierArtDecision::Replace && (*resolve().pixels)[0]==(chosen?0xff00ff00u:0xffff0000u));++cases;
        for(int tick=0;tick<8;++tick){p.soldier.tick=int16_t(tick);p.soldier.cameraX=tick*7;assert((*resolve().pixels)[0]==(chosen?0xff00ff00u:0xffff0000u));++cases;}
        p.soldier.impact.valid=false;rejects(resolve);++cases;p=fixture(fmt,f);
        p.soldier.impact.birth.effectSlot=5;rejects(resolve);++cases;p=fixture(fmt,f);
        p.soldier.impact.variant=impact_variant::Variant(2);rejects(resolve);++cases;p=fixture(fmt,f);
        p.soldier.impact.variant=chosen?impact_variant::Variant::A:impact_variant::Variant::B;rejects(resolve);++cases;p=fixture(fmt,f);
        option("OPENFODDER_IMPACT_VARIANTS","0");assert((*resolve().pixels)[0]==0xffff0000u);++cases;option("OPENFODDER_IMPACT_VARIANTS","1");
        assert(registry.resolve(p,"",d,false,384,384*272).decision==SoldierArtDecision::Missing);++cases;
        for(int mode=0;mode<5;++mode){
            p=fixture(fmt,f);auto& g=p.soldier.geometry;
            if(mode==0)g.height=3;
            if(mode==1)g.rowsToSkip=1;
            if(mode==2)g.spriteX=-1;
            if(mode==3)g.spriteX=340;
            if(mode==4)g.spriteY=220;
            prepare(p);
            assert(p.draw.visible);
            assert(resolve().decision==SoldierArtDecision::Replace && !resolve().groundShadow.pixels);
            ++cases;
        }
        p=fixture(fmt,f);p.nativeAmiga8.frameOffset+=1;rejects(resolve);++cases;
        p=fixture(fmt,f);p.soldier.sheet=p.nativeAmiga8.sheet=0x97;
        assert(resolve().decision!=SoldierArtDecision::Replace); // Registry leaves other sheets to native classification.
        rejects([&](){impact.resolve(p,d,384,384*272,art,native);});++cases;
        p=fixture(fmt,f);auto bytes=std::make_shared<std::vector<uint8_t>>(*p.resource.bytes);(*bytes)[p.resource.offset]^=1;
        p.resource.bytes=bytes;p.nativeAmiga8.bytes=bytes;rejects(resolve);++cases; // Full bank hash fails.
        auto signedCorruption=player;signedCorruption["native_resources"][fmt]["sha256"]=SoldierSHA256(*bytes);
        NativePlayerCatalog signedNative(signedCorruption,art,d);
        rejects([&](){impact.resolve(p,d,384,384*272,art,signedNative);});++cases; // Even a retained bank needs exact raster.
    }
    for(int mode=0;mode<8;++mode){auto bad=catalog;
        if(mode==0)bad["poses"].erase(bad["poses"].begin());
        if(mode==1)bad["poses"].back()=bad["poses"].front();
        if(mode==2)bad["poses"][0]["frame"]=4;
        if(mode==3)bad["poses"][0]["frame"]=0.5;
        if(mode==4)bad["poses"][0]["native_signatures"]=nlohmann::json::array();
        if(mode==5)bad["density"]=double(d);
        if(mode==6)bad["poses"][0]["type"]=23;
        if(mode==7)bad["schema"]=3;
        rejects([&](){NativeImpactCatalog invalid(bad,art,d);});++cases;
    }
    auto other=fixture(0,0);other.soldier.type=other.nativeAmiga8.type=23;
    option("OPENFODDER_BLOOD_CATALOG","0");option("OPENFODDER_IMPACT_CATALOG","1");
    assert(registry.resolve(other,"",d,true,384,384*272).decision==SoldierArtDecision::KeepClassic);++cases;
    auto shifted=art;shifted.begin()->second.directionalBlood=true;
    rejects([&](){NativeImpactCatalog invalid(catalog,shifted,d);});++cases;
    auto old=manifest;old.erase("impact_catalog");OrderedSoldierRegistry legacy(old);auto p=fixture(0,0);
    option("OPENFODDER_IMPACT_CATALOG","0");assert(legacy.resolve(p,"",d,true,384,384*272).decision==SoldierArtDecision::KeepClassic);++cases;
    option("OPENFODDER_IMPACT_CATALOG","1");rejects([&](){legacy.resolve(p,"",d,true,384,384*272);});++cases;
    option("OPENFODDER_PLAYER_CATALOG","0");assert(!CF1ImpactCatalogEnabled());++cases;
    for(const auto& row:manifest["assets"])std::remove(row["file"].get<std::string>().c_str());
 }
 option("OPENFODDER_IMPACT_CATALOG","0");std::printf("PASS impact variants catalog: %zu cases; 8 slots at 8x/12x, off/classic, heights/crops/edges, strict bank/raster rejection\n",cases);return 0;
}
int main(){try{return run();}catch(const std::exception& e){std::fprintf(stderr,"FAIL impact catalog: %s\n",e.what());return 1;}}
