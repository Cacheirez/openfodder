// GPL-3.0-or-later. Compare private diagnostic decode with production rasterizer.
#include "Utils/TerrainDraw.hpp"
#include "Utils/SoldierVariant.hpp"
#include "Utils/json.hpp"
#include <fstream>
#include <iostream>
#include <iterator>
int main(int argc,char** argv) {
    if(argc!=3)return 2;
    const std::string folder=argv[1];
    std::ifstream input(folder+"/terrain-snapshot.json");nlohmann::json j;input>>j;
    std::ifstream expected(argv[2]);nlohmann::json check;expected>>check;
    const std::string name=j.at("base_file");
    if(name.find('/')!=std::string::npos || name.find('\\')!=std::string::npos)return 3;
    std::ifstream bytes(folder+"/"+name,std::ios::binary);
    auto bank=std::make_shared<std::vector<uint8_t>>(std::istreambuf_iterator<char>(bytes),std::istreambuf_iterator<char>());
    if(bank->size()!=j.at("base_bytes").get<size_t>() || openfodder::SoldierSHA256(*bank)!=j.at("base_sha256"))return 4;
    const size_t w=j.at("surface_width"),h=j.at("surface_height");
    if(j.at("format")!=1 || w<16 || h<16 || w>1024 || h>1024 || j.at("tiles").size()>1024)return 5;
    openfodder::TerrainDraw terrain;terrain.format=openfodder::TerrainFormat::Amiga;terrain.base=bank;
    for(const auto& t:j.at("tiles")) {
        const uint16_t id=t.at("id"),sx=t.at("start_x"),sy=t.at("start_y");
        const size_t x=t.at("x"),y=t.at("y");
        // Native extra border columns may cross a scanline in the backing store.
        // Validate the actual linear address, not a stricter invented rectangle.
        if(sx>=16 || sy>=16 || (size_t(id)+1)*128>bank->size() ||
           x>w+16 || y>h || (y+15-sy)*w+x+15>=w*h)return 6;
        terrain.tiles.push_back({id,x,y,sx,sy});
    }
    std::vector<uint8_t> pixels(w*h);
    openfodder::RasterizeTerrain(terrain,pixels.data(),w,pixels.size());
    if(openfodder::SoldierSHA256(pixels)!=check.at("effective_indices_sha256"))return 7;
    std::cout<<"PASS: diagnostic native decode equals production RasterizeTerrain; "<<terrain.tiles.size()<<" draws, "<<pixels.size()<<" indices\n";
}
