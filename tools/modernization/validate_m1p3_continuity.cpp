// GPL-3.0-or-later. New audited banks through actual registry and ordered compositor.
#include "Utils/OrderedSoldierRegistry.hpp"
#include <iostream>
#include <set>
using namespace openfodder;
static nlohmann::json load(const std::string& p){std::ifstream in(p);nlohmann::json j;in>>j;return j;}
static void enable(const char* k){
#ifdef _WIN32
    _putenv_s(k,"1");
#else
    setenv(k,"1",1);
#endif
}
int main(int argc,char** argv){try{
    if(argc!=3)throw std::runtime_error("usage: validator candidate snapshot-directory");
    for(const auto* k:{"OPENFODDER_PLAYER_CATALOG","OPENFODDER_ENEMY_CATALOG","OPENFODDER_BLOOD_CATALOG",
                      "OPENFODDER_BLOOD_DIRECTIONS","OPENFODDER_IMPACT_CATALOG","OPENFODDER_IMPACT_VARIANTS"})enable(k);
    const std::string dir=std::string(argv[1])+"/",native=std::string(argv[2])+"/";
    const auto manifest=load(dir+"candidate-manifest.json");const unsigned density=manifest.at("density");
    const auto registry=OrderedSoldierRegistry::Load(dir+"candidate-manifest.json");
    const auto evidence=load(dir+"m1p3-native-evidence.json");
    if(evidence.size()!=526)throw std::runtime_error("finite evidence completeness");
    std::map<std::string,std::shared_ptr<const std::vector<uint8_t>>> banks;
    size_t slots=0,replaced=0,kept=0,compositions=0,rejections=0;std::set<std::string> negative;
    for(const auto& row:evidence){
        const std::string hash=row.at("resource_sha256"),file=row.at("resource_file"),catalog=row.at("catalog");
        if(file!=hash+".bin" || hash.size()!=64 || hash.find_first_not_of("0123456789abcdef")!=std::string::npos)throw std::runtime_error("bank path");
        if(!banks.count(hash)){
            std::ifstream in(native+file,std::ios::binary|std::ios::ate);if(!in || in.tellg()<=0 || in.tellg()>1024*1024)throw std::runtime_error("bank size");
            auto b=std::make_shared<std::vector<uint8_t>>(size_t(in.tellg()));in.seekg(0);in.read(reinterpret_cast<char*>(b->data()),b->size());
            if(!in || SoldierSHA256(*b)!=hash)throw std::runtime_error("bank SHA");banks[hash]=b;
        }
        PreparedSpriteDraw p;auto& s=p.soldier;auto& g=s.geometry;auto& r=p.resource;auto& n=p.nativeAmiga8;
        s.valid=true;s.scene=1;s.generation=2;s.interval=3;s.slot=4;s.type=row.at("type");s.sheet=row.at("sheet");s.frame=row.at("frame");s.segment=row.at("segment");
        const auto* enemy=FindCF1EnemyNativeSlot(1,s.type,s.sheet,s.frame);
        if(catalog=="enemy_catalog" && enemy)s.personType=enemy->personMask&1?0:enemy->personMask&2?1:enemy->personMask&4?2:0;
        g.format=SpriteDrawFormat::Amiga8;g.columns=row.at("columns");g.rows=row.at("rows");g.modX=row.at("modX");g.modY=row.at("modY");g.palette=row.at("palette");
        g.spriteX=50;g.spriteY=50;g.xBias=0;r.bytes=banks.at(hash);r.generation=5;r.offset=row.at("offset");r.palette=g.palette;
        r.layout={g.format,320,row.at("layout_height").get<uint16_t>(),4};
        n={s.type,s.sheet,s.frame,s.segment,uint16_t(r.offset),g.columns,g.rows,g.modX,g.modY,s.scene,s.generation,s.slot,r.generation,r.bytes};
        n.cf1=true;n.role=row.at("role");n.frameOffset=r.offset;n.layout=r.layout;n.palette=r.palette;
        if(n.role==3 || n.role==4){n.ownerType=n.role==3?0:5;n.ownerPerson=n.role==3?0:1;n.ownerSlot=0;n.ownerGeneration=6;}
        if(catalog=="blood_catalog")for(unsigned tick=0;tick<256;++tick){s.blood=blood_direction::create({uint16_t(tick),1,4,50,50});if(unsigned(s.blood.direction)==row.at("direction").get<unsigned>())break;}
        if(catalog=="impact_catalog")for(unsigned tick=0;tick<256;++tick){s.impact=impact_variant::create({uint16_t(tick),1,4,50,50});if(unsigned(s.impact.variant)==row.at("variant").get<unsigned>())break;}
        auto prepare=[&](){auto in=g;in.source=r.source();p.draw=PrepareSpriteDraw(in);p.draw.source=nullptr;};prepare();
        if(CF1NativePoseSignature(p)!=row.at("native_signature"))throw std::runtime_error("independent C++ signature");
        const bool modern=!row.at("assets").empty() && !row.at("no_write").get<bool>() && (n.role || catalog=="blood_catalog" || catalog=="impact_catalog");
        const auto decision=registry.resolve(p,"",density,true,384,384*272);
        if(decision.decision!=(modern?SoldierArtDecision::Replace:SoldierArtDecision::KeepClassic))throw std::runtime_error("unexpected slot decision");
        if(modern){
            ++replaced;
            for(int variant=0;variant<7;++variant){
                // Native clip bounds are 352x232, not the 384x272 backing store.
                g.spriteX=variant==1?-1-g.modX:variant==2?340-g.modX:50;
                // Place the *prepared* top at -1/230; a fixed actor Y can put
                // a short shadow entirely below the visible native rectangle.
                g.spriteY=variant==3?(g.rows>1?-1:0)-g.modY+g.rows-16:
                    variant==4?230-g.modY+g.rows-16:50;
                g.rowsToSkip=variant==5 && g.rows>1?1:0;g.height=variant==6 && n.role!=3 && n.role!=4?3:0;prepare();
                if(!p.draw.visible)throw std::runtime_error("invisible fixture type="+std::to_string(s.type)+
                    " sheet="+std::to_string(s.sheet)+" frame="+std::to_string(s.frame)+" variant="+std::to_string(variant)+
                    " rows="+std::to_string(g.rows)+" modY="+std::to_string(g.modY));
                MissionLayerSequence scene;MissionLayerDestination dest;std::vector<uint8_t> indices(384*272);std::vector<uint32_t> backing(384*272);uint32_t colors[255]{};
                dest.initial={CaptureSurfaceDraw(indices.data(),indices.size(),colors,384,272,0,0),CaptureLayer(backing.data(),backing.size(),384,272,384),std::make_shared<const PresentationDestination>()};
                dest.saved=CaptureLayer(indices.data(),indices.size(),384,272,384);scene.destinations={dest};
                MissionLayer l;l.destination=dest.initial.destination;l.operation=MissionLayerOperation::Soldier;l.soldier=p;scene.layers={l};
                const auto composed=ComposeOrderedSoldierArt(scene,dest.initial.destination,density,[&](const PreparedSpriteDraw& q){return registry.resolve(q,"",density,true,384,384*272);});
                if(!composed.complete() || composed.replaced!=1)throw std::runtime_error("ordered edge/crop/height composition");++compositions;
            }
            g.spriteX=50;g.spriteY=50;g.rowsToSkip=0;g.height=0;prepare();
        }else ++kept;
        // Corruption is a bank failure, not absence of artwork, even for classic slots.
        if(slots==0){auto q=p;auto corrupt=std::make_shared<std::vector<uint8_t>>(*r.bytes);(*corrupt)[0]^=1;q.resource.bytes=corrupt;q.nativeAmiga8.bytes=corrupt;
            bool rejected=false;try{registry.resolve(q,"",density,true,384,384*272);}catch(const std::invalid_argument&){rejected=true;}
            if(!rejected)throw std::runtime_error("corrupt bank admitted");++rejections;}
        const std::string signature=row.at("native_signature");
        if(!negative.count(catalog)){
            auto bad=manifest;bool changed=false;
            for(auto& pose:bad[catalog]["poses"]){
                if(pose.at("format")!=1 || pose.at("type")!=s.type || pose.at("sheet")!=s.sheet || pose.at("frame")!=s.frame)continue;
                auto& sigs=pose["native_signatures"];if(sigs.size()<2)continue;
                for(auto it=sigs.begin();it!=sigs.end();++it)if(*it==signature){sigs.erase(it);changed=true;break;}
            }
            if(changed){
                const std::string path=dir+"negative-signature-"+catalog+".json";
                {std::ofstream out(path);out<<bad.dump();if(!out)throw std::runtime_error("negative fixture output");}
                const auto wrong=OrderedSoldierRegistry::Load(path);bool rejected=false;
                try{wrong.resolve(p,"",density,true,384,384*272);}catch(const std::invalid_argument&){rejected=true;}
                if(!rejected)throw std::runtime_error("allowlisted bank bypassed pose signature");
                negative.insert(catalog);++rejections;
            }
        }
        ++slots;
    }
    if(negative.size()!=4 || banks.size()!=2)throw std::runtime_error("negative coverage incomplete");
    std::cout<<"PASS M1P3 candidate density="<<density<<" slots="<<slots<<" modern="<<replaced<<" classic="<<kept
             <<" compositions="<<compositions<<" bank/signature-rejections="<<rejections<<"; not visual acceptance\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL M1P3 candidate: "<<e.what()<<'\n';return 1;}}
