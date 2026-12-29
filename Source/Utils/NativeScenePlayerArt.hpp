// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "NativePlayerCatalog.hpp"
#include "NativeEnemyCatalog.hpp"
#include "NativeBloodCatalog.hpp"
#include "NativeScene.hpp"
#include <fstream>
namespace openfodder {
// Reuses the existing hash/extent/source-slot validators. The private manifest
// is read-only; player bodies retain their accepted linked ground shadows.
class NativeScenePlayerArt {
    std::map<std::string,OrderedSoldierAsset> artwork;
    std::unique_ptr<NativePlayerCatalog> catalog;
    std::unique_ptr<NativeEnemyCatalog> enemies;
    std::unique_ptr<NativeBloodCatalog> blood;
    std::map<std::tuple<int,int,int,int>,std::string> bodies;
public:
    explicit NativeScenePlayerArt(const char* path,bool enemyType5=false,bool bloodEffects=false) {
        std::ifstream file(path,std::ios::binary|std::ios::ate);
        if(!file || file.tellg()<0 || file.tellg()>8*1024*1024)throw std::invalid_argument("player art manifest size");
        file.seekg(0);nlohmann::json root;file>>root;
        if(root.at("version")!=4 || root.at("density")!=12 || !root.at("player_catalog").at("complete").get<bool>())
            throw std::invalid_argument("player art requires complete qualified 12x catalog");
        const auto input=root.at("player_catalog");std::set<std::string> selected;
        for(const auto& pose:input.at("poses"))for(const auto& id:pose.at("assets"))selected.insert(id.get<std::string>());
        // Validate the existing complete source catalog, but only type 5 will
        // enter the presentation map. Other enemy actors remain classic.
        if(enemyType5)for(const auto& pose:root.at("enemy_catalog").at("poses"))
            for(const auto& id:pose.at("assets"))selected.insert(id.get<std::string>());
        if(bloodEffects)for(const auto& pose:root.at("blood_catalog").at("poses"))
            for(const auto& id:pose.at("assets"))selected.insert(id.get<std::string>());
        std::set<std::string> decorated;
        for(const auto& row:root.at("assets"))if(selected.count(row.at("id").get<std::string>()) && row.count("ground_shadow")){
            decorated.insert(row.at("id").get<std::string>());selected.insert(row.at("ground_shadow").at("asset").get<std::string>());
        }
        const std::string name=path;const auto slash=name.find_last_of("/\\");
        const auto directory=slash==std::string::npos?"":name.substr(0,slash+1);size_t total=0;
        // Same immutable RGBA contract as the ordered loader, without importing
        // its unrelated legacy generated C01 headers into the standalone visor.
        for(const auto& row:root.at("assets")){
            const auto id=row.at("id").get<std::string>();if(!selected.count(id))continue;
            const auto relative=row.at("file").get<std::string>();const auto hash=row.at("sha256").get<std::string>();
            const int width=row.at("width"),height=row.at("height"),density=row.at("density");
            if(relative.empty() || relative=="." || relative==".." || relative.find_first_of("/\\:")!=std::string::npos ||
               width<=0 || height<=0 || width>352 || height>272 || density!=12 || artwork.count(id))
                throw std::invalid_argument("player art asset geometry/path");
            const size_t count=size_t(width)*height*12*12,bytes=count*4;
            if(bytes>512u*1024u*1024u-total)throw std::length_error("player art asset budget");total+=bytes;
            std::ifstream source(directory+relative,std::ios::binary|std::ios::ate);
            if(!source || source.tellg()!=std::streamoff(bytes))throw std::invalid_argument("player art asset extent");
            source.seekg(0);std::vector<uint8_t> rgba(bytes);
            if(!source.read(reinterpret_cast<char*>(rgba.data()),std::streamsize(bytes)) || SoldierSHA256(rgba)!=hash)
                throw std::invalid_argument("player art asset hash");
            auto pixels=std::make_shared<std::vector<uint32_t>>(count);
            for(size_t i=0;i<count;++i){const auto* p=rgba.data()+i*4;(*pixels)[i]=(uint32_t(p[3])<<24)|(uint32_t(p[0])<<16)|(uint32_t(p[1])<<8)|p[2];}
            OrderedSoldierAsset a;a.decision=SoldierArtDecision::Replace;a.width=size_t(width);a.height=size_t(height);a.density=12;a.pixels=pixels;
            artwork.emplace(id,std::move(a));
        }
        for(const auto& row:root.at("assets")){
            const auto id=row.at("id").get<std::string>();if(!decorated.count(id))continue;
            const auto& config=row.at("ground_shadow");
            if(!config.is_object() || config.size()!=4)throw std::invalid_argument("player ground shadow fields");
            const auto name=config.at("asset").get<std::string>();const auto found=artwork.find(name);
            if(found==artwork.end() || decorated.count(name) || found->second.density!=12)
                throw std::invalid_argument("player ground shadow reference");
            auto coordinate=[&](const char* key){const auto& v=config.at(key);
                if(!v.is_number_integer() || (v.is_number_unsigned() && v.get<uint64_t>()>1536) || v.get<int64_t>() < -128 || v.get<int64_t>()>1536)
                    throw std::invalid_argument("player ground shadow coordinate");return v.get<int>();};
            const auto& owner=config.at("owner_type");
            if(!owner.is_number_integer() || (owner.get<int64_t>()!=0 &&
               (!enemyType5 || (owner.get<int64_t>()!=5 && owner.get<int64_t>()!=36 && owner.get<int64_t>()!=106))))throw std::invalid_argument("soldier ground shadow owner");
            auto& body=artwork.at(id);const auto& paint=found->second;auto& shadow=body.groundShadow;
            shadow.width=paint.width;shadow.height=paint.height;shadow.density=12;shadow.ownerType=owner.get<int>();shadow.pixels=paint.pixels;
            shadow.xQuarters=coordinate("x_quarters");shadow.yQuarters=coordinate("y_quarters");
            if(!shadow.width || !shadow.height || shadow.width>64 || shadow.height>32 ||
               shadow.xQuarters+int(shadow.width)*4>int(body.width+32)*4 || shadow.yQuarters+int(shadow.height)*4>int(body.height+32)*4)
                throw std::invalid_argument("player ground shadow extent");
        }
        catalog.reset(new NativePlayerCatalog(input,artwork,12));
        for(const auto& pose:input.at("poses")){
            const int fmt=pose.at("format"),type=pose.at("type"),sheet=pose.at("sheet"),frame=pose.at("frame");
            const auto* slot=FindCF1PlayerNativeSlot(fmt,type,sheet,frame);
            if(fmt==1 && type==0 && slot && slot->role==1 && slot->produced && !slot->invisible)
                bodies.emplace(std::make_tuple(0,sheet,frame,0),pose.at("assets").at("12").get<std::string>());
        }
        if(enemyType5){
            const auto& enemy=root.at("enemy_catalog");
            enemies.reset(new NativeEnemyCatalog(enemy,artwork,12));
            for(const auto& pose:enemy.at("poses")){
                const int fmt=pose.at("format"),type=pose.at("type"),sheet=pose.at("sheet"),frame=pose.at("frame");
                if(fmt!=1 || type!=5)continue;
                const auto* slot=FindCF1EnemyNativeSlot(fmt,type,sheet,frame);
                if(!slot || !slot->produced || slot->role!=2)throw std::invalid_argument("enemy5 source coverage");
                if(pose.at("assets").empty()){
                    if(pose.at("native_signatures")!=pose.at("no_write_signatures"))throw std::invalid_argument("enemy5 incomplete body coverage");
                    continue;
                }
                bodies.emplace(std::make_tuple(5,sheet,frame,0),pose.at("assets").at("12").get<std::string>());
            }
        }
        if(bloodEffects){
            blood.reset(new NativeBloodCatalog(root.at("blood_catalog"),artwork,12));
            if(root.at("blood_catalog").at("schema")!=2)throw std::invalid_argument("blood requires both accepted directions");
            for(const auto& pose:root.at("blood_catalog").at("poses"))if(pose.at("format")==1)
                bodies.emplace(std::make_tuple(23,150,int(pose.at("frame")),int(pose.at("direction"))),pose.at("assets").at("12").get<std::string>());
        }
    }
    bool hasBlood()const{return bool(blood);}
    bool hasEnemies()const{return bool(enemies);}
    const std::map<std::tuple<int,int,int,int>,std::string>& poses() const {return bodies;}
    const OrderedSoldierAsset& asset(int sheet,int frame,int type=0,int variant=0) const {return artwork.at(bodies.at({type,sheet,frame,variant}));}
    bool qualify(const PreparedSpriteDraw& prepared,const SpriteDrawInput& geometry,
                 const SpriteDrawState& draw,const NativeSceneHeader& h,NativeScenePlayer& out,NativeScenePlayer* continuation=nullptr) const {
        if(continuation)*continuation=NativeScenePlayer{};
        const auto& s=prepared.soldier;
        const bool effect=s.type==23 && blood;
        const bool enemy=s.type==5 && enemies;
        if(!effect && !enemy && (s.type!=0 || s.personType!=0))return false;
        // The native Amiga clip can retain x=-1/-2 at y=0. Prove the same
        // retained raster at a safe translated origin, then split its signed
        // first row into bounded commands. No validator or native write is
        // relaxed; actual producer writes still undergo their original bounds.
        if(draw.y==0 && draw.x<0 && draw.x>=-2){
            auto safeGeometry=geometry;safeGeometry.xBias=int16_t(int(safeGeometry.xBias)+8);
            const auto safeDraw=PrepareSpriteDraw(safeGeometry);
            if(!safeDraw.visible || safeDraw.x!=draw.x+8 || safeDraw.y!=draw.y ||
               safeDraw.sourceOffset!=draw.sourceOffset || safeDraw.columns!=draw.columns || safeDraw.rows!=draw.rows)
                throw std::invalid_argument("corner raster translation changed native clip");
            NativeScenePlayer full;
            if(!qualify(prepared,safeGeometry,safeDraw,h,full))return false;
            full.x=draw.x;full.originX=int16_t(int(full.originX)-8);
            out=full;out.x=0;out.sourceX=int16_t(int(full.sourceX)-draw.x);out.width=int16_t(int(full.width)+draw.x);
            if(out.width<=0)throw std::invalid_argument("empty corner crop");
            if(!effect){
                out.height=1;
                if(full.height>1){
                    if(!continuation)throw std::invalid_argument("corner requires bounded row continuation");
                    *continuation=full;continuation->y=1;continuation->sourceY=int16_t(full.sourceY+1);
                    continuation->height=int16_t(full.height-1);continuation->drawShadow=0;
                }
            }
            return true;
        }
        const auto* slot=FindCF1PlayerNativeSlot(1,0,s.sheet,s.frame);
        const auto* enemySlot=enemy?FindCF1EnemyNativeSlot(1,5,s.sheet,s.frame):nullptr;
        if(effect){
            if(s.sheet!=150 || s.frame<0 || s.frame>3 || s.segment!=1)throw std::invalid_argument("blood source slot");
        }else if(enemy ? (!enemySlot || enemySlot->role!=2 || !enemySlot->produced) :
                        (!slot || slot->role!=1 || !slot->produced))throw std::invalid_argument("soldier art unknown body slot");
        auto p=prepared;p.soldier.interval=h.serial;p.soldier.geometry=geometry;p.soldier.geometry.source=nullptr;
        p.draw=draw;p.draw.source=nullptr;
        auto& n=p.nativeAmiga8;const auto& r=p.resource;const auto& g=p.soldier.geometry;
        n={s.type,s.sheet,s.frame,s.segment,uint16_t(r.offset),g.columns,g.rows,g.modX,g.modY,
           s.scene,s.generation,s.slot,r.generation,r.bytes};
        n.cf1=true;n.role=effect?0:enemy?2:1;n.layout=r.layout;n.palette=r.palette;n.frameOffset=effect?size_t(2272+s.frame*2):size_t(enemy?enemySlot->offset:slot->offset);
        const auto a=effect?blood->resolve(p,12,h.width,size_t(h.width)*h.height,artwork,*catalog,true):enemy?enemies->resolve(p,12,h.width,size_t(h.width)*h.height,artwork):catalog->resolve(p,12,h.width,size_t(h.width)*h.height,artwork);
        if(a.decision==SoldierArtDecision::KeepClassic)return false; // Verified invisible marker, no invented body.
        if(a.decision!=SoldierArtDecision::Replace)throw std::invalid_argument("player art incomplete body coverage");
        const auto regs=PrepareSpriteRasterRegisters(draw,r.layout,h.width);
        const size_t stride=r.layout.width/8,cropY=size_t(draw.sourceOffset)/stride,cropX=(size_t(draw.sourceOffset)%stride)*8;
        const int columns=regs.columns*8;
        if(draw.sourceOffset<0 || a.width!=size_t((g.columns-1)*16) || a.height!=size_t(g.rows) ||
           cropX+columns>a.width || cropY+draw.rows>a.height || draw.rows<=0 || columns<=0 ||
           int64_t(draw.y)*h.width+draw.x<0 || int64_t(draw.y+draw.rows-1)*h.width+draw.x+columns>int64_t(h.width)*h.height)
            throw std::invalid_argument("player art clipped geometry");
        out.slot=uint32_t(s.slot);out.generation=s.generation;out.scene=s.scene;out.sheet=s.sheet;out.frame=s.frame;
        out.x=draw.x;out.y=draw.y;out.sourceX=int16_t(cropX);out.sourceY=int16_t(cropY);
        out.drawShadow=a.groundShadow.pixels?1:0;
        out.type=s.type;
        if(effect){
            if(!a.directionalBlood || g.rowsToSkip)throw std::invalid_argument("blood presentation rows/direction");
            out.variant=int16_t(a.bloodDirection);out.drawShadow=0;
        }
        out.originX=int16_t(g.modX+g.spriteX-g.mapX+g.xBias);
        out.originY=int16_t(int16_t(g.modY+g.spriteY-g.rows-g.height-g.mapY)+16);
        out.clipX=int16_t(std::min<int>(h.width,g.viewWidth+32));out.clipY=int16_t(std::min<int>(h.height,g.viewHeight+31));
        out.width=int16_t(columns);out.height=draw.rows;return true;
    }
};
} // namespace openfodder
