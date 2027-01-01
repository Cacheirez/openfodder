// GPL-3.0-or-later. Real retained CD32 data; no change to simulation or selectors.
#include "Utils/OrderedSoldierRegistry.hpp"
#include <iostream>
using namespace openfodder;
using Json=nlohmann::json;
static Json load(const std::string& path){std::ifstream in(path);Json j;in>>j;return j;}
static void prepare(PreparedSpriteDraw& p){auto g=p.soldier.geometry;g.source=p.resource.source();p.draw=PrepareSpriteDraw(g);p.draw.source=nullptr;}
int main(int argc,char** argv){try{
    if(argc!=4)throw std::runtime_error("usage: validator original candidate snapshots");
#ifdef _WIN32
    _putenv_s("OPENFODDER_PLAYER_CATALOG","1");
#else
    setenv("OPENFODDER_PLAYER_CATALOG","1",1);
#endif
    const std::string dir=argv[2];const auto rows=load(dir+"/victory-qualification.json");
    const auto manifest=load(dir+"/candidate-manifest.json");const unsigned density=manifest.at("density");
    const auto old=OrderedSoldierRegistry::Load(std::string(argv[1])+"/candidate-manifest.json");
    const auto fixed=OrderedSoldierRegistry::Load(dir+"/candidate-manifest.json");
    const std::string digest=rows.at(0).at("resource_sha256");
    std::ifstream in(std::string(argv[3])+"/"+digest+".bin",std::ios::binary|std::ios::ate);
    if(!in || in.tellg()!=53760)throw std::runtime_error("CD32 bank size");
    auto bytes=std::make_shared<std::vector<uint8_t>>(53760);in.seekg(0);in.read(reinterpret_cast<char*>(bytes->data()),bytes->size());
    if(!in || SoldierSHA256(*bytes)!=digest)throw std::runtime_error("CD32 bank identity");
    const std::string shadowDigest="5def56ebf92634cbc2472d4bce87000f48638e9a50d1261df807ec8f9ebe63bb";
    std::ifstream shadowIn(std::string(argv[3])+"/"+shadowDigest+".bin",std::ios::binary|std::ios::ate);
    if(!shadowIn || shadowIn.tellg()!=53920)throw std::runtime_error("CD32 shadow bank size");
    auto shadowBytes=std::make_shared<std::vector<uint8_t>>(53920);shadowIn.seekg(0);
    shadowIn.read(reinterpret_cast<char*>(shadowBytes->data()),shadowBytes->size());
    if(!shadowIn || SoldierSHA256(*shadowBytes)!=shadowDigest)throw std::runtime_error("CD32 shadow bank identity");
    auto packet=[&](const PlayerNativeSlot& slot){
        PreparedSpriteDraw p;auto& s=p.soldier;auto& g=s.geometry;auto& n=p.nativeAmiga8;auto& r=p.resource;
        s.valid=true;s.scene=1;s.generation=2;s.interval=3;s.slot=4;s.type=slot.type;
        s.sheet=slot.sheet;s.frame=slot.frame;s.segment=slot.segment;s.personType=0;s.animation=0;
        g.format=SpriteDrawFormat::Amiga8;g.columns=slot.columns;g.rows=slot.rows;g.palette=slot.palette;
        g.modX=slot.modX;g.modY=slot.modY;g.spriteX=50;g.spriteY=50;g.xBias=0;
        r.offset=slot.offset;r.layout={g.format,320,uint16_t(slot.segment?337:336),4};
        r.palette=g.palette;r.generation=5;r.bytes=slot.segment?shadowBytes:bytes;
        n={s.type,s.sheet,s.frame,s.segment,uint16_t(r.offset),g.columns,g.rows,g.modX,g.modY,
           s.scene,s.generation,s.slot,r.generation,r.bytes};
        n.cf1=true;n.role=slot.role;n.layout=r.layout;n.palette=r.palette;n.frameOffset=slot.offset;
        if(slot.role==3){n.ownerType=0;n.ownerPerson=0;n.ownerSlot=7;n.ownerGeneration=9;}
        prepare(p);return p;
    };
    auto resolve=[&](const PreparedSpriteDraw& p){return fixed.resolve(p,"",density,true,384,384*272);};
    size_t reproduced=0,compositions=0,rejections=0,shadows=0;
    auto reject=[&](const PreparedSpriteDraw& p){try{resolve(p);}catch(const std::invalid_argument&){++rejections;return;}throw std::runtime_error("invalid packet accepted");};
    for(const auto& row:rows){
        const auto* slot=FindCF1PlayerNativeSlot(1,0,row.at("sheet"),row.at("frame"));
        if(!slot)throw std::runtime_error("victory source slot");auto p=packet(*slot);
        if(CF1NativePoseSignature(p)!=row.at("native_signature"))throw std::runtime_error("independent C++ signature");
        bool rejected=false;try{old.resolve(p,"",density,true,384,384*272);}catch(const std::invalid_argument& e){
            if(std::string(e.what())!="player catalog unverified native raster")throw;rejected=true;++reproduced;}
        if(rejected!=(slot->sheet==0x41 && slot->frame>=2))throw std::runtime_error("unexpected old rejection");
        if(resolve(p).decision!=SoldierArtDecision::Replace)throw std::runtime_error("victory not modern");
        for(int height:{0,8,16,24,32})for(int edge:{0,1,2}){
            p=packet(*slot);p.soldier.geometry.height=height;
            p.soldier.geometry.spriteX=edge==1?-1:edge==2?310:50;prepare(p);
            auto other=packet(*slot);other.soldier.slot=8;other.nativeAmiga8.slot=8;
            auto shadow=packet(*FindCF1PlayerNativeSlot(1,22,0x97,slot->frame%2));
            MissionLayerSequence scene;MissionLayerDestination dest;std::vector<uint8_t> indices(384*272);
            std::vector<uint32_t> backing(384*272);uint32_t colors[255]{};
            dest.initial={CaptureSurfaceDraw(indices.data(),indices.size(),colors,384,272,0,0),CaptureLayer(backing.data(),backing.size(),384,272,384),std::make_shared<const PresentationDestination>()};
            dest.saved=CaptureLayer(indices.data(),indices.size(),384,272,384);scene.destinations={dest};
            for(const auto& command:{shadow,p,other}){MissionLayer layer;layer.destination=dest.initial.destination;
                layer.operation=MissionLayerOperation::Soldier;layer.soldier=command;scene.layers.push_back(layer);}
            const auto result=ComposeOrderedSoldierArt(scene,dest.initial.destination,density,resolve);
            if(!result.complete() || result.replaced!=3)throw std::runtime_error("victory height/edge/multiple/shadow composition");
            ++compositions;++shadows;
        }
        p=packet(*slot);++p.resource.generation;reject(p);
        p=packet(*slot);++p.draw.x;reject(p);
        p=packet(*slot);p.soldier.animation=99;reject(p);
        p=packet(*slot);auto corrupt=std::make_shared<std::vector<uint8_t>>(*bytes);(*corrupt)[0]^=1;
        p.resource.bytes=corrupt;p.nativeAmiga8.bytes=corrupt;reject(p);
    }
    if(rows.size()!=16 || reproduced!=4 || compositions!=240 || rejections!=64 || shadows!=240)
        throw std::runtime_error("victory qualification incomplete");
    std::cout<<"PASS CD32 victory density="<<density<<" old-raster-rejections=4 slots=16 compositions="<<compositions
             <<" shadows="<<shadows<<" invalid-rejections="<<rejections<<"; gameplay review pending\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL CD32 victory: "<<e.what()<<'\n';return 1;}}
