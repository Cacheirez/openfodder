// SPDX-License-Identifier: GPL-3.0-or-later
#include "../../../Source/Utils/NativePlayFeed.hpp"
#include <memory>
#include <cstdlib>
unsigned checks=0;
void need(bool x){++checks;if(!x){std::fprintf(stderr,"FAIL native play %u\n",checks);std::exit(1);}}
int main(int argc,char** argv){
    using namespace openfodder;
    if(argc==2 && std::string(argv[1])=="--size"){std::printf("%zu\n",sizeof(NativePlayShared));return 0;}
    double x=0,y=0;
    need(NativePlayMap(220.8,168,960,540,1920,1080,320,225,x,y));need(std::abs(x-52)<1e-10 && std::abs(y-70)<1e-10);
    need(!NativePlayMap(95,168,960,540,1920,1080,320,225,x,y));
    need(!NativePlayMap(864,168,960,540,1920,1080,320,225,x,y));
    need(!NativePlayMap(0,0,0,0,1920,1080,320,225,x,y));
    for(int pw:{640,1280,1920,3840})for(int ph:{450,900,1080,2160}){
        const double s=(std::min)(double(pw)/320,double(ph)/225),ox=std::floor((pw-320*s)/2),oy=std::floor((ph-225*s)/2);
        need(NativePlayMap(ox+100*s,oy+70*s,pw,ph,pw,ph,320,225,x,y));need(std::abs(x-100)<1e-9 && std::abs(y-70)<1e-9);
    }
    NativePlayPointer p;p.ns=1000000000;p.publication=5;p.epoch=2;p.scene=3;p.inside=p.world=p.focus=1;p.x=52;p.y=70;p.cameraX=310.25;p.cameraY=200.75;
    need(NativePlayFresh(p,3,p.ns+100));need(!NativePlayFresh(p,3,p.ns+250000001));need(!NativePlayFresh(p,4,p.ns+100));need(!NativePlayFresh(p,3,p.ns-1));
    int16_t mx=0,my=0;need(NativePlayWorld(p,311,201,mx,my));need(mx==19 && my==73);
    p.x=20;need(!NativePlayWorld(p,311,201,mx,my));p.x=52;p.focus=0;need(!NativePlayFresh(p,3,p.ns+100));p.focus=1;
    MissionVisualRoster shown,live;shown.selected=live.selected=0;shown.counts[0]=live.counts[0]=1;
    shown.allies[0]={3,9,1,200,200,0,0,true};live=shown;live.allies[0].x+=8;live.allies[0].y+=4;
    p.x=153;p.y=135;p.cameraX=100;p.cameraY=60;
    need(NativePlayWorld(p,100,60,mx,my));need(ReprojectMissionVisualSelection(shown,live,100,60,mx,my,206,196));need(mx==129 && my==143);
    live.allies[0].generation=10;need(!ReprojectMissionVisualSelection(shown,live,100,60,mx,my,206,196));
#ifdef _WIN32
    const std::string id="play_test_"+std::to_string(GetCurrentProcessId());NativePlayFeed a(id.c_str(),true),b(id.c_str(),false);
    need(a.valid() && b.valid());need(a.pointer(p,true));NativePlayPointer got;need(b.pointer(got) && got.epoch==2);
    NativePlayEvent e;for(unsigned i=0;i<64;++i){e.type=1;e.button=i;need(a.event(e,true));}need(!a.event(e,true));
    for(unsigned i=0;i<64;++i){need(b.event(e,false));need(e.button==i);}need(!b.event(e,false));
    std::unique_ptr<NativePlayScreen> s(new NativePlayScreen),r(new NativePlayScreen);s->w=48;s->h=225;s->frame=9;s->pixels[0]=0xff123456;
    need(b.screen(*s,true));need(a.screen(*r,false,9) && r->pixels[0]==0xff123456);need(!a.screen(*r,false,10));
    s->frame=10;need(b.screen(*s,true));need(a.screen(*r,false,10) && r->frame==10);
    s->mode=1;s->w=320;need(b.screen(*s,true));need(a.screen(*r,false,0) && r->mode==1);
#endif
    std::printf("PASS native play: %u checks (DPI, bands, native inverse, freshness, selection, queue, coherent HUD)\n",checks);
}
