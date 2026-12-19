// GPL-3.0-or-later. Stable content identity; never a process generation or pointer.
#pragma once
#include "OrderedSoldierArt.hpp"
#include "ContentSHA256.hpp"
#include <string>
namespace openfodder {
inline std::string SoldierVariantKey(const PreparedSpriteDraw& p,const std::array<uint32_t,255>& colors) {
    const auto& s=p.soldier;const auto& g=s.geometry;const auto& r=p.resource;
    if(!s.valid || !r || g.source || g.format!=r.layout.format || p.draw.format!=g.format ||
       p.draw.palette!=g.palette)throw std::invalid_argument("soldier variant snapshot");
    const bool pc=g.format==SpriteDrawFormat::PC;
    const size_t stride=pc?160:r.layout.width/8;
    const int columns=pc?g.columns/2:(g.columns-1)*2;
    const size_t planes=pc?1:r.layout.planes;
    if((!pc && g.format!=SpriteDrawFormat::Amiga8) || !stride || columns<=0 ||
       size_t(columns)>stride || g.rows<=0 || g.rows>272 || !planes || planes>8 ||
       (!pc && (r.layout.width!=320 || !r.layout.height)))throw std::invalid_argument("soldier variant layout");
    const size_t last=(planes-1)*size_t(r.layout.height)*40+(size_t(g.rows)-1)*stride+size_t(columns);
    if(last>r.available())throw std::out_of_range("soldier variant resource extent");
    std::vector<uint8_t> bytes;
    auto value=[&](uint64_t v){for(unsigned i=0;i<8;++i)bytes.push_back(uint8_t(v>>(8*i)));};
    // Fixed-width LE metadata. Position, scene/slot/generation, clipping and clock
    // are absent: they do not select another artwork or animation phase.
    for(int64_t v:{int64_t(1),int64_t(g.format),int64_t(s.type),int64_t(s.personType),int64_t(s.sheet),
        int64_t(s.frame),int64_t(s.animation),int64_t(s.segment),int64_t(s.inVehicle),int64_t(s.pendingDestroy),
        int64_t(r.offset),int64_t(r.layout.width),int64_t(r.layout.height),int64_t(r.layout.planes),
        int64_t(r.palette),int64_t(g.palette),int64_t(g.columns),int64_t(g.rows),int64_t(g.modX),int64_t(g.modY)})value(uint64_t(v));
    for(size_t plane=0;plane<planes;++plane)for(size_t y=0;y<size_t(g.rows);++y){
        const auto first=r.source()+plane*size_t(r.layout.height)*40+y*stride;
        bytes.insert(bytes.end(),first,first+columns);
    }
    // Effective presentation colors, not a palette slot ID or fade target.
    for(auto color:colors)value(color&0xffffffu);
    return SoldierSHA256(std::move(bytes));
}
} // namespace openfodder
