// GPL-3.0-or-later. Bounded actual CD32 banks through the real native registry/compositor.
#include "Utils/OrderedSoldierRegistry.hpp"
#include <iostream>
#include <set>
using namespace openfodder;
using Json=nlohmann::json;
static Json load(const std::string& path){std::ifstream in(path);Json j;in>>j;return j;}
static void enable(const char* key){
#ifdef _WIN32
    _putenv_s(key,"1");
#else
    setenv(key,"1",1);
#endif
}
static void prepare(PreparedSpriteDraw& p){auto g=p.soldier.geometry;g.source=p.resource.source();p.draw=PrepareSpriteDraw(g);p.draw.source=nullptr;}
int main(int argc,char** argv){try{
    if(argc!=4)throw std::runtime_error("usage: validator candidate snapshots unique-run-label");
    const std::string dir=std::string(argv[1])+"/",native=std::string(argv[2])+"/",label=argv[3];
    if(label.empty() || label.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789-")!=std::string::npos)throw std::runtime_error("run label");
    for(const auto* k:{"OPENFODDER_PLAYER_CATALOG","OPENFODDER_ENEMY_CATALOG","OPENFODDER_BLOOD_CATALOG",
        "OPENFODDER_BLOOD_DIRECTIONS","OPENFODDER_IMPACT_CATALOG","OPENFODDER_IMPACT_VARIANTS"})enable(k);
    const auto manifest=load(dir+"candidate-manifest.json");const unsigned density=manifest.at("density");
    const auto registry=OrderedSoldierRegistry::Load(dir+"candidate-manifest.json");
    const auto evidence=load(dir+"cd32-native-evidence.json");
    const auto negatives=load(dir+"cd32-negative-evidence.json");
    if(evidence.size()!=92 || negatives.size()!=2)throw std::runtime_error("bounded evidence completeness");
    std::map<std::string,std::shared_ptr<const std::vector<uint8_t>>> banks;
    auto packet=[&](const Json& row){
        const std::string hash=row.at("resource_sha256"),file=row.at("resource_file"),catalog=row.at("catalog");
        if(file!=hash+".bin" || hash.size()!=64 || hash.find_first_not_of("0123456789abcdef")!=std::string::npos)throw std::runtime_error("bank path");
        if(!banks.count(hash)){
            std::ifstream in(native+file,std::ios::binary|std::ios::ate);if(!in || in.tellg()<=0 || in.tellg()>1024*1024)throw std::runtime_error("bank size");
            auto b=std::make_shared<std::vector<uint8_t>>(size_t(in.tellg()));in.seekg(0);in.read(reinterpret_cast<char*>(b->data()),b->size());
            if(!in || SoldierSHA256(*b)!=hash)throw std::runtime_error("bank SHA");banks[hash]=b;
        }
        PreparedSpriteDraw p;auto& s=p.soldier;auto& g=s.geometry;auto& r=p.resource;auto& n=p.nativeAmiga8;
        s.valid=true;s.scene=1;s.generation=2;s.interval=3;s.slot=4;s.type=row.at("type");s.sheet=row.at("sheet");s.frame=row.at("frame");s.segment=row.at("segment");
        s.personType=row.value("person",0);s.animation=row.value("animation",0);
        if(catalog=="enemy_catalog" && row.at("role")==2){const auto* e=FindCF1EnemyNativeSlot(1,s.type,s.sheet,s.frame);if(!e)throw std::runtime_error("enemy source slot");s.personType=e->personMask&1?0:e->personMask&2?1:2;}
        g.format=SpriteDrawFormat::Amiga8;g.columns=row.at("columns");g.rows=row.at("rows");g.modX=row.at("modX");g.modY=row.at("modY");g.palette=row.at("palette");
        g.spriteX=50;g.spriteY=50;g.xBias=0;r.bytes=banks.at(hash);r.generation=5;r.offset=row.at("offset");r.palette=g.palette;
        r.layout={g.format,320,row.at("layout_height").get<uint16_t>(),4};
        n={s.type,s.sheet,s.frame,s.segment,uint16_t(r.offset),g.columns,g.rows,g.modX,g.modY,s.scene,s.generation,s.slot,r.generation,r.bytes};
        n.cf1=true;n.role=row.at("role");n.frameOffset=row.value("frame_offset",r.offset);n.layout=r.layout;n.palette=r.palette;
        if(n.role==3 || n.role==4){n.ownerType=n.role==3?0:5;n.ownerPerson=n.role==3?0:1;n.ownerSlot=0;n.ownerGeneration=6;}
        if(catalog=="blood_catalog")for(unsigned tick=0;tick<256;++tick){s.blood=blood_direction::create({uint16_t(tick),1,4,50,50});if(unsigned(s.blood.direction)==row.at("direction").get<unsigned>())break;}
        if(catalog=="impact_catalog")for(unsigned tick=0;tick<256;++tick){s.impact=impact_variant::create({uint16_t(tick),1,4,50,50});if(unsigned(s.impact.variant)==row.at("variant").get<unsigned>())break;}
        prepare(p);if(CF1NativePoseSignature(p)!=row.at("native_signature"))throw std::runtime_error("independent C++ signature");return p;
    };
    auto resolve=[&](const PreparedSpriteDraw& p){return registry.resolve(p,"",density,true,384,384*272);};
    size_t replaced=0,kept=0,compositions=0,rejections=0,shadows=0;std::set<std::string> signatureNegatives;
    PreparedSpriteDraw firstModern;bool haveModern=false;std::vector<PreparedSpriteDraw> associated;
    for(const auto& row:evidence){
        auto p=packet(row);auto& g=p.soldier.geometry;const std::string catalog=row.at("catalog");
        const bool modern=!row.at("assets").empty();const auto result=resolve(p);
        if(result.decision!=(modern?SoldierArtDecision::Replace:SoldierArtDecision::KeepClassic))throw std::runtime_error("unexpected CD32 resolution");
        if(modern){
            ++replaced;if(!haveModern){firstModern=p;haveModern=true;}
            if(p.nativeAmiga8.role==3 || p.nativeAmiga8.role==4)++shadows;
            for(int variant=0;variant<7;++variant){
                g.spriteX=variant==1?-1-g.modX:variant==2?340-g.modX:50;
                g.spriteY=variant==3?(g.rows>1?-1:0)-g.modY+g.rows-16:variant==4?230-g.modY+g.rows-16:50;
                g.rowsToSkip=variant==5 && g.rows>1?1:0;g.height=variant==6 && p.nativeAmiga8.role!=3 && p.nativeAmiga8.role!=4?3:0;prepare(p);
                if(!p.draw.visible)throw std::runtime_error("invisible edge/crop fixture");
                MissionLayerSequence scene;MissionLayerDestination dest;std::vector<uint8_t> indices(384*272);std::vector<uint32_t> backing(384*272);uint32_t colors[255]{};
                dest.initial={CaptureSurfaceDraw(indices.data(),indices.size(),colors,384,272,0,0),CaptureLayer(backing.data(),backing.size(),384,272,384),std::make_shared<const PresentationDestination>()};
                dest.saved=CaptureLayer(indices.data(),indices.size(),384,272,384);scene.destinations={dest};
                MissionLayer layer;layer.destination=dest.initial.destination;layer.operation=MissionLayerOperation::Soldier;layer.soldier=p;scene.layers={layer};
                const auto composed=ComposeOrderedSoldierArt(scene,dest.initial.destination,density,resolve);
                if(!composed.complete() || composed.replaced!=1)throw std::runtime_error("ordered edge/crop/height composition");++compositions;
            }
        }else{++kept;associated.push_back(p);}
        p=packet(row);
        if(catalog!="associated" && !signatureNegatives.count(catalog)){
            auto bad=manifest;bool changed=false;
            for(auto& pose:bad[catalog]["poses"]){
                if(pose.at("format")!=1 || pose.at("type")!=p.soldier.type || pose.at("sheet")!=p.soldier.sheet || pose.at("frame")!=p.soldier.frame)continue;
                for(auto& sig:pose["native_signatures"])if(sig==row.at("native_signature")){sig=std::string(64,'0');changed=true;}
            }
            if(!changed)throw std::runtime_error("signature negative fixture not changed");
            const std::string path=dir+"negative-"+label+"-"+catalog+".json";{std::ifstream prior(path);if(prior)throw std::runtime_error("preserve prior negative evidence");}
            {std::ofstream out(path);out<<bad.dump();if(!out)throw std::runtime_error("negative fixture output");}
            const auto wrong=OrderedSoldierRegistry::Load(path);bool rejected=false;
            try{wrong.resolve(p,"",density,true,384,384*272);}catch(const std::invalid_argument&){rejected=true;}
            if(!rejected)throw std::runtime_error("bank identity bypassed pose signature");signatureNegatives.insert(catalog);++rejections;
        }
    }
    if(!haveModern || associated.size()!=18)throw std::runtime_error("mixed scene fixtures incomplete");
    // Both native/HD orders, with real CD32 associated geometry and pixels.
    for(auto p:associated)for(int order=0;order<2;++order){
        p.soldier.slot=5;p.nativeAmiga8.slot=5;prepare(p);
        MissionLayerSequence scene;MissionLayerDestination dest;std::vector<uint8_t> indices(384*272);std::vector<uint32_t> backing(384*272);uint32_t colors[255]{};
        dest.initial={CaptureSurfaceDraw(indices.data(),indices.size(),colors,384,272,0,0),CaptureLayer(backing.data(),backing.size(),384,272,384),std::make_shared<const PresentationDestination>()};
        dest.saved=CaptureLayer(indices.data(),indices.size(),384,272,384);scene.destinations={dest};
        MissionLayer a,b;a.destination=b.destination=dest.initial.destination;a.operation=b.operation=MissionLayerOperation::Soldier;a.soldier=firstModern;b.soldier=p;scene.layers=order?std::vector<MissionLayer>{a,b}:std::vector<MissionLayer>{b,a};
        const auto composed=ComposeOrderedSoldierArt(scene,dest.initial.destination,density,resolve);
        if(!composed.complete() || composed.replaced!=1 || composed.kept!=1)throw std::runtime_error("mixed native/HD order");++compositions;
    }
    auto reject=[&](const PreparedSpriteDraw& p){bool rejected=false;try{resolve(p);}catch(const std::invalid_argument&){rejected=true;}catch(const std::out_of_range&){rejected=true;}if(!rejected)throw std::runtime_error("invalid or unqualified resource accepted");++rejections;};
    auto p=firstModern;auto corrupt=std::make_shared<std::vector<uint8_t>>(*p.resource.bytes);(*corrupt)[0]^=1;p.resource.bytes=corrupt;p.nativeAmiga8.bytes=corrupt;reject(p);
    p=firstModern;++p.resource.layout.height;reject(p);
    p=firstModern;++p.resource.generation;reject(p);
    p=firstModern;++p.draw.x;reject(p);
    for(const auto& row:negatives)reject(packet(row));
    if(signatureNegatives.size()!=4 || banks.size()!=2 || replaced!=74 || kept!=18 || shadows!=6 || compositions!=554 || rejections!=10)throw std::runtime_error("qualification coverage incomplete");
    std::cout<<"PASS CD32 density="<<density<<" slots=92 modern="<<replaced<<" classic="<<kept<<" synthetic-shadows="<<shadows<<" compositions="<<compositions<<" rejections="<<rejections<<"; not visual acceptance\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL CD32 candidate: "<<e.what()<<'\n';return 1;}}
