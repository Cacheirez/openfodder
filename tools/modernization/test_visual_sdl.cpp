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
static int shaderFlushCalls=0,shaderFailFlush=0,shaderSilentFlush=0;
static bool shaderFailMap=false,shaderFailDraw=false;
static void* shaderMap(SDL_GPUDevice*d,SDL_GPUTransferBuffer*b,bool cycle){
    return shaderFailMap?nullptr:SDL_MapGPUTransferBuffer(d,b,cycle);
}
static bool shaderFill(SDL_Renderer*r,const SDL_FRect*rect){return !shaderFailDraw&&SDL_RenderFillRect(r,rect);}
static bool shaderFlush(SDL_Renderer*r){
    const int call=++shaderFlushCalls;if(call==shaderFailFlush)return false;
    const bool ok=SDL_FlushRenderer(r);if(call==shaderSilentFlush)SDL_SetError("injected shader pipeline failure");return ok;
}
#define SDL_MapGPUTransferBuffer shaderMap
#define SDL_RenderFillRect shaderFill
#define SDL_FlushRenderer shaderFlush
#include "Utils/MissionVisualShaderSDL.hpp"
#undef SDL_MapGPUTransferBuffer
#undef SDL_RenderFillRect
#undef SDL_FlushRenderer
static std::vector<uint32_t> read(SDL_Renderer*r){
    auto s=SDL_RenderReadPixels(r,nullptr);
    require(bool(s),"readback");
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
#ifdef _WIN32
    if(std::getenv("OPENFODDER_TEST_SHADER")){
        require(SDL_Init(SDL_INIT_VIDEO),"shader video init");
        const bool quick=std::getenv("OPENFODDER_TEST_SHADER_QUICK")!=nullptr;
        for(auto size:{std::pair<int,int>{640,450},{960,675},{1536,1080},{992,698},{1920,1350}}){
        if(quick && size.first!=640)continue;
        auto window=SDL_CreateWindow("SCR60 integer shader oracle",size.first,size.second,SDL_WINDOW_HIDDEN);
        require(bool(window),"shader oracle window");
        const auto props=SDL_CreateProperties();
        require(SDL_SetStringProperty(props,SDL_PROP_RENDERER_CREATE_NAME_STRING,"gpu") &&
            SDL_SetPointerProperty(props,SDL_PROP_RENDERER_CREATE_WINDOW_POINTER,window) &&
            SDL_SetBooleanProperty(props,SDL_PROP_RENDERER_CREATE_GPU_SHADERS_DXIL_BOOLEAN,true),"shader renderer properties");
        auto gpuRenderer=SDL_CreateRendererWithProperties(props);SDL_DestroyProperties(props);
        if(!gpuRenderer)throw std::runtime_error(std::string("shader renderer: ")+SDL_GetError());
        require(MissionVisualShaderAvailable(gpuRenderer),"DXIL renderer unavailable");
        std::cout<<"Shader oracle renderer: "<<SDL_GetRendererName(gpuRenderer)<<'\n';
        auto fallback=SDL_CreateTexture(gpuRenderer,SDL_PIXELFORMAT_XRGB8888,SDL_TEXTUREACCESS_STATIC,352,364);
        require(fallback && SDL_UpdateTexture(fallback,nullptr,frame.classic.pixels.data(),352*4) &&
            SDL_SetTextureScaleMode(fallback,SDL_SCALEMODE_NEAREST),"shader fallback texture");
        SDL_ClearError();
        require(SDL_RenderClear(gpuRenderer) && SDL_RenderTexture(gpuRenderer,fallback,&source,&destination),"GPU renderer native control");
        const auto nativeControl=read(gpuRenderer);
        if(*SDL_GetError())std::cerr<<"GPU native control error: "<<SDL_GetError()<<'\n';
        if(size.first==640)require(nativeControl==expectedClassic,"GPU renderer native control differs before custom shader");
        {
            MissionVisualShader gpu;
            for(unsigned density:{1u,8u,12u})for(double fraction:{0.,.125,.5,.875}){
                if(quick && (density!=1 || fraction!=0))continue;
                auto image=ComposeMissionVisualImage(frame,64+fraction,16+fraction,density,keep);
                for(size_t n:{size_t(90*352+100),size_t(90*352+101)}){
                    auto& cell=image.world.cells[n];cell.resize(density*density);
                    for(size_t i=0;i<cell.size();++i)cell[i]=uint32_t(i*12345+0x50201);
                }
                image.screen[90*352+100]={255,32};image.screen[91*352+100]={0,0};
                image.screen[91*352+101]={255,0};
                { // A fresh hidden renderer per size: SDL GPU resizes its backbuffer only on visible Present.
                    int ow=0,oh=0;require(SDL_GetRenderOutputSize(gpuRenderer,&ow,&oh)&&ow==size.first&&oh==size.second,"shader output size");
                    const ScreenRect crop{16,16,320,225};const auto fit=ScreenTransform::FitSource(ow,oh,crop);
                    const SDL_FRect dst{float(fit.x),float(fit.y),float(fit.w),float(fit.h)};
                    std::fprintf(stderr,"Shader oracle case: density=%u fraction=%.9g output=%dx%d\n",density,fraction,ow,oh);
                    SDL_ClearError();
                    require(DrawMissionVisualShader(gpuRenderer,image,crop,dst,fallback,source,permit,gate,7,now,gpu)==MissionVisualDraw::Visual,"shader draw rejected");
                    const bool flushed=SDL_FlushRenderer(gpuRenderer);
                    const auto flushError=std::string(SDL_GetError());
                    if(!flushed || !flushError.empty())throw std::runtime_error("shader flush: "+flushError);
                    const auto output=read(gpuRenderer);size_t mismatches=0;
                    if(*SDL_GetError())std::cerr<<"Shader SDL error: "<<SDL_GetError()<<'\n';
                    for(int y=0;y<oh;++y)for(int x=0;x<ow;++x){uint32_t wanted=0;
                        if(x+.5>=dst.x && x+.5<dst.x+dst.w && y+.5>=dst.y && y+.5<dst.y+dst.h)
                            wanted=image.sample(crop.x+(x+.5-dst.x)*crop.w/dst.w,crop.y+(y+.5-dst.y)*crop.h/dst.h)&0xffffffu;
                        if(output[y*ow+x]!=wanted){
                            if(mismatches<4)std::cerr<<"at "<<x<<','<<y<<" expected="<<wanted<<" actual="<<output[y*ow+x]<<'\n';
                            ++mismatches;
                        }
                    }
                    if(mismatches)std::cerr<<"Shader mismatch "<<density<<'x'<<' '<<fraction<<' '<<ow<<'x'<<oh<<" pixels="<<mismatches<<'\n';
                    require(!mismatches,"shader differs from scalar oracle");samples+=output.size();
                    if(density==1 && fraction==0 && ow==640){
                        for(int failure=0;failure<5;++failure){
                            auto corrupt=image;if(failure==0)corrupt.indices.reset();
                            shaderFailMap=failure==1;shaderFailDraw=failure==2;
                            shaderFlushCalls=0;shaderFailFlush=failure==3?2:0;shaderSilentFlush=failure==4?2:0;
                            require(DrawMissionVisualShader(gpuRenderer,corrupt,crop,dst,fallback,source,permit,gate,7,now,gpu)==MissionVisualDraw::ClassicRecovered,
                                "shader failure did not recover complete native image");
                            shaderFailMap=shaderFailDraw=false;shaderFailFlush=shaderSilentFlush=0;
                            require(read(gpuRenderer)==nativeControl,"shader recovery left partial output");++rejections;
                        }
                        gate.invalidate();const auto frames=gpu.frames;
                        require(DrawMissionVisualShader(gpuRenderer,image,crop,dst,fallback,source,permit,gate,7,now,gpu)==MissionVisualDraw::Skipped && gpu.frames==frames,
                            "stale shader scope published an image");gate.publish(scope);++rejections;
                    }
                }
            }
        }
        SDL_DestroyTexture(fallback);SDL_DestroyRenderer(gpuRenderer);SDL_DestroyWindow(window);
        }
    }
#endif
    SDL_DestroyTexture(classic);SDL_DestroyRenderer(renderer);SDL_DestroySurface(surface);SDL_Quit();
    std::cout<<"PASS visual SDL: "<<samples<<" pixels, "<<rejections<<" rejections/recoveries, no live textures\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL visual SDL: "<<e.what()<<'\n';return 1;}}
