// GPL-3.0-or-later. Camera inverse, event identity and resize rejection.
#include "Utils/MissionVisualInput.hpp"
#include <iostream>
#include <stdexcept>
using namespace openfodder;
static void require(bool b,const char* why){if(!b)throw std::runtime_error(why);}
int main(){try{
    MissionVisualInput input;
    input.epoch=7;input.publication=19;input.scene=3;input.inputScene=1;
    input.screen=ScreenTransform::FromDraw(1000,700,2000,1400,{16,16,320,225},{40,25,1920,1350});
    require(input.screen.valid,"screen geometry");
    require(input.current(7,1)&&!input.current(8,1)&&!input.current(7,2),"epoch/scene identity");
    auto blank=input;blank.publication=0;require(!blank.current(7,1),"unconfirmed image accepted");
    input.visual=true;input.cameraX=103;input.cameraY=59;input.mapX=96;input.mapY=48;
    input.visualMapX=99.75;input.visualMapY=50.25;
    size_t count=0;
    for(int cx : {96,103,112})for(int cy : {48,59,64})
        for(double x : {48.,48.25,100.5,319.99})for(double y : {0.,.75,100.5,224.99}){
            ScreenPoint p{x,y},canvas;int16_t mx=0,my=0;
            require(input.screen.WindowToCanvas(input.screen.CanvasToWindow(p),canvas),"window inverse");
            require(input.worldMouse(p,cx,cy,mx,my),"world inverse rejected");
            require(mx==std::floor(x+103+3.75)-32-cx && my==std::floor(y+59+2.25)+4-cy,
                "camera confused with drawn origin");
            ++count;
        }
    int16_t mx=0,my=0;
    input.visualMapX=96;input.visualMapY=48;
    require(input.worldMouse({100.5,80.5},103,59,mx,my)&&mx==68&&my==84,"native endpoint mismatch");
    input.visualMapX=95.25;input.visualMapY=47.25;
    require(input.worldMouse({48.,20.},103,59,mx,my)&&mx==15&&my==23,"negative fraction must floor");
    input.visualMapX=std::numeric_limits<double>::quiet_NaN();
    require(!input.worldMouse({48,20},103,59,mx,my),"nonfinite camera accepted");
    input.visualMapX=1e9;require(!input.worldMouse({48,20},103,59,mx,my),"overflow clamped");
    input.visual=false;require(!input.worldMouse({48,20},103,59,mx,my),"native image reprojected");
    std::cout<<"PASS visual input: "<<count<<" inverse cases, endpoint, negative floor, epoch/scene and invalid coordinates\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL visual input: "<<e.what()<<'\n';return 1;}}
