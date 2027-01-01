// SPDX-License-Identifier: GPL-3.0-or-later
#include "../../../Source/Utils/NativePlayFeed.hpp"
#include "Viewport16_9.hpp"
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
    // Same native intentions through the accepted wide framing, including
    // fractional DPI/letterboxing, HUD priority and centred pause/map UI.
    for(int pw:{1280,1920,3840})for(int ph:{720,1080,2160})for(int dpi:{100,125,150,175,200,300}){
        const int ww=pw*100/dpi,wh=ph*100/dpi;
        const double s=(std::min)(double(pw)/400,double(ph)/225),ox=std::floor((pw-400*s)/2),oy=std::floor((ph-225*s)/2);
        auto map=[&](double u,bool ui){return Viewport16_9Map((ox+u*s)*ww/pw,(oy+70*s)*wh/ph,ww,wh,pw,ph,ui,x,y);};
        for(double native:{0.0,20.0,47.5,48.0,153.25,319.5}){
            need(map(Viewport16_9DisplayX(native,false),false));need(std::abs(x-native)<1e-8 && std::abs(y-70)<1e-8);
            need(map(Viewport16_9DisplayX(native,true),true));need(std::abs(x-native)<1e-8 && std::abs(y-70)<1e-8);
            need(ViewportFitMap((ox+(native+40)*s)*ww/pw,(oy+70*s)*wh/ph,ww,wh,pw,ph,true,40,x,y));need(std::abs(x-native)<1e-8 && std::abs(y-70)<1e-8);
        }
        for(double outside:{48.0,79.5,80.0,111.5,384.0,399.5})need(!map(outside,false));
        need(!map(39.5,true));need(!map(360.0,true));
        for(double margin:{39.5,360.0})need(!ViewportFitMap((ox+margin*s)*ww/pw,(oy+70*s)*wh/ph,ww,wh,pw,ph,true,40,x,y));
        for(double camera:{16.0,48.25,200.5,448.0}){
            const double visual=ViewportFitCamera(camera,16,448),shift=camera-visual;
            need(visual>=16 && visual+352<=720);need(shift>=0 && shift<=80);
            for(double native:{0.0,20.0,47.5,48.0,153.25,319.5}){
                const double u=ViewportFitDisplayX(native,false,shift);
                need(ViewportFitMap((ox+u*s)*ww/pw,(oy+70*s)*wh/ph,ww,wh,pw,ph,false,shift,x,y));
                need(std::abs(x-native)<1e-8 && std::abs(y-70)<1e-8);
            }
            if(shift>0)need(!ViewportFitMap((ox+(48+shift/2)*s)*ww/pw,(oy+70*s)*wh/ph,ww,wh,pw,ph,false,shift,x,y));
        }
    }
    for(int camera=16;camera<=448;++camera)for(double fraction:{0.0,.25,.5,.75})for(double width:{352.0,400.0}){
        const double visual=ViewportFitCamera((std::min)(448.0,camera+fraction),16,448,width);
        need(visual>=16 && visual+width<=720);
    }
    need(Viewport16_9Map(217.25,135,400,225,400,225,false,x,y));
    need(x==153.25 && y==135);
    for(int pw:{640,1280,1920,3840})for(int ph:{450,900,1080,2160}){
        const double s=(std::min)(double(pw)/320,double(ph)/225),ox=std::floor((pw-320*s)/2),oy=std::floor((ph-225*s)/2);
        need(NativePlayMap(ox+100*s,oy+70*s,pw,ph,pw,ph,320,225,x,y));need(std::abs(x-100)<1e-9 && std::abs(y-70)<1e-9);
    }
    // Every displayed world pixel must preserve its ground intention, while
    // the physical HUD is never shifted into the world. The legacy map above
    // keeps its previous rejection behaviour for old candidates.
    for(int pw:{1280,1920,3840})for(int dpi:{100,125,175,200})for(double shift:{0.0,40.0,80.0}){
        const int ww=pw*100/dpi,ph=pw*225/400,wh=ph*100/dpi;
        const double scale=double(pw)/400;
        for(double display:{0.0,20.0,47.5,48.0,67.25,87.5,200.5,319.5,399.5}){
            bool world=false;
            need(ViewportFitWorldMap(display*scale*ww/pw,70*scale*wh/ph,ww,wh,pw,ph,shift,x,y,world));
            need(world==(display>=48));need(std::abs(x-(world?display-shift:display))<1e-8 && std::abs(y-70)<1e-8);
            NativePlayPointer point;point.world=world?2:0;point.x=x;point.y=y;point.cameraX=200;point.cameraY=100;
            int16_t px=0,py=0;
            if(world){need(NativePlayWorld(point,200,100,px,py));need(px==int(std::floor(display-shift))-32 && py==74);}
            else need(!NativePlayWorld(point,200,100,px,py));
        }
        bool world=false;need(!ViewportFitWorldMap(400*scale*ww/pw,70*scale*wh/ph,ww,wh,pw,ph,shift,x,y,world));
    }
    NativePlayPointer external;external.world=2;external.x=20;external.y=100;external.cameraX=200;external.cameraY=100;
    int16_t ex=0,ey=0;need(NativePlayWorld(external,201,101,ex,ey));need(ex==-13 && ey==103);
    external.world=1;need(!NativePlayWorld(external,201,101,ex,ey));external.world=2;external.x=-33;need(!NativePlayWorld(external,200,100,ex,ey));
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
