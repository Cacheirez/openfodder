// GPL-3.0-or-later. Real SDL output plus upload/draw/recovery failure injection.
#include <SDL3/SDL.h>
#define SCR60_TEMPORAL_FIXTURE_ONLY
#include "validate_scr60_temporal.cpp"
#include "Utils/MissionVisualSpace.hpp"
static int calls=0,failAt=0,secondFail=0,live=0;
static std::function<void()> afterUpload;
static bool fail(){return ++calls==failAt || calls==secondFail;}
static SDL_Texture* create(SDL_Renderer*r,SDL_PixelFormat f,SDL_TextureAccess a,int w,int h){
    if(fail())return nullptr;auto t=SDL_CreateTexture(r,f,a,w,h);if(t)++live;return t;
}
static void destroy(SDL_Texture*t){if(t)--live;SDL_DestroyTexture(t);}
static bool blend(SDL_Texture*t,SDL_BlendMode b){return !fail()&&SDL_SetTextureBlendMode(t,b);}
static bool scale(SDL_Texture*t,SDL_ScaleMode m){return !fail()&&SDL_SetTextureScaleMode(t,m);}
static bool update(SDL_Texture*t,const SDL_Rect*r,const void*p,int pitch){
    if(fail())return false;const bool ok=SDL_UpdateTexture(t,r,p,pitch);if(afterUpload)afterUpload();return ok;
}
static bool render(SDL_Renderer*r,SDL_Texture*t,const SDL_FRect*s,const SDL_FRect*d){return !fail()&&SDL_RenderTexture(r,t,s,d);}
static bool clear(SDL_Renderer*r){return !fail()&&SDL_RenderClear(r);}
#define SDL_CreateTexture create
#define SDL_DestroyTexture destroy
#define SDL_SetTextureBlendMode blend
#define SDL_SetTextureScaleMode scale
#define SDL_UpdateTexture update
#define SDL_RenderTexture render
#define SDL_RenderClear clear
#include "Utils/MissionVisualSDL.hpp"
#undef SDL_CreateTexture
#undef SDL_DestroyTexture
#undef SDL_SetTextureBlendMode
#undef SDL_SetTextureScaleMode
#undef SDL_UpdateTexture
#undef SDL_RenderTexture
#undef SDL_RenderClear
static std::vector<uint32_t> read(SDL_Renderer*r){
    auto s=SDL_RenderReadPixels(r,nullptr);require(bool(s),"readback");
    auto c=SDL_ConvertSurface(s,SDL_PIXELFORMAT_XRGB8888);require(bool(c),"readback format");
    std::vector<uint32_t> out;
    for(int y=0;y<c->h;++y)for(int x=0;x<c->w;++x)
        out.push_back(((uint32_t*)((char*)c->pixels+y*c->pitch))[x]&0xffffffu);
    SDL_DestroySurface(c);SDL_DestroySurface(s);return out;
}
int main(){try{
    Fixture fixture("");auto frame=fixture.frame(64,16,1,272);
    frame.orders.layers.erase(frame.orders.layers.begin()+3,frame.orders.layers.begin()+5);
    auto temporal=std::make_shared<MissionTemporalData>(*frame.temporal);frame.temporal=temporal;
    for(auto& raw:temporal->sprites)raw.beforeLayer-=2;
    auto keep=[](const PreparedSpriteDraw&){OrderedSoldierAsset a;a.decision=SoldierArtDecision::KeepClassic;return a;};
    const SDL_FRect source{16,16,320,225},destination{0,0,640,450};
    auto surface=SDL_CreateSurface(640,450,SDL_PIXELFORMAT_XRGB8888);require(bool(surface),"surface");
    auto renderer=SDL_CreateSoftwareRenderer(surface);require(bool(renderer),"renderer");
    require(SDL_SetRenderDrawColor(renderer,0,0,0,255),"clear color");
    auto classic=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_XRGB8888,SDL_TEXTUREACCESS_STATIC,352,364);
    require(classic && SDL_SetTextureBlendMode(classic,SDL_BLENDMODE_NONE) &&
        SDL_SetTextureScaleMode(classic,SDL_SCALEMODE_NEAREST) &&
        SDL_UpdateTexture(classic,nullptr,frame.classic.pixels.data(),352*4),"native fallback texture");
    require(SDL_RenderClear(renderer)&&SDL_RenderTexture(renderer,classic,&source,&destination),"native oracle");
    const auto expectedClassic=read(renderer);
    MissionVisualPermit permit;permit.valid=true;permit.windowEpoch=7;
    permit.parent=VisualScopeFor(frame);permit.issuedNs=20000000;permit.expiresNs=200000000;
    auto scope=std::make_shared<MissionVisualScope>(permit.parent);MissionVisualGate gate;gate.publish(scope);
    auto now=[](){return uint64_t(80000000);};
    size_t samples=0,rejections=0;
    for(double fraction:{0.,.125,.5,.875}){
        auto image=ComposeMissionVisualImage(frame,64+fraction,16+fraction,1,keep);
        auto pixels=RasterizeMissionVisualImage(image,{16,16,320,225},640,450);
        auto expected=pixels.pixels;for(auto& v:expected)v&=0xffffffu;
        calls=failAt=secondFail=0;require(SDL_RenderClear(renderer),"reset");
        require(DrawMissionVisualSDL(renderer,pixels,destination,classic,source,permit,gate,7,now)==MissionVisualDraw::Visual,
            "valid visual draw rejected");
        require(read(renderer)==expected&&live==0,"SDL differs from raster or texture leaked");
        samples+=expected.size();const int successCalls=calls;
        for(int failure=1;failure<=successCalls;++failure){
            calls=0;failAt=failure;secondFail=0;
            require(DrawMissionVisualSDL(renderer,pixels,destination,classic,source,permit,gate,7,now)==MissionVisualDraw::ClassicRecovered,
                "injected error not fully recovered");
            require(read(renderer)==expectedClassic&&live==0,"partial recovery or leaked texture");++rejections;
        }
        calls=0;failAt=successCalls;secondFail=successCalls+1;
        require(DrawMissionVisualSDL(renderer,pixels,destination,classic,source,permit,gate,7,now)==MissionVisualDraw::Failed,
            "failed recovery claimed success");require(live==0,"failed recovery leak");
        calls=failAt=secondFail=0;
        require(DrawMissionVisualSDL(renderer,pixels,destination,classic,source,permit,gate,8,now)==MissionVisualDraw::Skipped && calls==0,
            "stale epoch touched SDL");++rejections;
        afterUpload=[&]{gate.invalidate();};
        require(DrawMissionVisualSDL(renderer,pixels,destination,classic,source,permit,gate,7,now)==MissionVisualDraw::Skipped&&live==0,
            "invalidated upload published or leaked");++rejections;afterUpload={};gate.publish(scope);
        auto paletteChange=std::make_shared<MissionVisualScope>(*scope);paletteChange->colors[17]^=0x123456;
        afterUpload=[&]{gate.publish(paletteChange);};calls=0;
        require(DrawMissionVisualSDL(renderer,pixels,destination,classic,source,permit,gate,7,now)==MissionVisualDraw::Skipped&&
            calls==4&&live==0,"in-flight palette change painted an older palette");++rejections;
        afterUpload={};gate.publish(scope);
        auto broken=pixels;broken.stride++;
        require(DrawMissionVisualSDL(renderer,broken,destination,classic,source,permit,gate,7,now)==MissionVisualDraw::ClassicRecovered&&
            read(renderer)==expectedClassic,"invalid payload was accepted");++rejections;
        SDL_Rect clip{0,0,20,20};require(SDL_SetRenderClipRect(renderer,&clip),"set clip");
        calls=0;
        require(DrawMissionVisualSDL(renderer,pixels,destination,classic,source,permit,gate,7,now)==MissionVisualDraw::Failed&&calls==0,
            "clip constrained supposedly complete recovery");++rejections;
        require(SDL_SetRenderClipRect(renderer,nullptr),"reset clip");
    }
    {
        MissionVisualTexture cached;
        size_t previousWidth=0,sequence=0;
        for(size_t width:{640u,640u,320u,320u,640u}){
            calls=failAt=secondFail=0;
            auto image=ComposeMissionVisualImage(frame,64+double(sequence++)/8,16.5,1,keep);
            auto pixels=RasterizeMissionVisualImage(image,{16,16,320,225},width,width*450/640);
            require(DrawMissionVisualSDL(renderer,pixels,destination,classic,source,permit,gate,7,now)==MissionVisualDraw::Visual,
                "uncached resize oracle");
            const auto expected=read(renderer);
            calls=0;
            require(DrawMissionVisualSDL(renderer,pixels,destination,classic,source,permit,gate,7,now,&cached)==MissionVisualDraw::Visual,
                "cached visual draw");
            require(calls==(width==previousWidth?2:5),"texture allocation was not reused or resized");
            require(read(renderer)==expected&&live==1,"cached pixels differ or texture leaked");
            previousWidth=width;samples+=expected.size();
        }
        auto image=ComposeMissionVisualImage(frame,64.5,16.5,1,keep);
        auto pixels=RasterizeMissionVisualImage(image,{16,16,320,225},640,450);
        for(int failure:{1,2}){
            calls=failAt=secondFail=0;
            require(DrawMissionVisualSDL(renderer,pixels,destination,classic,source,permit,gate,7,now,&cached)==MissionVisualDraw::Visual,
                "cached recovery preparation");
            calls=0;failAt=failure;
            require(DrawMissionVisualSDL(renderer,pixels,destination,classic,source,permit,gate,7,now,&cached)==MissionVisualDraw::ClassicRecovered,
                "cached upload/draw failure not recovered");
            require(read(renderer)==expectedClassic,"cached failure left partial output");++rejections;
        }
        auto otherSurface=SDL_CreateSurface(640,450,SDL_PIXELFORMAT_XRGB8888);
        require(bool(otherSurface),"second surface");
        auto otherRenderer=SDL_CreateSoftwareRenderer(otherSurface);
        require(bool(otherRenderer),"second renderer");
        calls=failAt=secondFail=0;
        require(DrawMissionVisualSDL(otherRenderer,pixels,destination,nullptr,source,permit,gate,7,now,&cached)==MissionVisualDraw::Visual,
            "renderer change did not recreate texture");
        auto expected=pixels.pixels;for(auto& v:expected)v&=0xffffffu;
        require(calls==5&&live==1&&read(otherRenderer)==expected,"renderer change pixels or ownership");
        cached.reset();
        SDL_DestroyRenderer(otherRenderer);SDL_DestroySurface(otherSurface);
    }
    require(live==0,"scene release leaked cached texture");
    SDL_DestroyTexture(classic);SDL_DestroyRenderer(renderer);SDL_DestroySurface(surface);
    std::cout<<"PASS visual SDL: "<<samples<<" pixels, "<<rejections<<" rejections/recoveries, no live textures\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL visual SDL: "<<e.what()<<'\n';return 1;}}
