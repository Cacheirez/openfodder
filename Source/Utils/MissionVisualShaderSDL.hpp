// GPL-3.0-or-later. Integer GPU sampling; no simulation or catalogue access.
#pragma once
#include "MissionVisualSDL.hpp"
#include "../Shaders/mission_visual_dxil.hpp"
#include <cstring>
namespace openfodder {
inline bool MissionVisualShaderAvailable(SDL_Renderer* renderer){
    const auto name=renderer?SDL_GetRendererName(renderer):nullptr;
    if(!name || std::strcmp(name,"gpu"))return false;
    const auto device=SDL_GetGPURendererDevice(renderer);
    return device && (SDL_GetGPUShaderFormats(device)&SDL_GPU_SHADERFORMAT_DXIL);
}
// Pack the native-size image and O(output width + height) coordinate tables.
// There is deliberately no O(output width * height) CPU raster in this path.
inline void PackMissionVisualShader(const MissionVisualImage& image,const ScreenRect& crop,
        const SDL_FRect& dst,size_t ow,size_t oh,std::vector<uint32_t>& data){
    const auto& bg=image.world.background;const size_t w=bg.width,h=bg.height;
    const unsigned d=image.world.density;const size_t maxWords=64u*1024u*1024u/sizeof(uint32_t);
    if(!w || !h || w>4096 || h>4096 || bg.stride!=w || bg.pixels.size()!=w*h ||
       !image.indices || image.indices->size()!=w*h || (d!=1 && d!=8 && d!=12) ||
       !ow || !oh || ow>16384 || oh>16384 || !ScreenTransform::RectValid(crop) ||
       !ScreenTransform::RectValid({dst.x,dst.y,dst.w,dst.h}) || crop.x<0 || crop.y<0 ||
       !std::isfinite(image.fractionX) || !std::isfinite(image.fractionY) ||
       image.fractionX<0 || image.fractionX>=1 || image.fractionY<0 || image.fractionY>=1 ||
       crop.x+crop.w+image.fractionX>w || crop.y+crop.h+image.fractionY>h ||
       image.skipX<0 || image.skipY<0 || image.world.cells.size()>maxWords/(d*d))
        throw std::invalid_argument("shader image geometry");
    const size_t n=w*h,words=16+4*n+255+4*ow+4*oh+image.world.cells.size()*d*d;
    if(words>maxWords)throw std::length_error("shader payload budget");
    data.resize(words);std::fill_n(data.data(),16,0);
    uint32_t at=16;
    auto block=[&](size_t header,size_t count){data[header]=at;at+=uint32_t(count);return data.data()+data[header];};
    data[0]=uint32_t(w);data[1]=uint32_t(h);data[2]=d;data[3]=uint32_t(ow);data[4]=uint32_t(oh);
    auto background=block(5,n);std::copy(bg.pixels.begin(),bg.pixels.end(),background);
    auto indices=block(6,n);std::copy(image.indices->begin(),image.indices->end(),indices);
    auto cells=block(7,n);std::fill_n(cells,n,0);
    auto screen=block(8,n);std::fill_n(screen,n,0);
    auto colors=block(9,255);std::copy(image.colors.begin(),image.colors.end(),colors);
    auto columns=block(10,ow*4);auto rows=block(11,oh*4);
    for(const auto& item:image.world.cells){
        if(item.first>=n || item.second.size()!=size_t(d)*d)throw std::invalid_argument("shader HD cell");
        cells[item.first]=at;std::copy(item.second.begin(),item.second.end(),data.data()+at);at+=d*d;
    }
    for(const auto& item:image.screen){
        if(item.first>=n)throw std::out_of_range("shader screen write");
        screen[item.first]=0x10000u|(uint32_t(item.second.keep)<<8)|item.second.value;
    }
    auto axis=[&](uint32_t* table,size_t count,double origin,double extent,double start,double span,
            double fraction,size_t bound,int skip){
        for(size_t p=0;p<count;++p){auto out=table+p*4;std::fill_n(out,4,0);
            const double pixel=p+.5;
            if(pixel<origin || pixel>=origin+extent)continue;
            const double target=start+(pixel-origin)*span/extent,source=target+fraction;
            if(target<0 || target>=bound || source<0 || source>=bound)
                throw std::out_of_range("shader coordinate rounding");
            out[0]=uint32_t(source);out[1]=uint32_t(target);
            out[2]=uint32_t(std::min(size_t((source-std::floor(source))*d),size_t(d-1)));
            out[3]=target>=skip;
        }
    };
    axis(columns,ow,dst.x,dst.w,crop.x,crop.w,image.fractionX,w,image.skipX);
    axis(rows,oh,dst.y,dst.h,crop.y,crop.h,image.fractionY,h,image.skipY);
}
struct MissionVisualShader {
    SDL_Renderer* renderer=nullptr;
    SDL_GPUDevice* device=nullptr;
    SDL_GPUShader* shader=nullptr;
    SDL_GPURenderState* state=nullptr;
    SDL_GPUBuffer* buffer=nullptr;
    SDL_GPUTransferBuffer* transfer=nullptr;
    uint32_t capacity=0;
    uint64_t frames=0,uploadedBytes=0;
    std::vector<uint32_t> data;
    MissionVisualShader()=default;
    MissionVisualShader(const MissionVisualShader&)=delete;
    MissionVisualShader& operator=(const MissionVisualShader&)=delete;
    ~MissionVisualShader(){
        std::fprintf(stderr,"SCR60_SHADER: frames=%llu uploaded_bytes=%llu capacity=%u cpu_capacity=%zu\n",
            (unsigned long long)frames,(unsigned long long)uploadedBytes,capacity,data.capacity()*sizeof(uint32_t));
        reset();
    }
    void resetBuffer(){
        if(state)SDL_DestroyGPURenderState(state);
        if(buffer)SDL_ReleaseGPUBuffer(device,buffer);
        if(transfer)SDL_ReleaseGPUTransferBuffer(device,transfer);
        state=nullptr;buffer=nullptr;transfer=nullptr;capacity=0;
    }
    void reset(){
        if(renderer)SDL_FlushRenderer(renderer);
        resetBuffer();
        if(shader)SDL_ReleaseGPUShader(device,shader);
        shader=nullptr;device=nullptr;renderer=nullptr;
    }
    bool upload(SDL_Renderer* target){
        if(!SDL_FlushRenderer(target))return false;
        if(renderer!=target){reset();renderer=target;device=SDL_GetGPURendererDevice(target);}
        if(!device)return false;
        if(!shader){
            SDL_GPUShaderCreateInfo info{};info.code=MissionVisualShaderDXIL;info.code_size=sizeof(MissionVisualShaderDXIL);
            info.entrypoint="main";info.format=SDL_GPU_SHADERFORMAT_DXIL;info.stage=SDL_GPU_SHADERSTAGE_FRAGMENT;
            info.num_storage_buffers=1;shader=SDL_CreateGPUShader(device,&info);if(!shader)return false;
            std::fprintf(stderr,"SCR60_SHADER: device=%s\n",SDL_GetGPUDeviceDriver(device));
        }
        const uint32_t bytes=uint32_t(data.size()*sizeof(uint32_t));
        if(!buffer || bytes>capacity){
            resetBuffer();capacity=256;while(capacity<bytes)capacity*=2;
            SDL_GPUBufferCreateInfo info{};info.usage=SDL_GPU_BUFFERUSAGE_GRAPHICS_STORAGE_READ;info.size=capacity;
            buffer=SDL_CreateGPUBuffer(device,&info);
            SDL_GPUTransferBufferCreateInfo staging{};staging.usage=SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;staging.size=capacity;
            transfer=SDL_CreateGPUTransferBuffer(device,&staging);
            if(!buffer || !transfer){resetBuffer();return false;}
            SDL_GPURenderStateCreateInfo draw{};draw.fragment_shader=shader;draw.num_storage_buffers=1;draw.storage_buffers=&buffer;
            state=SDL_CreateGPURenderState(renderer,&draw);if(!state){resetBuffer();return false;}
        }
        auto mapped=SDL_MapGPUTransferBuffer(device,transfer,true);if(!mapped)return false;
        std::memcpy(mapped,data.data(),bytes);SDL_UnmapGPUTransferBuffer(device,transfer);
        auto command=SDL_AcquireGPUCommandBuffer(device);if(!command)return false;
        auto copy=SDL_BeginGPUCopyPass(command);
        if(!copy){SDL_CancelGPUCommandBuffer(command);return false;}
        const SDL_GPUTransferBufferLocation source{transfer,0};const SDL_GPUBufferRegion destination{buffer,0,bytes};
        SDL_UploadToGPUBuffer(copy,&source,&destination,true);SDL_EndGPUCopyPass(copy);
        const bool submitted=SDL_SubmitGPUCommandBuffer(command);if(submitted)uploadedBytes+=bytes;
        return submitted;
    }
};
inline MissionVisualDraw DrawMissionVisualShader(SDL_Renderer* renderer,const MissionVisualImage& image,
        const ScreenRect& crop,const SDL_FRect& destination,SDL_Texture* classic,const SDL_FRect& classicSource,
        const MissionVisualPermit& permit,const MissionVisualGate& gate,uint64_t epoch,
        const std::function<uint64_t()>& now,MissionVisualShader& gpu){
    auto allowed=[&]{return MissionVisualPermitCurrent(permit,gate.snapshot(),epoch,now());};
    if(!allowed() || !MissionVisualShaderAvailable(renderer))return MissionVisualDraw::Skipped;
    float sx=0,sy=0;int lw=0,lh=0,ow=0,oh=0;SDL_Rect viewport{};
    SDL_RendererLogicalPresentation logical=SDL_LOGICAL_PRESENTATION_DISABLED;
    if(SDL_GetRenderTarget(renderer) || SDL_RenderClipEnabled(renderer) ||
       !SDL_GetRenderScale(renderer,&sx,&sy) || sx!=1 || sy!=1 ||
       !SDL_GetRenderOutputSize(renderer,&ow,&oh) || !SDL_GetRenderViewport(renderer,&viewport) ||
       viewport.x!=0 || viewport.y!=0 || viewport.w!=ow || viewport.h!=oh ||
       !SDL_GetRenderLogicalPresentation(renderer,&lw,&lh,&logical) || logical!=SDL_LOGICAL_PRESENTATION_DISABLED)
        return MissionVisualDraw::Failed;
    auto fallback=[&]{
        if(!allowed() || !classic)return MissionVisualDraw::Failed;
        SDL_ClearError();
        if(!SDL_RenderClear(renderer) || !SDL_RenderTexture(renderer,classic,&classicSource,&destination) ||
           !SDL_FlushRenderer(renderer) || *SDL_GetError())return MissionVisualDraw::Failed;
        return MissionVisualDraw::ClassicRecovered;
    };
    if(image.world.background.destination!=permit.parent.destination ||
       !ScreenTransform::RectValid({classicSource.x,classicSource.y,classicSource.w,classicSource.h}))return fallback();
    try{PackMissionVisualShader(image,crop,destination,size_t(ow),size_t(oh),gpu.data);}
    catch(const std::exception&){return fallback();}
    if(!gpu.upload(renderer))return fallback();
    if(!allowed())return MissionVisualDraw::Skipped;
    SDL_BlendMode blend;
    if(!SDL_GetRenderDrawBlendMode(renderer,&blend))return fallback();
    if(!SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE))return fallback();
    SDL_ClearError();
    const bool set=SDL_SetGPURenderState(renderer,gpu.state);
    const SDL_FRect output{0,0,float(ow),float(oh)};
    const bool drawn=set && SDL_RenderFillRect(renderer,&output);
    // SDL GPU can report pipeline creation errors only while flushing, even
    // when the queued draw returned true. Never publish that as a valid image.
    const bool flushed=drawn && SDL_FlushRenderer(renderer);
    const bool drawError=*SDL_GetError()!=0;
    const bool cleared=SDL_SetGPURenderState(renderer,nullptr);
    const bool restored=SDL_SetRenderDrawBlendMode(renderer,blend);
    if(!cleared || !restored || !allowed())return MissionVisualDraw::Failed;
    if(drawn && flushed && !drawError){++gpu.frames;return MissionVisualDraw::Visual;}
    return fallback();
}
} // namespace openfodder
