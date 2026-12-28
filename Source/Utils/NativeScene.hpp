// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "NativeCamera.hpp"
#include "TerrainDraw.hpp"
#include <array>
#include <cstring>
#include <vector>
namespace openfodder {
constexpr size_t NativeSceneMaxWrites = 131072, NativeSceneMaxTiles = 2048;
constexpr uint32_t NativeSceneWideWidth = 576;
constexpr uint32_t NativeSceneWideOffsetY = 64;
struct NativeSceneWrite { uint32_t offset; uint8_t value, operation; uint16_t reserved; };
// operation: 0 replace (including zero), 1 bitwise OR, 2 Save, 3 Restore, 4 clear.
struct NativeSceneTile { uint32_t offset; uint16_t id, x, y, startX, startY, reserved; };
struct NativeSceneActor {
    uint32_t slot, order; uint64_t generation;
    int16_t type, sheet, frame, x, y, height, direction, animation;
};
// Qualified presentation replacement. Native writes remain in the packet and
// oracle; begin/end identify the original draw turn, never a final screenshot.
struct NativeScenePlayer {
    uint32_t begin=0,end=0,slot=0;
    uint64_t generation=0,scene=0;
    int16_t sheet=0,frame=0,x=0,y=0,sourceX=0,sourceY=0,width=0,height=0;
    int16_t originX=0,originY=0,clipX=0,clipY=0;
    uint32_t drawShadow=0;
    int16_t type=0; // 0 protagonists, 5 ordinary enemies, 23 opt-in blood.
    int16_t variant=0; // Blood direction only; consumes the existing two padding bytes.
};
static_assert(sizeof(NativeScenePlayer)==64,"Retain the native scene command ABI");
struct NativeSceneOwnedShadow {uint32_t slot=0;uint64_t generation=0,scene=0;};
struct NativeSceneHeader {
    uint32_t version = 2, valid = 0;
    uint64_t serial = 0;
    NativeCameraSample camera;
    uint32_t width = 0, height = 0, mapWidth = 0, mapHeight = 0, atlasBytes = 0;
    uint32_t tileCount = 0, writeCount = 0, actorCount = 0;
    uint32_t mapEntries = 0; // Packed source includes the native file header.
    int32_t originX = 0, originY = 0, mapBaseX = 0, mapBaseY = 0;
    std::array<uint32_t,256> palette{};
    uint32_t playerArt=0,playerCount=0;
    std::array<uint32_t,255> playerPaletteTarget{};
    uint32_t playerPaletteTransition=0;
    uint32_t ownedShadowCount=0;
};
struct NativeSceneFrame {
    NativeSceneHeader h;
    std::array<uint16_t,65536> map{};
    std::array<uint8_t,65536> atlas{};
    std::array<NativeSceneTile,NativeSceneMaxTiles> tiles{};
    std::array<NativeSceneActor,512> actors{};
    std::array<NativeSceneWrite,NativeSceneMaxWrites> writes{};
    std::array<NativeScenePlayer,512> players{};
    std::array<NativeSceneOwnedShadow,512> ownedShadows{};
};
inline bool ValidNativeScene(const NativeSceneHeader& h) {
    return (h.version == 2 || h.version == 3) && h.valid && h.width && h.height && h.width <= 1024 && h.height <= 1024 &&
        h.mapWidth && h.mapHeight && h.mapWidth <= 256 && h.mapHeight <= 256 &&
        h.mapEntries >= size_t(h.mapWidth)*h.mapHeight && h.mapEntries <= 65536 &&
        h.atlasBytes <= 65536 && h.atlasBytes >= 128 && h.tileCount <= NativeSceneMaxTiles &&
        h.writeCount <= NativeSceneMaxWrites && h.actorCount <= 512 && h.playerCount <= 512 && h.playerArt <= 1 && h.playerPaletteTransition <= 1 && h.ownedShadowCount<=512;
}
inline void CopyNativeScene(NativeSceneFrame& to, const NativeSceneFrame& from) {
    to.h = from.h;
    if (!ValidNativeScene(to.h)) return;
    std::copy_n(from.map.begin(), to.h.mapEntries, to.map.begin());
    std::copy_n(from.atlas.begin(), to.h.atlasBytes, to.atlas.begin());
    std::copy_n(from.tiles.begin(), to.h.tileCount, to.tiles.begin());
    std::copy_n(from.actors.begin(), to.h.actorCount, to.actors.begin());
    std::copy_n(from.writes.begin(), to.h.writeCount, to.writes.begin());
    std::copy_n(from.players.begin(), to.h.playerCount, to.players.begin());
    std::copy_n(from.ownedShadows.begin(), to.h.ownedShadowCount, to.ownedShadows.begin());
}
inline uint8_t NativeSceneTilePixel(const NativeSceneFrame& f, uint16_t id, int x, int y) {
    if (id > 0x1c0) id = 0;
    uint8_t value = 0;
    for (unsigned p=0; p<4; ++p) {
        const size_t offset = size_t(id)*128 + p*32 + y*2 + x/8;
        if (offset >= f.h.atlasBytes) return 0;
        if (f.atlas[offset] & (0x80 >> (x%8))) value |= uint8_t(1 << p);
    }
    return value;
}
inline uint32_t NativeSceneColor(const NativeSceneHeader& h, uint8_t index) {
    return index && index != 255 ? h.palette[index] | 0xff000000u : 0xff000000u;
}
// Small indexed reference canvas, never an output-resolution raster or a final
// classic screenshot. Replays source operations in their native order.
class NativeSceneComposition {
    TerrainDraw terrain;
    std::shared_ptr<std::vector<uint8_t>> atlas;
    std::vector<uint8_t> saved, savedMask;
public:
    std::vector<uint8_t> indices, mask;
    std::vector<uint32_t> overlay;
    bool compose(const NativeSceneFrame& f,uint32_t writeLimit=UINT32_MAX) {
        if (!ValidNativeScene(f.h)) return false;
        if(!atlas)atlas=std::make_shared<std::vector<uint8_t>>();
        const size_t count = size_t(f.h.width)*f.h.height;
        indices.assign(count,0); mask.assign(count,0); saved.resize(count); savedMask.resize(count);
        atlas->assign(f.atlas.begin(), f.atlas.begin()+f.h.atlasBytes);
        terrain.format = TerrainFormat::Amiga; terrain.base = atlas; terrain.tiles.clear();
        for (size_t i=0; i<f.h.tileCount; ++i) {
            const auto& t=f.tiles[i];
            // Native overscan may cross a row in the packed canvas. Validate
            // the actual flat extent, rather than imposing a new rectangle.
            if (t.startX>15 || t.startY>15 || (size_t(t.y)+15-t.startY)*f.h.width+t.x+15>=count) return false;
            terrain.tiles.push_back({t.id,t.x,t.y,t.startX,t.startY,t.offset});
        }
        if(f.h.version==3){
            // Presentation-only canvas: sample the same packed map, without
            // reproducing the native row spill outside its visible crop.
            for(unsigned y=0;y<f.h.height;++y)for(unsigned x=0;x<f.h.width;++x){
                const int mx=f.h.originX+int(x)-f.h.mapBaseX,my=f.h.originY+int(y)-f.h.mapBaseY;
                if(mx<0 || my<0)continue;
                const size_t at=size_t(my/16)*f.h.mapWidth+unsigned(mx/16);
                if(unsigned(mx/16)<f.h.mapWidth+2 && at<f.h.mapEntries)
                    indices[size_t(y)*f.h.width+x]=NativeSceneTilePixel(f,f.map[at]&0x1ff,mx%16,my%16);
            }
        }else RasterizeTerrain(terrain,indices.data(),f.h.width,count);
        saved = indices; std::fill(savedMask.begin(),savedMask.end(),0);
        for (size_t i=0; i<std::min(f.h.writeCount,writeLimit); ++i) {
            const auto& w=f.writes[i];
            if (w.operation==2) { saved=indices; savedMask=mask; }
            else if (w.operation==3) { indices=saved; mask=savedMask; }
            else if (w.operation==4) {
                std::fill(indices.begin(),indices.end(),w.value); std::fill(mask.begin(),mask.end(),1);
                saved=indices; savedMask=mask;
            } else {
                if (w.operation>1 || w.offset>=count) return false;
                if (w.operation) indices[w.offset]|=w.value; else indices[w.offset]=w.value;
                mask[w.offset]=1;
            }
        }
        overlay.resize(count);
        for (size_t i=0; i<count; ++i) overlay[i]=mask[i]?NativeSceneColor(f.h,indices[i]):0;
        return true;
    }
};
} // namespace openfodder
