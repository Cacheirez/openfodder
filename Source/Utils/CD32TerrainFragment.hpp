// GPL-3.0-or-later. Opt-in, one original mapm1 grass cell; no simulation state.
#pragma once
#include "TerrainDraw.hpp"
#include "ContentSHA256.hpp"
#include <stdexcept>
namespace openfodder {
struct CD32TerrainFragment {
    unsigned density=0;
    std::shared_ptr<const std::vector<uint32_t>> pixels;
};
inline const char* CD32TerrainMapSHA() {
    return "beaa98ceb501a08a0cb710dde361b9d7a7be16c08a411c229b15d7f18d27b13f";
}
template<class Colors>
inline void ValidateCD32TerrainPalette(const Colors& colors) {
    std::vector<uint8_t> bytes;bytes.reserve(64);
    // Indexed RGB has no alpha. SDL's fade target carries FF whereas the
    // retained native palette carries 00; compare the same 24 RGB bits.
    for(size_t i=0;i<16;++i)for(unsigned shift:{0u,8u,16u,24u})bytes.push_back(uint8_t((colors[i]&0xffffffu)>>shift));
    if(SoldierSHA256(bytes)!="379d869ae3ebc1ce77ca59aa4f90a98ffcd7f06fb0eee7c562a36ffd19db7284")
        throw std::invalid_argument("CD32 terrain palette identity");
}
inline void ValidateCD32TerrainArt(const CD32TerrainFragment& art) {
    if((art.density!=8 && art.density!=12) || !art.pixels ||
       art.pixels->size()!=256u*art.density*art.density)
        throw std::invalid_argument("CD32 terrain art geometry");
    std::vector<uint8_t> rgba;rgba.reserve(art.pixels->size()*4);
    for(auto p:*art.pixels){
        if((p>>24)!=255)throw std::invalid_argument("CD32 terrain opaque art");
        rgba.insert(rgba.end(),{uint8_t(p>>16),uint8_t(p>>8),uint8_t(p),uint8_t(p>>24)});
    }
    const char* expected=art.density==8?
        "42389e17e46513ea9c46ecb20211973587643032a1120e88cfdc49276c54fd56":
        "d55fc0cc310f62c4367d19a8927ad4ac3644ad178307caae43f1abc4d1b3cb44";
    if(SoldierSHA256(rgba)!=expected)throw std::invalid_argument("CD32 terrain art identity");
}
// Every native OR write, including writes which leave the same indexed color.
// A zero bit makes no write. Preserve partial-row plane stepping and linear
// border addressing exactly; the independent classic replay remains the oracle.
template<class Write>
inline void ReplayCD32TerrainTile(const TerrainDraw& draw,const TerrainTile& tile,
        size_t width,size_t size,const Write& write) {
    if(draw.format!=TerrainFormat::Amiga || !draw.base || !width || size%width ||
       tile.startX>=16 || tile.startY>=16 || tile.x>width+16 || tile.y>=size/width ||
       tile.y+15-tile.startY>=size/width ||
       (tile.y+15-tile.startY)*width+tile.x+15>=size ||
       (size_t(tile.id)+1)*128>draw.base->size())
        throw std::invalid_argument("CD32 terrain native geometry");
    size_t source=size_t(tile.id)*128+tile.startY*2;
    for(unsigned plane=0;plane<4;++plane)for(size_t row=tile.startY;row<16;++row){
        uint16_t bits=uint16_t((uint16_t((*draw.base)[source])<<8)|(*draw.base)[source+1]);
        source+=2;bits<<=tile.startX;
        for(size_t x=tile.startX;x<16;++x){
            if(bits&0x8000)write((tile.y+row-tile.startY)*width+tile.x+x,uint8_t(1u<<plane));
            bits<<=1;
        }
    }
}
inline void ValidateCD32TerrainAtlas(const TerrainDraw& draw) {
    if(draw.format!=TerrainFormat::Amiga || !draw.base || draw.base->size()!=51072 ||
       SoldierSHA256(*draw.base)!="267c6e0b6dfce195e716eaa50be59b90feeb7876f1b1cfc802032097bc9bd8e6")
        throw std::invalid_argument("CD32 terrain atlas identity");
}
} // namespace openfodder
