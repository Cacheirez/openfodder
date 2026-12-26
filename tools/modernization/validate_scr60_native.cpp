// GPL-3.0-or-later. SCR60.1 private-map baseline, no SDL/gameplay/HD resource changes.
#include "Utils/TerrainDraw.hpp"
#include "Amiga/dernc.hpp"
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <utility>
using namespace openfodder;
static void require(bool b,const char* why){if(!b)throw std::runtime_error(why);}
static uint32_t be32(const uint8_t* b){return uint32_t(b[0])<<24|uint32_t(b[1])<<16|uint32_t(b[2])<<8|b[3];}
static std::vector<uint8_t> load(const std::string& p){
    std::ifstream in(p,std::ios::binary|std::ios::ate);
    require(bool(in) && in.tellg()>0 && in.tellg()<1024*1024,"fixture file bounds");
    const auto size=size_t(in.tellg());in.seekg(0);std::vector<uint8_t> b(size);
    require(bool(in.read(reinterpret_cast<char*>(b.data()),b.size())),"fixture read");return b;
}
static std::vector<uint8_t> unpack(const std::string& p){
    auto packed=load(p);
    require(packed.size()>=18 && be32(packed.data())==0x524e4301u,"RNC signature");
    const auto size=be32(packed.data()+4);require(size>0 && size<=1024*1024,"RNC output bound");
    std::vector<uint8_t> bytes(size);
    require(rnc_unpack_bounded(packed.data(),packed.size(),bytes.data(),bytes.size())==long(size),"RNC decode");
    return bytes;
}
int main(int argc,char** argv){try{
    require(argc==2,"usage: native-probe verified-private-CD32-directory");
    const std::string root=std::string(argv[1])+"/";
    auto map=load(root+"mapm2.map");
    require(map.size()==96+46*36*2 && map[84]==0 && map[85]==46 && map[86]==0 && map[87]==36,"map geometry");
    auto bank=std::make_shared<std::vector<uint8_t>>(unpack(root+"junbase.blk"));
    const auto sub=unpack(root+"junsub0.blk");
    bank->insert(bank->end(),sub.begin(),sub.end()); // cGraphics_Amiga::Tile_Prepare_Gfx
    for(size_t i=96;i<map.size();i+=2)std::swap(map[i],map[i+1]); // loadCF1Map
    const std::pair<int,int> route[]={{16,0},{31,0},{32,0},{64,0},{64,15},{64,16},{64,64},
        {96,96},{128,128},{128,128},{96,96},{16,0},{416,0},{432,0},{432,351},{16,351},{16,0}};
    // Same internal allocation used by existing retained composition controls.
    // Viewport is a separate 288x225 crop; do not claim a live SDL output.
    const size_t width=352,height=364;
    uint64_t aggregate=14695981039346656037ull;
    for(const auto& p:route){
        require(p.first>=16 && p.first<=432 && p.second>=0 && p.second<=351,"camera bounds");
        const int64_t offset=96-8-46*2+(p.first/16)*2+(p.second/16)*46*2;
        const auto draw=PrepareTerrain(map,offset,46,16,21,p.second%16,p.first%16,TerrainFormat::Amiga,bank);
        // Check before invoking the deliberately unchecked native kernel.
        for(const auto& t:draw.tiles){
            require(t.startX<16 && t.startY<16,"tile offsets");
            const auto last=(t.y+15-t.startY)*width+t.x+15;
            require(last<width*height,"native target bounds");
            require((size_t(t.id)<<7)+4*(16-t.startY)*2+t.startY*2<=bank->size(),"atlas bounds");
        }
        std::vector<uint8_t> pixels(width*height,0x77),again(width*height,0x22);
        RasterizeTerrain(draw,pixels.data(),width,pixels.size());
        RasterizeTerrain(draw,again.data(),width,again.size());
        require(pixels==again,"native clear/repeat control");
        for(auto b:pixels){aggregate^=b;aggregate*=1099511628211ull;}
    }
    std::cout<<"PASS native camera fixture: 17 samples, 34 rasters, fnv64="<<aggregate<<"\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL SCR60 native fixture: "<<e.what()<<'\n';return 1;}}
