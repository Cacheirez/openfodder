// SPDX-License-Identifier: GPL-3.0-or-later
#include "../../../Source/Utils/NativeSceneFeed.hpp"
#include "../../../Source/Utils/NativeSceneLayers.hpp"
#include <memory>
#include <cstdlib>
int checks=0;
void need(bool ok){++checks;if(!ok){std::fprintf(stderr,"FAIL native scene check %d\n",checks);std::exit(1);}}
int main(int argc,char** argv){
    using namespace openfodder;
    if(argc==2 && std::string(argv[1])=="--size"){std::printf("%zu\n",sizeof(NativeSceneFrame));return 0;}
    std::unique_ptr<NativeSceneFrame> f(new NativeSceneFrame);
    auto& h=f->h;h.valid=1;h.serial=1;h.width=128;h.height=64;h.mapWidth=8;h.mapHeight=4;h.atlasBytes=256;
    h.camera.active=1;h.camera.width=64;h.camera.height=32;h.mapEntries=32;
    h.palette[1]=0x123456;h.palette[2]=0x234567;h.palette[33]=0x345678;
    for(unsigned y=0;y<16;++y){f->atlas[y*2]=255;f->atlas[y*2+1]=255;f->atlas[128+32+y*2]=255;f->atlas[128+32+y*2+1]=255;}
    for(unsigned y=0;y<4;++y)for(unsigned x=0;x<8;++x){unsigned i=y*8+x;f->map[i]=uint16_t(x%2);f->tiles[h.tileCount++]={i*2,uint16_t(x%2),uint16_t(x*16),uint16_t(y*16),0,0,0};}
    NativeSceneComposition c;need(c.compose(*f));
    for(unsigned y=0;y<64;++y)for(unsigned x=0;x<128;++x){need(c.indices[y*128+x]==(x/16%2?2:1));need(c.overlay[y*128+x]==0);}
    const unsigned p=20*128+68;
    f->writes[0]={p,32,1,0};h.writeCount=1;need(c.compose(*f));need(c.indices[p]==33 && c.overlay[p]==0xff345678);
    f->writes[1]={p,0,0,0};h.writeCount=2;need(c.compose(*f));need(c.indices[p]==0 && c.overlay[p]==0xff000000);
    f->writes[2]={0,0,2,0};f->writes[3]={p,2,0,0};f->writes[4]={0,0,3,0};h.writeCount=5;
    need(c.compose(*f));need(c.indices[p]==0 && c.mask[p]);
    f->writes[0]={0,0,2,0};f->writes[1]={p,2,0,0};f->writes[2]={0,0,3,0};h.writeCount=3;
    need(c.compose(*f));need(c.indices[p]==1 && !c.mask[p]);
    f->writes[3]={0,2,4,0};h.writeCount=4;need(c.compose(*f));need(c.indices[p]==2 && c.mask[p]);
    f->writes[4]={0xffffff,1,0,0};h.writeCount=5;need(!c.compose(*f));
    h.writeCount=0;f->map[0]=1;f->tiles[0].id=1;need(c.compose(*f));need(c.indices[0]==2); // mutable terrain
    need(NativeSceneTilePixel(*f,1,0,0)==2 && NativeSceneTilePixel(*f,448,0,0)==0);
    need(NativeSceneColor(h,0)==0xff000000 && NativeSceneColor(h,255)==0xff000000);
    f->tiles[0].x=120;need(c.compose(*f)); // packed native overscan crosses the row
    f->tiles[0].y=63;need(!c.compose(*f));f->tiles[0].x=f->tiles[0].y=0;
    h.actorCount=513;need(!c.compose(*f));h.actorCount=0;
    h.mapEntries=31;need(!c.compose(*f));h.mapEntries=65537;need(!c.compose(*f));
    h.mapEntries=33;f->map[32]=0x1234;
#ifdef _WIN32
    const std::string id="scene_test_"+std::to_string(GetCurrentProcessId());
    NativeSceneFeed reader(id.c_str(),true),writer(id.c_str(),false);need(reader.valid() && writer.valid());
    std::unique_ptr<NativeSceneFrame> copy(new NativeSceneFrame);need(writer.transfer(*f,true));need(reader.transfer(*copy,false));
    need(copy->h.serial==1 && copy->map[0]==1 && copy->map[32]==0x1234 && copy->atlas[160]==255);need(!reader.transfer(*copy,false));
    f->h.serial=2;f->h.valid=0;need(writer.transfer(*f,true) && reader.transfer(*copy,false));need(!ValidNativeScene(copy->h));
#endif
    // Regression: a native write after an HD body must occlude it even when
    // it writes zero, ORs the same index, or restores a saved HD composition.
    f->h.valid=1;f->h.version=2;f->h.playerArt=1;f->h.playerCount=1;
    f->h.writeCount=6;f->h.palette[0]=0;f->h.palette[1]=0x123456;f->h.palette[2]=0x345678;
    f->writes[0]={10,2,0,0};f->writes[1]={11,2,0,0};
    f->writes[2]={0,0,2,0};f->writes[3]={10,0,0,0};
    f->writes[4]={11,0,1,0};f->writes[5]={0,0,3,0};
    NativeScenePlayer body;body.begin=0;body.end=2;body.generation=1;body.scene=1;body.width=2;body.height=1;
    f->players[0]=body;
    NativeSceneComposition nativeOracle;NativeSceneLayers layers;
    need(nativeOracle.compose(*f));layers.compose(*f,nativeOracle.indices);
    need(layers.items.size()==1 && layers.items[0].player); // Restore recovers the body, not the later native writes.
    f->h.writeCount=5;need(nativeOracle.compose(*f));layers.compose(*f,nativeOracle.indices);
    need(layers.items.size()==2 && layers.items[0].player && !layers.items[1].player);
    need(layers.native[layers.items[1].index][10]==0xff000000u);
    need(layers.native[layers.items[1].index][11]==0xff345678u);
    f->writes[5]={0,1,4,0};f->h.writeCount=6;need(nativeOracle.compose(*f));layers.compose(*f,nativeOracle.indices);
    need(layers.items.size()==1 && !layers.items[0].player && layers.native[0][10]==0xff123456u);
    f->players[0].end=7;bool rejected=false;
    try{layers.compose(*f,nativeOracle.indices);}catch(const std::exception&){rejected=true;}need(rejected);
    f->h.writeCount=2;f->players[0]=body;f->players[0].type=23;f->players[0].sheet=150;
    f->players[0].variant=1;f->players[0].clipX=int16_t(f->h.width);f->players[0].clipY=int16_t(f->h.height);
    need(nativeOracle.compose(*f));layers.compose(*f,nativeOracle.indices);need(layers.items.size()==1 && layers.items[0].player);
    f->players[0].variant=2;rejected=false;
    try{layers.compose(*f,nativeOracle.indices);}catch(const std::exception&){rejected=true;}need(rejected);
    std::printf("PASS native scene: %d checks (palette, zero/OR, order, Save/Restore, mutable terrain, bounded feed, ordered HD layers), bytes=%zu\n",checks,sizeof(NativeSceneFrame));
}
