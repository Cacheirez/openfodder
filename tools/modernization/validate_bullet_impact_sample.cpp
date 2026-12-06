// GPL-3.0-or-later. Standalone F0 fixture, not a production impact catalog.
// Reuses the qualified native/composition cases; no runtime activation.
#include "Utils/OrderedSoldierRegistry.hpp"
#include <iostream>
using namespace openfodder;
static nlohmann::json read(const std::string& path){std::ifstream in(path);if(!in)throw std::runtime_error("missing candidate input");nlohmann::json j;in>>j;return j;}
static void option(const char* key,const char* value){
#ifdef _WIN32
    _putenv_s(key,value);
#else
    setenv(key,value,1);
#endif
}
int main(int argc,char** argv){try{
    if(argc!=6)throw std::invalid_argument("usage: impact-sample-validator sample density native-evidence pc-banks amiga-banks");
    const std::string dir=std::string(argv[1])+"/";const auto manifest=read(dir+"manifest.json");
    const unsigned density=unsigned(std::stoul(argv[2]));if(density!=8 && density!=12)throw std::invalid_argument("sample density");const auto rows=read(argv[3]);
    if(rows.size()!=8)throw std::runtime_error("blood evidence completeness");
    if(manifest.at("pose").at("type")!=6 || manifest.at("pose").at("sheet")!=150 || manifest.at("pose").at("frame")!=0 || !manifest.at("bindings").empty())throw std::invalid_argument("unactivated impact F0 only");
    OrderedSoldierAsset paint;paint.decision=SoldierArtDecision::Replace;paint.width=16;paint.height=6;paint.density=density;
    bool loaded=false;
    for(const auto& item:manifest.at("assets"))if(item.at("density")==density){
        if(loaded || item.at("width")!=16 || item.at("height")!=6)throw std::invalid_argument("sample asset dimensions");
        const std::string file=item.at("file"),hash=item.at("sha256");
        if(file.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789-.")!=std::string::npos)throw std::invalid_argument("sample asset path");
        std::ifstream input(dir+file,std::ios::binary|std::ios::ate);const size_t count=16*6*density*density;
        if(!input || input.tellg()!=std::streamoff(count*4))throw std::runtime_error("sample RGBA extent");
        input.seekg(0);std::vector<uint8_t> raw(count*4);input.read(reinterpret_cast<char*>(raw.data()),raw.size());
        if(!input || SoldierSHA256(raw)!=hash)throw std::runtime_error("sample RGBA digest");
        auto pixels=std::make_shared<std::vector<uint32_t>>(count);
        for(size_t i=0;i<count;++i){const auto* c=raw.data()+4*i;(*pixels)[i]=(uint32_t(c[3])<<24)|(uint32_t(c[0])<<16)|(uint32_t(c[1])<<8)|c[2];}
        paint.pixels=pixels;loaded=true;
    }
    if(!loaded)throw std::runtime_error("sample asset absent");
    const bool directional=false;
    size_t compositions=0;std::set<std::pair<int,int>> seen;
    for(const auto& row:rows){
        const int fmt=row.at("format"),frame=row.at("frame");if(frame!=0)continue;
        if(fmt<0 || fmt>1 || frame<0 || frame>3 || !seen.emplace(fmt,frame).second)throw std::runtime_error("blood evidence slot");
        const std::string sha=row.at("resource_sha256"),file=row.at("resource_file");
        if(sha.size()!=64 || sha.find_first_not_of("0123456789abcdef")!=std::string::npos || file!=sha+".bin")throw std::runtime_error("blood bank path");
        std::ifstream in(std::string{argv[fmt+4]}+"/"+file,std::ios::binary|std::ios::ate);
        if(!in || in.tellg()<=0 || in.tellg()>1024*1024)throw std::runtime_error("blood bank bounds");
        auto bytes=std::make_shared<std::vector<uint8_t>>(size_t(in.tellg()));in.seekg(0);
        if(!in.read(reinterpret_cast<char*>(bytes->data()),bytes->size()) || SoldierSHA256(*bytes)!=sha)throw std::runtime_error("blood bank SHA");
        PreparedSpriteDraw p;auto& s=p.soldier;auto& g=s.geometry;auto& r=p.resource;auto& n=p.nativeAmiga8;
        s.valid=true;s.scene=1;s.generation=2;s.interval=3;s.slot=4;s.type=6;s.sheet=0x96;s.frame=frame;s.segment=1;
        g.format=SpriteDrawFormat(fmt);g.columns=fmt?2:16;g.rows=6;g.palette=fmt?0:176;g.spriteX=30;g.spriteY=30;g.xBias=0;
        r.bytes=bytes;r.offset=(fmt?2272:9088)+frame*(fmt?2:8);r.palette=g.palette;r.generation=5;
        r.layout={g.format,320,row.at("layout_height").get<uint16_t>(),uint8_t(fmt?4:1)};
        n={s.type,s.sheet,s.frame,s.segment,uint16_t(r.offset),g.columns,g.rows,g.modX,g.modY,s.scene,s.generation,s.slot,r.generation,r.bytes};
        n.cf1=true;n.role=0;n.frameOffset=r.offset;n.layout=r.layout;n.palette=r.palette;
        if(CF1NativePoseSignature(p)!=row.at("signature"))throw std::runtime_error("blood native signature");
        for(unsigned direction=0;direction<(directional?2u:1u);++direction)for(int variant=0;variant<7;++variant){
            if(directional)for(unsigned tick=0;tick<256;++tick){
                s.blood=blood_direction::create({uint16_t(tick),1,uint16_t(s.slot),30,30});
                if(unsigned(s.blood.direction)==direction)break;
            }
            g.height=variant==1?11:6;g.rowsToSkip=variant==2?1:0;g.spriteX=variant==3?-1:variant==4?340:30;g.spriteY=variant==5?220:30;
            auto input=g;input.source=r.source();p.draw=PrepareSpriteDraw(input);p.draw.source=nullptr;
            if(!p.draw.visible)throw std::runtime_error("blood fixture invisible");
            auto resolver=[&](const PreparedSpriteDraw& draw){
                if(draw.soldier.type!=6 || draw.soldier.sheet!=0x96 || draw.soldier.frame!=0 || draw.nativeAmiga8.role!=0)throw std::invalid_argument("fixture outside impact F0");
                ValidateCF1NativeSprite(draw,384,384*272);
                if(CF1NativePoseSignature(draw)!=row.at("signature"))throw std::runtime_error("fixture native raster changed");
                return paint; // Explicit fixture authorization; no production catalog is claimed.
            };
            const auto asset=resolver(p);
            if(asset.decision!=SoldierArtDecision::Replace || asset.groundShadow.pixels)throw std::runtime_error("blood candidate not modern independent effect");
            MissionLayerSequence scene;MissionLayerDestination dest;std::vector<uint8_t> pixels(384*272,0);std::vector<uint32_t> backing(384*272,0);uint32_t colors[255]{};
            colors[0]=0xff112233;colors[14]=colors[190]=0xff500000;colors[15]=colors[191]=0xfff00000;
            dest.initial={CaptureSurfaceDraw(pixels.data(),pixels.size(),colors,384,272,0,0),CaptureLayer(backing.data(),backing.size(),384,272,384),std::make_shared<const PresentationDestination>()};
            dest.saved=CaptureLayer(pixels.data(),pixels.size(),384,272,384);scene.destinations={dest};
            MissionLayer layer;layer.destination=dest.initial.destination;layer.operation=MissionLayerOperation::Soldier;layer.soldier=p;scene.layers={layer};
            if(variant==6){auto second=layer;second.soldier.soldier.slot=5;second.soldier.nativeAmiga8.slot=5;
                if(directional)for(unsigned tick=0;tick<256;++tick){
                    second.soldier.soldier.blood=blood_direction::create({uint16_t(tick),1,5,30,30});
                    if(unsigned(second.soldier.soldier.blood.direction)!=direction)break;
                }
                scene.layers.push_back(second);}
            const auto composed=ComposeOrderedSoldierArt(scene,dest.initial.destination,density,resolver);
            if(!composed.complete() || composed.replaced!=(variant==6?2u:1u))throw std::runtime_error("blood ordered composition incomplete");
            ++compositions;
        }
    }
    std::cout<<"PASS standalone impact F0: density="<<density<<" slots="<<seen.size()<<" directions="<<(directional?2:1)<<" ordered_compositions="<<compositions<<"; native banks, actual authored sample, impact height/crop/edges and two effects; catalog/runtime integration NOT exercised\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL blood candidate: "<<e.what()<<'\n';return 1;}}
