// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "../../../Source/Utils/NativeSceneFeed.hpp"
#include "../../../Source/Utils/NativeScenePlayerArt.hpp"
#include "../../../Source/Utils/NativeSceneLayers.hpp"
#include "../../../Source/Utils/PaletteTransfer.hpp"
#include <SDL3/SDL.h>
#include <memory>
class NativeSceneSDL {
    SDL_Renderer* renderer;
    openfodder::NativeSceneFeed feed;
    std::unique_ptr<openfodder::NativeSceneFrame> frame{new openfodder::NativeSceneFrame};
    openfodder::NativeSceneComposition composition;
    SDL_Texture *atlas=nullptr,*world=nullptr,*overlay=nullptr;
    std::unique_ptr<openfodder::NativeScenePlayerArt> playerArt;
    openfodder::NativeSceneLayers layers;
    std::map<std::tuple<int,int,int,int>,SDL_Texture*> bodyTextures;
    std::map<const std::vector<uint32_t>*,SDL_Texture*> shadowTextures;
    std::vector<SDL_Texture*> layerTextures;
    uint64_t artBytes=0,layerBytes=0,playerFrames=0,playerUploads=0;
    bool showPlayers=true;
    std::array<uint32_t,255> playerPalette{},paletteTarget{},paletteReference{};
    openfodder::MissionPaletteTransfer paletteTransfer;
    std::map<std::tuple<int,int,int,int>,uint64_t> textureRevision;
    std::map<const std::vector<uint32_t>*,uint64_t> shadowRevision;
    std::vector<uint32_t> tintedPixels;
    uint64_t paletteRevision=0,paletteUploads=0;
    uint32_t paletteScene=0;
    bool paletteTransition=false,paletteReferenceValid=false,paletteBlack=false;
    uint64_t shadowUploads=0,groundShadows=0,bloodCommands[2]{},compactAllies=0,compactEnemies=0;
    bool hasNativeShadow(const openfodder::NativeScenePlayer& p) const {
        for(size_t i=0;i<frame->h.ownedShadowCount;++i){const auto& owner=frame->ownedShadows[i];
            if(owner.slot==p.slot && owner.generation==p.generation && owner.scene==p.scene)return true;}
        return false;
    }
    std::vector<uint16_t> previousMap;
    std::vector<uint8_t> previousAtlas;
    std::array<uint32_t,256> previousPalette{};
    std::vector<uint32_t> atlasPixels;
    unsigned mapW=0,mapH=0,mapColumns=0,canvasW=0,canvasH=0;
    bool healthy=false;
    bool verification=false;
    bool observer=false;
    bool wideVerification=false;
    unsigned shadowVerifications=0;
    static void require(bool ok){if(!ok)throw SDL_GetError();}
    static SDL_BlendMode premultipliedBlend(){return SDL_ComposeCustomBlendMode(SDL_BLENDFACTOR_ONE,SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,SDL_BLENDOPERATION_ADD,
        SDL_BLENDFACTOR_ONE,SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,SDL_BLENDOPERATION_ADD);}
    static uint32_t premultiply(uint32_t color){
        const uint32_t a=color>>24;uint32_t out=color&0xff000000u;
        for(unsigned shift=0;shift<24;shift+=8)out|=(((((color>>shift)&255)*a+127)/255)<<shift);
        return out;
    }
public:
    const openfodder::NativeSceneHeader& header()const{return frame->h;}
    uint64_t frames=0, terrainTiles=0, atlasUploads=0, overlayBytes=0, rejected=0, actors=0, shadows=0, verifiedPixels=0, inactive=0;
    NativeSceneSDL(SDL_Renderer* r,const char* id,bool verify=false,bool observe=false,bool wide=false,const char* art=nullptr,bool enemyType5=false,bool bloodEffects=false):renderer(r),feed(id,!observe),verification(verify),observer(observe),wideVerification(wide) {
        if(!feed.valid())throw "No se pudo crear el canal de escena.";
        atlasPixels.resize(512*256);
        if(art){
            playerArt.reset(new openfodder::NativeScenePlayerArt(art,enemyType5,bloodEffects));
            try{for(const auto& pose:playerArt->poses()){
                const auto& a=playerArt->asset(std::get<1>(pose.first),std::get<2>(pose.first),std::get<0>(pose.first),std::get<3>(pose.first));
                auto*& texture=bodyTextures[pose.first];
                texture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STATIC,int(a.width*12),int(a.height*12));require(texture!=nullptr);
                require(SDL_SetTextureScaleMode(texture,SDL_SCALEMODE_LINEAR));require(SDL_SetTextureBlendMode(texture,premultipliedBlend()));
                tintedPixels.resize(a.pixels->size());std::transform(a.pixels->begin(),a.pixels->end(),tintedPixels.begin(),premultiply);
                require(SDL_UpdateTexture(texture,nullptr,tintedPixels.data(),int(a.width*12*4)));
                artBytes+=a.pixels->size()*4;++playerUploads;
                const auto& shadow=a.groundShadow;
                if(shadow.pixels && !shadowTextures.count(shadow.pixels.get())){
                    auto*& t=shadowTextures[shadow.pixels.get()];
                    t=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STATIC,int(shadow.width*12),int(shadow.height*12));require(t!=nullptr);
                    require(SDL_SetTextureScaleMode(t,SDL_SCALEMODE_LINEAR));require(SDL_SetTextureBlendMode(t,premultipliedBlend()));
                    tintedPixels.resize(shadow.pixels->size());std::transform(shadow.pixels->begin(),shadow.pixels->end(),tintedPixels.begin(),premultiply);
                    require(SDL_UpdateTexture(t,nullptr,tintedPixels.data(),int(shadow.width*12*4)));
                    artBytes+=shadow.pixels->size()*4;++shadowUploads;
                }
            }}catch(...){for(auto& t:bodyTextures)SDL_DestroyTexture(t.second);for(auto& t:shadowTextures)SDL_DestroyTexture(t.second);throw;}
        }
    }
    ~NativeSceneSDL(){for(auto* t:layerTextures)SDL_DestroyTexture(t);for(auto& t:bodyTextures)SDL_DestroyTexture(t.second);for(auto& t:shadowTextures)SDL_DestroyTexture(t.second);
        SDL_DestroyTexture(overlay);SDL_DestroyTexture(world);SDL_DestroyTexture(atlas);}
    bool togglePlayers(){showPlayers=!showPlayers;return showPlayers;}
    bool playersVisible() const {return showPlayers;}
    bool consume() {
        const auto previous=frame->h;
        if(!feed.transfer(*frame,false))return healthy;
        const auto& h=frame->h;
        if(h.version==2 && !h.valid && !h.camera.active){
            // Pause/overview is a native state, not a corrupt scene. Retain the
            // last coherent resources; draw() still rejects a different scene.
            frame->h=previous;++inactive;return healthy;
        }
        if(!openfodder::ValidNativeScene(h) || !composition.compose(*frame)){healthy=false;++rejected;return false;}
        if(playerArt && !h.playerArt)throw "Falta la captura semantica de protagonistas.";
        const unsigned packedRows=(h.mapEntries+h.mapWidth-1)/h.mapWidth;
        // Narrow retail maps still draw the full native rectangle by reading
        // across packed rows. Keep enough resident columns for that exact
        // continuation, including the header-shifted first visible tile.
        const unsigned columns=h.mapWidth+2+(h.version==2 && h.mapWidth*16<h.width?(h.width+15)/16:0);
        const bool resized=mapW!=h.mapWidth || mapH!=packedRows || mapColumns!=columns;
        const bool recolor=!atlas || previousPalette!=h.palette || previousAtlas.size()!=h.atlasBytes ||
            !std::equal(previousAtlas.begin(),previousAtlas.end(),frame->atlas.begin());
        if(!atlas) {
            atlas=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STATIC,512,256);require(atlas!=nullptr);
            require(SDL_SetTextureScaleMode(atlas,SDL_SCALEMODE_NEAREST));require(SDL_SetTextureBlendMode(atlas,SDL_BLENDMODE_NONE));
        }
        if(recolor) {
            for(unsigned id=0;id<512;++id)for(int y=0;y<16;++y)for(int x=0;x<16;++x)
                atlasPixels[((id/32)*16+y)*512+(id%32)*16+x]=openfodder::NativeSceneColor(h,openfodder::NativeSceneTilePixel(*frame,uint16_t(id),x,y));
            require(SDL_UpdateTexture(atlas,nullptr,atlasPixels.data(),512*4));++atlasUploads;
            previousPalette=h.palette;previousAtlas.assign(frame->atlas.begin(),frame->atlas.begin()+h.atlasBytes);
        }
        if(resized) {
            SDL_DestroyTexture(world);world=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_TARGET,int(columns*16),int((packedRows+2)*16));require(world!=nullptr);
            require(SDL_SetTextureBlendMode(world,SDL_BLENDMODE_NONE));require(SDL_SetTextureScaleMode(world,SDL_SCALEMODE_LINEAR));
            mapW=h.mapWidth;mapH=packedRows;mapColumns=columns;previousMap.assign(size_t(mapColumns)*(mapH+2),0xfffe);
        }
        require(SDL_SetRenderTarget(renderer,world));
        // Keep native packed-map overscan: right-edge entries continue into
        // the next map row, while an exhausted map leaves the canvas zero.
        for(unsigned y=0;y<mapH+2;++y)for(unsigned x=0;x<mapColumns;++x) {
            const size_t i=size_t(y)*mapColumns+x, source=size_t(y)*mapW+x;
            const uint16_t id=source<h.mapEntries?frame->map[source]&0x1ff:0xffff;
            if(recolor || previousMap[i]!=id) {
                const unsigned safe=id<=0x1c0?id:0;
                SDL_FRect src{float((safe%32)*16),float((safe/32)*16),16,16},dst{float(x*16),float(y*16),16,16};
                if(id==0xffff){require(SDL_SetRenderDrawColor(renderer,0,0,0,255));require(SDL_RenderFillRect(renderer,&dst));}
                else require(SDL_RenderTexture(renderer,atlas,&src,&dst));
                previousMap[i]=id;++terrainTiles;
            }
        }
        require(SDL_SetRenderTarget(renderer,nullptr));
        if(canvasW!=h.width || canvasH!=h.height) {
            for(auto* t:layerTextures)SDL_DestroyTexture(t);layerTextures.clear();layerBytes=0;
            SDL_DestroyTexture(overlay);overlay=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,int(h.width),int(h.height));require(overlay!=nullptr);
            require(SDL_SetTextureScaleMode(overlay,SDL_SCALEMODE_LINEAR));
            const SDL_BlendMode premultiplied=SDL_ComposeCustomBlendMode(SDL_BLENDFACTOR_ONE,SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,SDL_BLENDOPERATION_ADD,
                SDL_BLENDFACTOR_ONE,SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,SDL_BLENDOPERATION_ADD);
            require(SDL_SetTextureBlendMode(overlay,premultiplied));canvasW=h.width;canvasH=h.height;
        }
        require(SDL_UpdateTexture(overlay,nullptr,composition.overlay.data(),int(h.width*4)));
        if(playerArt){
            layers.compose(*frame,composition.indices);
            std::array<uint32_t,255> current{};std::copy_n(h.palette.begin(),255,current.begin());
            if(!paletteRevision || paletteScene!=h.camera.scene || current!=playerPalette || paletteTarget!=h.playerPaletteTarget || paletteTransition!=bool(h.playerPaletteTransition)){
                if(paletteScene!=h.camera.scene)paletteReferenceValid=false;
                paletteScene=h.camera.scene;playerPalette=current;paletteTarget=h.playerPaletteTarget;paletteTransition=h.playerPaletteTransition!=0;
                // At the last native fade step the transition flag clears.
                // Settled black must remain black, including retained frames;
                // it is not a request to restore the original HD colours.
                paletteBlack=std::all_of(current.begin(),current.end(),[](uint32_t color){return !(color&0x00ffffffu);});
                if(paletteTransition && !paletteBlack){
                    if(paletteTransfer.build(paletteTarget,current)){paletteReference=paletteTarget;paletteReferenceValid=true;}
                    else if(!paletteReferenceValid || !paletteTransfer.build(paletteReference,current))throw "Fundido de paleta HD no cualificado.";
                }else if(!paletteBlack){paletteReference=current;paletteReferenceValid=true;}
                ++paletteRevision;
            }
            for(const auto& item:layers.items)if(item.player){
                const auto& p=frame->players[item.index];const auto key=std::make_tuple(int(p.type),int(p.sheet),int(p.frame),int(p.variant));
                const auto& a=playerArt->asset(p.sheet,p.frame,p.type,p.variant);
                auto upload=[&](SDL_Texture* texture,const std::vector<uint32_t>& pixels,size_t width){
                    tintedPixels.resize(pixels.size());std::transform(pixels.begin(),pixels.end(),tintedPixels.begin(),[&](uint32_t color){return premultiply(paletteBlack?(color&0xff000000u):paletteTransition?paletteTransfer.pixel(color):color);});
                    require(SDL_UpdateTexture(texture,nullptr,tintedPixels.data(),int(width*12*4)));++paletteUploads;
                };
                if(textureRevision[key]!=paletteRevision){upload(bodyTextures.at(key),*a.pixels,a.width);textureRevision[key]=paletteRevision;}
                const auto& shadow=a.groundShadow;
                if(p.drawShadow && !hasNativeShadow(p)){
                    if(!shadow.pixels)throw "Falta la sombra vinculada al protagonista.";
                    if(shadowRevision[shadow.pixels.get()]!=paletteRevision){
                        upload(shadowTextures.at(shadow.pixels.get()),*shadow.pixels,shadow.width);shadowRevision[shadow.pixels.get()]=paletteRevision;
                    }
                    ++groundShadows;
                }
            }
            while(layerTextures.size()<layers.nativeCount){
                const uint64_t bytes=uint64_t(h.width)*h.height*4;
                if(artBytes+layerBytes+bytes>512u*1024u*1024u)throw "Presupuesto GPU del piloto agotado.";
                layerTextures.push_back(SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,int(h.width),int(h.height)));
                auto* t=layerTextures.back();require(t!=nullptr);require(SDL_SetTextureScaleMode(t,SDL_SCALEMODE_LINEAR));
                require(SDL_SetTextureBlendMode(t,premultipliedBlend()));layerBytes+=bytes;
            }
            for(size_t i=0;i<layers.nativeCount;++i)require(SDL_UpdateTexture(layerTextures[i],nullptr,layers.native[i].data(),int(h.width*4)));
            for(unsigned i=0;i<h.playerCount;++i)if(frame->players[i].type==23)++bloodCommands[frame->players[i].variant];
            if(h.version==2)for(unsigned i=0;i<h.playerCount;++i){compactAllies+=frame->players[i].type==0;compactEnemies+=frame->players[i].type==5;}
            if(h.playerCount)++playerFrames;
        }
        overlayBytes+=uint64_t(h.width)*h.height*4;++frames;actors+=h.actorCount;
        bool hasShadow=false;
        for(unsigned i=0;i<h.actorCount;++i){const auto type=frame->actors[i].type;const bool shadow=type==3 || type==22 || type==35;shadows+=shadow;hasShadow|=shadow;}
        healthy=true;
        if(verification && (frames<=30 || frames%50==0 || (hasShadow && shadowVerifications<8))){verifyPixels(h.version==3?48:observer||wideVerification?32:64,h.version==3?432:observer||wideVerification?int(h.width)-32:0,h.version==3?16+openfodder::NativeSceneWideOffsetY:16);if(hasShadow)++shadowVerifications;}
        return true;
    }
    void verifyPixels(int left=64,int width=0,int top=16) {
        const auto& h=frame->h;
        if(!width)width=h.camera.width;
        if(left<0 || top<0 || width<=0 || h.camera.height<=0 || width+left>int(h.width) || h.camera.height+top>int(h.height))throw "Recorte nativo fuera del lienzo.";
        SDL_Texture* target=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_TARGET,width,h.camera.height);require(target!=nullptr);
        require(SDL_SetRenderTarget(renderer,target));require(SDL_SetRenderDrawColor(renderer,0,0,0,255));require(SDL_RenderClear(renderer));
        draw(h.originX+left,h.originY+top,1,h.camera.scene,0,true);
        SDL_Surface* read=SDL_RenderReadPixels(renderer,nullptr);require(read!=nullptr);
        SDL_Surface* rgb=SDL_ConvertSurface(read,SDL_PIXELFORMAT_ARGB8888);SDL_DestroySurface(read);require(rgb!=nullptr);
        bool equal=true;unsigned badX=0,badY=0;uint32_t expected=0,actual=0;
        for(unsigned y=0;y<unsigned(h.camera.height) && equal;++y)for(unsigned x=0;x<unsigned(width);++x) {
            actual=reinterpret_cast<const uint32_t*>(static_cast<const uint8_t*>(rgb->pixels)+y*rgb->pitch)[x];
            expected=openfodder::NativeSceneColor(h,composition.indices[(y+top)*h.width+x+left]);
            if(actual!=expected){equal=false;badX=x;badY=y;break;}++verifiedPixels;
        }
        SDL_DestroySurface(rgb);require(SDL_SetRenderTarget(renderer,nullptr));SDL_DestroyTexture(target);
        if(!equal){std::fprintf(stderr,"NATIVE_SCENE_GPU_MISMATCH: x=%u y=%u expected=%08x actual=%08x base=%d,%d origin=%d,%d\n",badX,badY,expected,actual,h.mapBaseX,h.mapBaseY,h.originX,h.originY);throw "La escena GPU no coincide con su extremo nativo.";}
    }
    bool draw(double x,double y,float scale,uint32_t scene,float offsetX=0,bool classic=false) {
        if(!healthy || frame->h.camera.scene!=scene || !frame->h.camera.active)return false;
        const auto& h=frame->h;
        SDL_FRect terrain{offsetX+float((h.mapBaseX-x)*scale),float((h.mapBaseY-y)*scale),float(mapColumns*16)*scale,float((mapH+2)*16)*scale};
        require(SDL_RenderTexture(renderer,world,nullptr,&terrain));
        SDL_FRect sprites{offsetX+float((h.originX-x)*scale),float((h.originY-y)*scale),float(h.width)*scale,float(h.height)*scale};
        if(!playerArt || !showPlayers || classic)require(SDL_RenderTexture(renderer,overlay,nullptr,&sprites));
        else for(const auto& item:layers.items){
            if(!item.player){require(SDL_RenderTexture(renderer,layerTextures[item.index],nullptr,&sprites));continue;}
            const auto& p=frame->players[item.index];auto* texture=bodyTextures.at({p.type,p.sheet,p.frame,p.variant});
            const auto& a=playerArt->asset(p.sheet,p.frame,p.type,p.variant);
            if(p.sourceX<0 || p.sourceY<0 || p.sourceX+p.width>int(a.width) || p.sourceY+p.height>int(a.height))throw "Recorte HD invalido.";
            if(p.type==23){
                const auto paint=openfodder::blood_direction::paint(openfodder::blood_direction::Direction(p.variant));
                const float left=float(p.originX+paint.offsetX),top=float(p.originY+paint.offsetY);
                const float x0=std::max(0.0f,left),y0=std::max(0.0f,top),x1=std::min(float(p.clipX),left+16),y1=std::min(float(p.clipY),top+6);
                if(x1>x0 && y1>y0){
                    SDL_FRect src{(x0-left)*12,(y0-top)*12,(x1-x0)*12,(y1-y0)*12};
                    SDL_FRect dst{sprites.x+x0*scale,sprites.y+y0*scale,(x1-x0)*scale,(y1-y0)*scale};
                    require(SDL_RenderTexture(renderer,texture,&src,&dst));
                }
                continue;
            }
            if(p.drawShadow && !hasNativeShadow(p)){
                const auto& shadow=a.groundShadow;if(!shadow.pixels)throw "Sombra HD sin vinculo.";
                const float left=p.originX+shadow.xQuarters/4.0f,top=p.originY+shadow.yQuarters/4.0f;
                const float x0=std::max(0.0f,left),y0=std::max(0.0f,top),x1=std::min(float(p.clipX),left+float(shadow.width)),y1=std::min(float(p.clipY),top+float(shadow.height));
                if(x1>x0 && y1>y0){
                    SDL_FRect src{(x0-left)*12,(y0-top)*12,(x1-x0)*12,(y1-y0)*12};
                    SDL_FRect dst{sprites.x+x0*scale,sprites.y+y0*scale,(x1-x0)*scale,(y1-y0)*scale};
                    require(SDL_RenderTexture(renderer,shadowTextures.at(shadow.pixels.get()),&src,&dst));
                }
            }
            auto blit=[&](int sx,int sy,int dx,int dy,int w,int height){
                SDL_FRect src{float(sx*12),float(sy*12),float(w*12),float(height*12)};
                SDL_FRect dst{sprites.x+dx*scale,sprites.y+dy*scale,w*scale,height*scale};
                require(SDL_RenderTexture(renderer,texture,&src,&dst));
            };
            if(p.x>=0 && p.x+p.width<=int(h.width))blit(p.sourceX,p.sourceY,p.x,p.y,p.width,p.height);
            else for(int row=0;row<p.height;++row){
                const int start=(p.y+row)*int(h.width)+p.x;
                for(int at=0;at<p.width;){const int pos=start+at,n=std::min(p.width-at,int(h.width)-pos%int(h.width));
                    blit(p.sourceX+at,p.sourceY+row,pos%int(h.width),pos/int(h.width),n,1);at+=n;}
            }
        }
        return true;
    }
    void report() const {
        if(playerArt)std::printf("NATIVE_PLAYER_GPU: frames=%llu asset_uploads=%llu palette_uploads=%llu asset_bytes=%llu layer_bytes=%llu mode=%s\n",
            (unsigned long long)playerFrames,(unsigned long long)playerUploads,(unsigned long long)paletteUploads,(unsigned long long)artBytes,(unsigned long long)layerBytes,showPlayers?"B-HD":"A-clasico");
        if(playerArt)std::printf("NATIVE_COMPACT_GPU: allies=%llu enemies=%llu\n",(unsigned long long)compactAllies,(unsigned long long)compactEnemies);
        if(playerArt && playerArt->hasBlood())std::printf("NATIVE_BLOOD_GPU: right=%llu left=%llu ordered=1\n",(unsigned long long)bloodCommands[0],(unsigned long long)bloodCommands[1]);
        if(playerArt)std::printf("NATIVE_PLAYER_SHADOWS: asset_uploads=%llu linked_draws=%llu\n",(unsigned long long)shadowUploads,(unsigned long long)groundShadows);
        std::printf("NATIVE_SCENE_GPU: frames=%llu actors=%llu shadows=%llu atlas_uploads=%llu terrain_tiles=%llu overlay_bytes=%llu rejected=%llu inactive=%llu verified_pixels=%llu map_base=%d,%d canvas=%ux%u\n",
            (unsigned long long)frames,(unsigned long long)actors,(unsigned long long)shadows,(unsigned long long)atlasUploads,
            (unsigned long long)terrainTiles,(unsigned long long)overlayBytes,(unsigned long long)rejected,(unsigned long long)inactive,(unsigned long long)verifiedPixels,frame->h.mapBaseX,frame->h.mapBaseY,canvasW,canvasH);
    }
};
