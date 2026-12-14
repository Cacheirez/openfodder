// GPL-3.0-or-later. Private native data; real registry and ordered compositor.
#include "Utils/OrderedSoldierRegistry.hpp"
#include <iostream>
#include <iterator>
using namespace openfodder;
using Json=nlohmann::json;
static void require(bool b,const char* why){if(!b)throw std::runtime_error(why);}
template<class F>static void reject(F f){bool bad=false;try{f();}catch(const std::exception&){bad=true;}require(bad,"expected rejection");}
int main(int argc,char** argv){try{
    require(argc==3 || argc==4,"usage: validator candidate snapshot-directory [private-preview.ppm]");
    const std::string dir=argv[2];std::ifstream input(dir+"/terrain-snapshot.json");Json j;input>>j;
    const std::string name=j.at("base_file");require(name.find_first_of("/\\")==std::string::npos,"native path");
    std::ifstream bytes(dir+"/"+name,std::ios::binary);
    auto bank=std::make_shared<std::vector<uint8_t>>(std::istreambuf_iterator<char>(bytes),std::istreambuf_iterator<char>());
    require(SoldierSHA256(*bank)==j.at("base_sha256"),"native SHA");
    TerrainDraw draw;draw.format=TerrainFormat::Amiga;draw.base=bank;
    size_t row=0,col=0,lastY=0;
    for(const auto& t:j.at("tiles")){
        const size_t y=t.at("y");if(y!=lastY){++row;col=0;lastY=y;}
        const int64_t offset=j.at("context").at("map_offset_bytes").get<int64_t>()+int64_t(row*38+col*2);
        draw.tiles.push_back({t.at("id"),t.at("x"),y,t.at("start_x"),t.at("start_y"),offset});++col;
    }
    const auto registry=OrderedSoldierRegistry::Load(std::string(argv[1])+"/candidate-manifest.json");
    const auto art=registry.cd32TerrainFragment();ValidateCD32TerrainArt(art);ValidateCD32TerrainAtlas(draw);
    const unsigned d=art.density;const size_t w=352,h=364;
    std::vector<uint8_t> indices(w*h,7);std::vector<uint32_t> backing(w*h);uint32_t colors[255]{};
    for(size_t i=0;i<255;++i)colors[i]=j.at("colors")[i];ValidateCD32TerrainPalette(colors);
    for(size_t i=0;i<16;++i)colors[i]|=0xff000000u;ValidateCD32TerrainPalette(colors);
    for(size_t i=0;i<16;++i)colors[i]&=0xffffffu;
    MissionLayerDestination dest;
    dest.initial={CaptureSurfaceDraw(indices.data(),indices.size(),colors,w,h,0,0),CaptureLayer(backing.data(),backing.size(),w,h,w),std::make_shared<const PresentationDestination>()};
    dest.saved=CaptureLayer(indices.data(),indices.size(),w,h,w);
    MissionLayer layer;layer.destination=dest.initial.destination;layer.operation=MissionLayerOperation::Terrain;layer.terrain=draw;
    MissionLayerSequence scene;scene.destinations={dest};scene.layers={layer};
    auto compose=[&](const MissionLayerSequence& s,const CD32TerrainFragment* a,size_t budget=64u*1024u*1024u){return ComposeOrderedSoldierArt(s,dest.initial.destination,d,[](const PreparedSpriteDraw&){return OrderedSoldierAsset{};},budget,a);};
    const auto classic=compose(scene,nullptr),modern=compose(scene,&art);
    require(classic.cells.empty() && modern.terrainReplaced==1 && modern.cells.size()==256,"one fixed grass patch");
    require(classic.background.pixels==modern.background.pixels && !modern.complete(),"independent classic indices and no body claim");
    for(size_t y=0;y<16;++y)for(size_t x=0;x<16;++x){
        const auto& cell=modern.cells.at((48+y)*w+208+x);
        for(size_t py=0;py<d;++py)for(size_t px=0;px<d;++px)
            require(cell[py*d+px]==(*art.pixels)[(y*d+py)*16*d+x*d+px],"HD position/source");
    }
    if(argc==4){
        require(!std::ifstream(argv[3]).good(),"preserve preview");
        std::ofstream out(argv[3],std::ios::binary);
        // Read actual composed cells, without building an overlay on a final
        // classic screenshot. Three-by-three native neighbourhood, two panels.
        out<<"P6\n"<<96*d<<' '<<48*d<<"\n255\n";
        for(size_t y=0;y<48*d;++y)for(size_t panel=0;panel<2;++panel)for(size_t x=0;x<48*d;++x){
            const auto& frame=panel?modern:classic;
            const size_t n=(32+y/d)*w+192+x/d;
            auto color=frame.background.pixels[n];const auto cell=frame.cells.find(n);
            if(cell!=frame.cells.end())color=cell->second[(y%d)*d+x%d];
            const char rgb[]={char(color>>16),char(color>>8),char(color)};out.write(rgb,3);
        }
        require(bool(out),"preview output");
        std::cout<<"PASS private ordered-compositor neighbourhood diagnostic; not a game screenshot or visual acceptance\n";
        return 0;
    }
    size_t compositions=2,kernels=0,rejections=0;
    // Every native crop pair, including original row wrapping and partial planes.
    for(unsigned sy=0;sy<16;++sy)for(unsigned sx=0;sx<16;++sx){
        TerrainDraw one;one.format=TerrainFormat::Amiga;one.base=bank;one.tiles={{0,344,16,uint16_t(sx),uint16_t(sy),192}};
        std::vector<uint8_t> a(w*h,23),b(w*h,23);std::fill(b.begin(),b.end(),0);
        RasterizeTerrain(one,a.data(),w,a.size());
        ReplayCD32TerrainTile(one,one.tiles[0],w,b.size(),[&](size_t n,uint8_t v){b[n]|=v;});
        require(a==b,"native crop/write equivalence");++kernels;
        auto s=scene;s.layers[0].terrain=one;const auto frame=compose(s,&art);
        require(frame.background.pixels==compose(s,nullptr).background.pixels,"cropped indexed equivalence");
        if(sy)require(frame.terrainCroppedClassic==1 && frame.cells.empty(),"partial native row stays classic");
        else require(frame.terrainReplaced==1,"horizontal crop follows selected tile");
        compositions+=2;
    }
    MissionLayer write;write.destination=dest.initial.destination;write.operation=MissionLayerOperation::Pixels;
    const auto at=48*w+208;
    auto nativeIndices=indices;RasterizeTerrain(draw,nativeIndices.data(),w,nativeIndices.size());
    for(uint8_t value:{uint8_t(0),nativeIndices[at]})for(bool bitOr:{false,true}){
        auto s=scene;write.pixels.writes={{ptrdiff_t(at),value,bitOr}};s.layers.push_back(write);
        require(compose(s,&art).cells.count(at)==0,"later zero/equal/OR write erases HD");++compositions;
    }
    auto overlap=scene;
    overlap.layers[0].terrain.tiles.push_back({0,208,48,0,0,-1});
    const auto covered=compose(overlap,&art);
    for(size_t y=0;y<16;++y)for(size_t x=0;x<16;++x){
        const auto n=(48+y)*w+208+x;
        require(covered.cells.count(n)==size_t(nativeIndices[n]==0),"later equal native terrain OR erases HD exactly on its writes");
    }
    require(covered.background.pixels==classic.background.pixels,"overlap preserves native indexed result");++compositions;
    MissionLayer save;save.destination=dest.initial.destination;save.operation=MissionLayerOperation::Save;
    MissionLayer restore=save;restore.operation=MissionLayerOperation::Restore;
    auto s=scene;s.layers.push_back(save);s.layers.push_back(write);s.layers.push_back(restore);
    require(compose(s,&art).cells==modern.cells,"Save Restore preserves HD patch");++compositions;
    auto clear=save;clear.operation=MissionLayerOperation::Clear;s=scene;s.layers.push_back(clear);s.layers.push_back(restore);
    require(compose(s,&art).cells.empty(),"Clear resets saved HD patch");++compositions;
    s=scene;auto wrong=std::make_shared<std::vector<uint8_t>>(*bank);(*wrong)[0]^=1;s.layers[0].terrain.base=wrong;
    reject([&]{compose(s,&art);});++rejections;
    s=scene;s.layers[0].terrain.tiles[0].startX=16;reject([&]{compose(s,&art);});++rejections;
    s=scene;for(auto& t:s.layers[0].terrain.tiles)if(t.mapByteOffset==192)t.id=1;reject([&]{compose(s,&art);});++rejections;
    reject([&]{compose(scene,&art,4);});++rejections;
    auto badArt=art;badArt.density=1;reject([&]{ValidateCD32TerrainArt(badArt);});++rejections;
    auto badPixels=std::make_shared<std::vector<uint32_t>>(*art.pixels);(*badPixels)[0]^=1;badArt=art;badArt.pixels=badPixels;
    reject([&]{ValidateCD32TerrainArt(badArt);});++rejections;
    colors[0]^=1;reject([&]{ValidateCD32TerrainPalette(colors);});++rejections;
    std::cout<<"PASS terrain "<<d<<"x: "<<kernels<<" crop kernels, "<<compositions<<" compositions, "<<rejections<<" rejections; one map cell only\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
