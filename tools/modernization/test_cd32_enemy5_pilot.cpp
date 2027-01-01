// SPDX-License-Identifier: GPL-3.0-or-later
// Local retained-data check; no game window or mutation of native state.
#include "../../Source/Utils/NativeScenePlayerArt.hpp"
#include <cstdio>
using namespace openfodder;
static std::shared_ptr<const std::vector<uint8_t>> read(const std::string& path){
    std::ifstream f(path,std::ios::binary|std::ios::ate);
    if(!f || f.tellg()<0)throw std::runtime_error("input bank");
    auto b=std::make_shared<std::vector<uint8_t>>(size_t(f.tellg()));f.seekg(0);
    if(!f.read(reinterpret_cast<char*>(b->data()),std::streamsize(b->size())))throw std::runtime_error("input bytes");
    return b;
}
static PreparedSpriteDraw input(const EnemyNativeSlot& row,const std::shared_ptr<const std::vector<uint8_t>>& bytes){
    PreparedSpriteDraw p;auto& s=p.soldier;auto& g=s.geometry;auto& r=p.resource;
    s.valid=true;s.scene=1;s.generation=2;s.slot=1;s.type=5;s.personType=(row.personMask&1)?0:1;
    s.animation=0;s.sheet=int16_t(row.sheet);s.frame=int16_t(row.frame);s.segment=uint16_t(row.segment);
    g.format=SpriteDrawFormat::Amiga8;g.columns=int16_t(row.columns);g.rows=int16_t(row.rows);
    g.modX=int16_t(row.modX);g.modY=int16_t(row.modY);g.palette=uint8_t(row.palette);
    g.spriteX=100;g.spriteY=100;g.xBias=128;g.viewWidth=544;g.viewHeight=353;
    r.bytes=bytes;r.offset=size_t(row.offset);r.generation=3;r.layout={SpriteDrawFormat::Amiga8,320,row.segment?337u:336u,4};r.palette=g.palette;
    p.presentationGeometry=g;p.presentationGeometry.source=r.source();p.draw=PrepareSpriteDraw(p.presentationGeometry);p.draw.source=nullptr;
    return p;
}
int main(int argc,char** argv){try{
    if(argc!=4)return 2;
    bool rejected=false;try{NativeScenePlayerArt old(argv[1],true);}catch(const std::exception&){rejected=true;}
    if(!rejected)throw std::runtime_error("original incomplete enemy catalog accepted");
    NativeScenePlayerArt art(argv[2],true),players(argv[2]);
    const std::string dir=argv[3];
    const auto bank0=read(dir+"/a719cea74bca20ceffe0f7eeac16a2bb24b08f97b689f7d157281477e85bf215.bin");
    const auto bank1=read(dir+"/5def56ebf92634cbc2472d4bce87000f48638e9a50d1261df807ec8f9ebe63bb.bin");
    NativeSceneHeader h;h.serial=1;h.width=576;h.height=492;h.camera.active=1;h.camera.scene=1;
    unsigned slots=0,bodies=0,empty=0,shadows=0;
    for(const auto& row:CF1EnemyNativeSlots){
        if(row.format!=1 || row.type!=5 || !row.produced)continue;
        auto p=input(row,row.segment?bank1:bank0);NativeScenePlayer out;
        const bool draws=art.qualify(p,p.presentationGeometry,p.draw,h,out);++slots;
        if(players.qualify(p,p.presentationGeometry,p.draw,h,out))throw std::runtime_error("enemy enabled without opt-in");
        if(draws){
            if(out.type!=5 || out.sheet!=row.sheet || out.frame!=row.frame)throw std::runtime_error("native identity changed");
            ++bodies;shadows+=out.drawShadow;
            if(out.drawShadow){
                p.soldier.geometry.height=5;p.presentationGeometry.height=5;p.draw=PrepareSpriteDraw(p.presentationGeometry);p.draw.source=nullptr;
                if(!art.qualify(p,p.presentationGeometry,p.draw,h,out) || out.drawShadow)throw std::runtime_error("airborne added ground shadow");
            }
        }else ++empty;
    }
    if(slots!=211 || bodies<200 || !empty)throw std::runtime_error("type5 coverage incomplete");
    if(art.asset(0x4b,0,5).pixels!=art.asset(0x4b,1,5).pixels ||
       art.asset(0x4b,0,5).groundShadow.pixels!=art.asset(0x4b,1,5).groundShadow.pixels ||
       !art.asset(0xdc,0,5).groundShadow.pixels)throw std::runtime_error("authorised body/shadow association");
    auto p=input(*FindCF1EnemyNativeSlot(1,5,0x42,0),bank0);NativeScenePlayer out;
    p.soldier.type=36;if(art.qualify(p,p.presentationGeometry,p.draw,h,out))throw std::runtime_error("other enemy type enabled");
    p.soldier.type=5;p.soldier.personType=2;rejected=false;
    try{art.qualify(p,p.presentationGeometry,p.draw,h,out);}catch(const std::exception&){rejected=true;}
    if(!rejected)throw std::runtime_error("invalid person accepted");
    auto bad=std::make_shared<std::vector<uint8_t>>(*bank0);bad->back()^=1;
    p=input(*FindCF1EnemyNativeSlot(1,5,0x42,0),bad);rejected=false;
    try{art.qualify(p,p.presentationGeometry,p.draw,h,out);}catch(const std::exception&){rejected=true;}
    if(!rejected)throw std::runtime_error("changed bank accepted");
    std::printf("PASS enemy5: %u slots, %u bodies, %u no-write, %u eligible ground links; 4B repeat/DC guard, height, opt-in and negative guards\n",slots,bodies,empty,shadows);
    return 0;
}catch(const std::exception& e){std::fprintf(stderr,"FAIL enemy5: %s\n",e.what());return 1;}}
