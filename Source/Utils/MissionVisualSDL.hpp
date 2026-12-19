// GPL-3.0-or-later. Main-thread transactional draw of owned temporal pixels.
#pragma once
#include "MissionVisualPermit.hpp"
#include "MissionVisualSpace.hpp"
#include <SDL3/SDL.h>
namespace openfodder {
enum class MissionVisualDraw { Skipped, Visual, ClassicRecovered, Failed };
// CPU composition/rasterization precedes this call, outside the simulation
// mutex. No world, Surface, registry, input, event, tick or acknowledgement here.
// The caller presents only Visual/ClassicRecovered, then confirms its token.
inline MissionVisualDraw DrawMissionVisualSDL(SDL_Renderer* renderer,
        const PresentationTarget& pixels,const SDL_FRect& destination,
        SDL_Texture* classic,const SDL_FRect& classicSource,
        const MissionVisualPermit& permit,const MissionVisualGate& gate,
        uint64_t windowEpoch,const std::function<uint64_t()>& now) {
    auto allowed=[&]{return MissionVisualPermitCurrent(permit,gate.snapshot(),windowEpoch,now());};
    if(!allowed())return MissionVisualDraw::Skipped;
    float sx=0,sy=0;int lw=0,lh=0,ow=0,oh=0;SDL_Rect viewport{};
    SDL_RendererLogicalPresentation logical=SDL_LOGICAL_PRESENTATION_DISABLED;
    // Recovery must cover the same complete window; an external target/clip
    // or scale would also constrain the fallback. Refuse to touch it.
    if(!renderer || SDL_GetRenderTarget(renderer) || SDL_RenderClipEnabled(renderer) ||
       !SDL_GetRenderScale(renderer,&sx,&sy) || sx!=1 || sy!=1 ||
       !SDL_GetRenderOutputSize(renderer,&ow,&oh) || !SDL_GetRenderViewport(renderer,&viewport) ||
       viewport.x!=0 || viewport.y!=0 || viewport.w!=ow || viewport.h!=oh ||
       !SDL_GetRenderLogicalPresentation(renderer,&lw,&lh,&logical) ||
       logical!=SDL_LOGICAL_PRESENTATION_DISABLED)return MissionVisualDraw::Failed;
    auto fallback=[&]{
        if(!allowed())return MissionVisualDraw::Failed;
        // Clear first: a failed draw may have touched an arbitrary subset.
        if(!classic || !SDL_RenderClear(renderer) ||
           !SDL_RenderTexture(renderer,classic,&classicSource,&destination))return MissionVisualDraw::Failed;
        return MissionVisualDraw::ClassicRecovered;
    };
    if(!renderer || !pixels.width || !pixels.height || pixels.width>16384 || pixels.height>16384 ||
       pixels.stride!=pixels.width || pixels.pixels.size()!=pixels.width*pixels.height ||
       pixels.pixels.size()>64u*1024u*1024u/sizeof(uint32_t) ||
       pixels.destination!=permit.parent.destination ||
       !ScreenTransform::RectValid({destination.x,destination.y,destination.w,destination.h}) ||
       !ScreenTransform::RectValid({classicSource.x,classicSource.y,classicSource.w,classicSource.h}))
        return fallback();
    // Keep ownership local, including every early return/failure. The native
    // fallback texture is borrowed only during this main-thread call.
    struct Texture {
        SDL_Texture* value=nullptr;
        ~Texture(){if(value)SDL_DestroyTexture(value);}
    } texture;
    texture.value=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_XRGB8888,
        SDL_TEXTUREACCESS_STATIC,int(pixels.width),int(pixels.height));
    if(!texture.value || !SDL_SetTextureBlendMode(texture.value,SDL_BLENDMODE_NONE) ||
       !SDL_SetTextureScaleMode(texture.value,SDL_SCALEMODE_NEAREST) ||
       !SDL_UpdateTexture(texture.value,nullptr,pixels.pixels.data(),int(pixels.stride*sizeof(uint32_t))))
        return fallback();
    // A producer can finish while CPU/SDL prepare the image. Never issue an old
    // pair under a newly fabricated native identity, epoch or scene.
    if(!allowed())return MissionVisualDraw::Skipped;
    if(!SDL_RenderTexture(renderer,texture.value,nullptr,&destination))return fallback();
    if(!allowed())return MissionVisualDraw::Failed; // Do not present touched stale backbuffer.
    return MissionVisualDraw::Visual;
}
} // namespace openfodder
