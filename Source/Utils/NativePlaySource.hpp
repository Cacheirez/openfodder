// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "NativePlayFeed.hpp"
#include "IndexedProducer.hpp"
#include <memory>
#include <mutex>
#include <cstdlib>
#include <atomic>
namespace openfodder {
class NativePlaySource {
    std::mutex pixelsMutex;
    std::unique_ptr<NativePlayScreen> image;
    const uint8_t* cursorSurface=nullptr;
    int left=0,top=0,cw=0,ch=0;
    std::array<uint8_t,4096> under{},paint{},coverage{};
public:
    NativePlayFeed feed;
    std::atomic<bool> disconnected{false};
    uint64_t hudFrames=0,uiFrames=0,cursors=0,inputEvents=0;
    NativePlaySource():feed(std::getenv("OPENFODDER_PLAY_FEED"),false){if(feed.valid())try{image.reset(new NativePlayScreen);}catch(const std::bad_alloc&){} }
    ~NativePlaySource(){if(image)std::fprintf(stderr,"NATIVE_PLAY_SOURCE: hud=%llu ui=%llu cursor=%llu events=%llu disconnected=%d\n",
        (unsigned long long)hudFrames,(unsigned long long)uiFrames,(unsigned long long)cursors,(unsigned long long)inputEvents,int(disconnected));}
    bool valid()const{return image && !disconnected;}
    void cursor(const SpriteDrawState& source,const SpriteRasterLayout& layout,const uint32_t* palette,int dx,int dy,
                const uint8_t* surface,size_t stride,size_t height){
        if(!valid())return;std::lock_guard<std::mutex> lock(pixelsMutex);
        auto draw=source;draw.x=draw.y=0;const auto regs=PrepareSpriteRasterRegisters(draw,layout,64);
        const int w=regs.columns*8,h=draw.rows;
        if(w<=0 || w>64 || h<=0 || h>64)return;
        image->cursor.fill(0);
        cursorSurface=surface;left=source.x;top=source.y;cw=w;ch=h;coverage.fill(0);
        for(int y=0;y<h;++y)for(int x=0;x<w;++x)if(left+x>=0 && top+y>=0 && size_t(left+x)<stride && size_t(top+y)<height)
            under[size_t(y)*64+x]=surface[size_t(top+y)*stride+left+x];
        try{for(const auto& item:CaptureSprite8Producer(draw,layout,64).writes)
            if(item.offset>=0 && item.offset<4096){image->cursor[size_t(item.offset)]=item.value && item.value!=255?palette[item.value]|0xff000000:0;
                coverage[size_t(item.offset)]=1;paint[size_t(item.offset)]=item.value;}
        }catch(const std::bad_alloc&){return;}
        image->cursorW=w;image->cursorH=h;image->cursorX=dx;image->cursorY=dy;++cursors;
    }
    bool screen(const uint8_t* indices,size_t width,size_t height,const uint32_t* palette,
                uint32_t scene,uint64_t frame,int logicalW,int logicalH,const MissionVisualRoster& roster,bool hud,bool shrink=false){
        if(!valid() || logicalW<=0 || logicalH<=0 || logicalW>512 || logicalH>512)return false;
        std::lock_guard<std::mutex> lock(pixelsMutex);
        auto& s=*image;s.ns=NativeCameraFeed::nowNs();s.scene=scene;s.frame=frame;s.mode=hud?0:1;
        s.logicalW=uint32_t(logicalW);s.logicalH=uint32_t(logicalH);s.roster=roster;
        s.w=hud?48:shrink?uint32_t(width):uint32_t(logicalW);s.h=shrink?uint32_t(height):uint32_t(logicalH);
        if(s.w>512 || s.h>512)return false;
        const size_t origin=shrink?0:16;
        for(size_t y=0;y<s.h;++y)for(size_t x=0;x<s.w;++x){
            uint8_t index=x+origin<width && y+origin<height?indices[(y+origin)*width+x+origin]:0;
            const int cx=int(x+origin)-left,cy=int(y+origin)-top;
            if(indices==cursorSurface && cx>=0 && cy>=0 && cx<cw && cy<ch){const size_t at=size_t(cy)*64+cx;
                if(coverage[at] && index==paint[at])index=under[at];}
            s.pixels[y*s.w+x]=index && index!=255?palette[index]|0xff000000:0xff000000;
        }
        if(feed.screen(s,true)){if(hud)++hudFrames;else ++uiFrames;return true;}return false;
    }
};
inline NativePlaySource& NativePlay(){static NativePlaySource source;return source;}
} // namespace openfodder
