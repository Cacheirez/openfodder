// GPL-3.0-or-later. Native endpoints and fractional world / fixed UI oracle.
#define SCR60_TEMPORAL_FIXTURE_ONLY
#include "validate_scr60_temporal.cpp"
#include "Utils/MissionVisualSpace.hpp"
static MissionFrame scene(Fixture& fixture,int x,int y,int viewWidth=288){
    auto f=fixture.frame(x,y,1,viewWidth);
    // The diagnostic write in the original fixture is cancelled by Restore.
    // Remove that balanced probe to exercise the native terrain/world/UI grammar.
    f.orders.layers.erase(f.orders.layers.begin()+3,f.orders.layers.begin()+5);
    auto t=std::make_shared<MissionTemporalData>(*f.temporal);f.temporal=t;
    for(auto& raw:t->sprites)raw.beforeLayer-=2;
    require(RasterizeMissionLayers(f.orders,f.classic.destination).pixels==f.classic.pixels,"balanced probe changed endpoint");
    return f;
}
int main(int argc,char** argv){try{
    require(argc==1 || argc==2,"usage: visual-space [verified-private-CD32-directory]");
    Fixture fixture(argc==2?argv[1]:"");
    auto keep=[](const PreparedSpriteDraw&){OrderedSoldierAsset a;a.decision=SoldierArtDecision::KeepClassic;return a;};
    size_t endpoints=0,samples=0,rejections=0;
    const std::pair<int,int> points[]={{16,0},{31,0},{32,0},{64,15},{64,16},{128,128},{432,351}};
    for(const auto& p:points){
        auto f=scene(fixture,p.first,p.second);
        // Distinct UI writes deliberately cover terrain and actor output. Zero,
        // equal colour and OR 0 must remain writes, not inferred transparency.
        auto& ui=f.orders.layers.back().pixels;
        ui.put(90*352+100,0);ui.put(91*352+101,19);ui.addBits(91*352+101,32);
        ui.addBits(92*352+102,0);
        auto expected=RasterizeMissionLayers(f.orders,f.classic.destination);
        for(unsigned density:{1u,8u,12u}){
            auto image=ComposeMissionVisualImage(f,p.first,p.second,density,keep);
            for(size_t y=16;y<241;++y)for(size_t x=16;x<336;++x)
                require(image.sample(x+.5,y+.5)==expected.pixels[y*352+x],"integer endpoint differs from ordered native");
            ++endpoints;
            // Oracle from independent native world composition; fixed UI is
            // applied at output coordinates after fractional world lookup.
            auto split=PrepareMissionVisualLayers(f,p.first,p.second);
            const auto world=ComposeMissionLayers(split.world).surfaces.front();
            for(double fraction:{.125,.5,.875,.999}){
                image.fractionX=fraction;image.fractionY=1-fraction;
                for(size_t y=16;y<241;y+=7)for(size_t x=16;x<336;x+=9){
                    const double px=x+.5,py=y+.5;
                    const size_t source=size_t(py+image.fractionY)*352+size_t(px+image.fractionX);
                    auto index=(*world.indexed.indices)[source];
                    // This is the original explicit suffix, not the compiled UI map.
                    for(const auto& w:f.orders.layers.back().pixels.writes)if(size_t(w.offset)==y*352+x)
                        index=w.bitwiseOr?uint8_t(index|w.value):w.value;
                    const auto color=index && index<world.indexed.colors.size()?world.indexed.colors[index]:0;
                    require(image.sample(px,py)==color,"fractional world or fixed UI oracle");++samples;
                }
                require(image.sample(100.01,90.01)==0,"zero UI moved with world");
                require(image.sample(101.01,91.01)==image.colors[51],"ordered UI OR moved with world");
            }
        }
    }
    // Native CD32 uses camera 272 + sidebar 48 = window 320, while the
    // conservative original fixture retained a 288-wide map region. Exercise
    // native right edge 448 too, without changing any engine dimensions.
    const std::pair<int,int> nativePoints[]={{16,0},{31,0},{32,0},{64,0},{64,15},{64,16},{64,64},
        {96,96},{128,128},{128,128},{96,96},{16,0},{432,0},{448,0},{448,351},{16,351},{16,0}};
    for(const auto& point:nativePoints){
        auto native=scene(fixture,point.first,point.second,272);
        const auto auxiliary=target();native.orders.destinations.push_back(auxiliary);
        auto temporal=std::make_shared<MissionTemporalData>(*native.temporal);native.temporal=temporal;
        auto p=fixture.actors.front();p.soldier.geometry.spriteX=int16_t(point.first+80);
        p.soldier.geometry.spriteY=int16_t(point.second+80);p.soldier.geometry.mapX=int16_t(point.first);
        p.soldier.geometry.mapY=int16_t(point.second);p.draw=PrepareSpriteDraw(p.soldier.geometry);
        MissionTemporalSprite raw;raw.beforeLayer=native.orders.layers.size();raw.prepared=p;
        raw.destination=auxiliary.initial.destination;raw.nativeVisible=p.draw.visible;temporal->sprites.push_back(raw);
        if(p.draw.visible){MissionLayer layer;layer.operation=MissionLayerOperation::Soldier;layer.destination=raw.destination;
            layer.soldier=p;native.orders.layers.push_back(layer);}
        MissionLayer auxUi;auxUi.destination=raw.destination;auxUi.role=MissionLayerRole::Sidebar;auxUi.pixels.put(40*352+40,0);
        native.orders.layers.push_back(auxUi);
        const auto expected=RasterizeMissionLayers(native.orders,native.classic.destination);
        const auto image=ComposeMissionVisualImage(native,point.first,point.second,8,keep);
        const auto actual=RasterizeMissionVisualImage(image,{0,0,352,364},352,364);
        require(actual.pixels==expected.pixels,"native 272-wide endpoint/auxiliary target differs");++endpoints;
    }
    auto f=scene(fixture,64,64);
    MissionLayer sidebar;sidebar.destination=f.classic.destination;sidebar.operation=MissionLayerOperation::Sidebar;
    sidebar.sidebar.pixels=std::make_shared<const std::vector<uint8_t>>(48*10,0);
    sidebar.sidebar.destinationOffset=16*352+16;sidebar.sidebar.destinationStride=352;sidebar.sidebar.rows=10;
    f.orders.layers.push_back(sidebar);
    auto cursor=fixture.actors.front();cursor.soldier.geometry.mapX=64;cursor.soldier.geometry.mapY=64;
    cursor.draw=PrepareSpriteDraw(cursor.soldier.geometry);cursor.isCursor=true;
    MissionLayer cursorLayer;cursorLayer.destination=f.classic.destination;cursorLayer.operation=MissionLayerOperation::Soldier;
    cursorLayer.soldier=cursor;f.orders.layers.push_back(cursorLayer);
    const auto typedOracle=RasterizeMissionLayers(f.orders,f.classic.destination);
    auto image=ComposeMissionVisualImage(f,64,64,8,keep);
    for(size_t y=16;y<241;++y)for(size_t x=16;x<336;++x)
        require(image.sample(x+.5,y+.5)==typedOracle.pixels[y*352+x],"typed sidebar/cursor endpoint");
    ++endpoints;image.fractionX=.75;image.fractionY=.25;
    for(size_t y=16;y<26;++y)for(size_t x=16;x<64;++x)
        require(image.sample(x+.5,y+.5)==0,"typed zero sidebar shifted");
    image.fractionX=image.fractionY=0;
    const size_t n=80*352+80;
    image.world.cells[n]=std::vector<uint32_t>(64,0xabcdef);
    require(image.sample(80.25,80.25)==0xabcdef,"HD world cell lost");
    image.screen[n].append({ptrdiff_t(n),0,true});
    const auto index=(*image.indices)[n];
    require(image.sample(80.25,80.25)==(index && index<image.colors.size()?image.colors[index]:0),"OR 0 did not erase HD in native turn");
    // Optimized raster must match the independent scalar oracle at each output
    // centre, including noninteger scaling, crops, UI and subcell HD samples.
    size_t rasterSamples=0;
    PresentationTarget reusedRaster;
    for(unsigned density:{1u,8u,12u})for(double fraction:{0.,.125,.5,.875}){
        image.world.density=density;image.world.cells[n].resize(density*density,0xabcdef);
        for(size_t sub=0;sub<density*density;++sub)image.world.cells[n][sub]=uint32_t(0x10203*sub);
        // A second cell has no UI write and exercises its HD subpixel lookup.
        image.world.cells[n+1]=image.world.cells[n];
        image.fractionX=fraction;image.fractionY=fraction;
        for(const auto& crop:{ScreenRect{16,16,320,225},ScreenRect{70.25,70.5,23.5,19.25}}){
            const size_t width=157,height=113;
            const auto raster=RasterizeMissionVisualImage(image,crop,width,height);
            const auto priorStorage=reusedRaster.pixels.data();
            RasterizeMissionVisualImageInto(image,crop,width,height,reusedRaster);
            require(reusedRaster.pixels==raster.pixels,"reused raster differs");
            require(!priorStorage || reusedRaster.pixels.data()==priorStorage,"same-size raster allocated again");
            for(size_t y=0;y<height;++y)for(size_t x=0;x<width;++x){
                const auto expected=image.sample(crop.x+(x+.5)*crop.w/width,crop.y+(y+.5)*crop.h/height);
                require(raster.pixels[y*width+x]==expected,"optimized raster differs from scalar oracle");++rasterSamples;
            }
        }
    }
    auto reject=[&](auto action){mustReject(action);++rejections;};
    for(auto size:{std::pair<size_t,size_t>{640,450},{320,225}}){
        const ScreenRect crop{16,16,320,225};
        RasterizeMissionVisualImageInto(image,crop,size.first,size.second,reusedRaster);
        for(size_t y=0;y<size.second;++y)for(size_t x=0;x<size.first;++x){
            require(reusedRaster.pixels[y*size.first+x]==image.sample(
                crop.x+(x+.5)*crop.w/size.first,crop.y+(y+.5)*crop.h/size.second),"resized raster differs from scalar oracle");
            ++rasterSamples;
        }
    }
    auto detached=CaptureMissionVisualScreen(f);
    const auto splitScreen=PrepareMissionVisualLayers(f,64,64).screen;
    require(detached.size()==splitScreen.size(),"transient UI size differs");
    for(const auto& item:detached){const auto& other=splitScreen.at(item.first);
        require(item.second.keep==other.keep && item.second.value==other.value,"transient UI operations differ");}
    auto emptySidebar=f;MissionLayer extraSidebar;extraSidebar.destination=f.classic.destination;
    extraSidebar.operation=MissionLayerOperation::Sidebar;emptySidebar.orders.layers.push_back(extraSidebar);
    require(CaptureMissionVisualScreen(emptySidebar).size()==detached.size(),"empty sidebar rejected");
    auto corruptSidebar=emptySidebar;auto& side=corruptSidebar.orders.layers.back().sidebar;
    side.rows=2;side.destinationStride=f.classic.width;side.destinationOffset=std::numeric_limits<size_t>::max()-16;
    side.pixels=std::make_shared<const std::vector<uint8_t>>(96);
    reject([&]{CaptureMissionVisualScreen(corruptSidebar);});
    auto unavailable=[&](auto action){bool caught=false;try{action();}catch(const TemporalUnavailable&){caught=true;}
        require(caught,"unavailable presentation did not use native classification");++rejections;};
    unavailable([&]{PrepareMissionVisualLayers(fixture.frame(64,64),64,64);}); // interleaved diagnostic UI
    auto bad=f;MissionLayer restore;restore.destination=f.classic.destination;restore.operation=MissionLayerOperation::Restore;
    bad.orders.layers.push_back(restore);unavailable([&]{PrepareMissionVisualLayers(bad,64,64);});
    auto corrupt=std::make_shared<MissionTemporalData>(*f.temporal);auto invalid=f;invalid.temporal=corrupt;corrupt->mapWidth=0;
    bool realError=false;try{ComposeMissionVisualImage(invalid,64.5,64,8,keep);}catch(const std::invalid_argument&){realError=true;}
    require(realError,"bad map geometry hidden as missing temporal pair");++rejections;
    reject([&]{ComposeMissionVisualImage(f,std::numeric_limits<double>::infinity(),64,8,keep);});
    reject([&]{ComposeMissionVisualImage(f,432.5,64,8,keep);});
    reject([&]{ComposeMissionVisualImage(f,64,351.25,8,keep);});
    reject([&]{ComposeMissionVisualImage(f,64,64,8,[](const PreparedSpriteDraw&){return OrderedSoldierAsset{};});});
    reject([&]{RasterizeMissionVisualImage(image,{16,16,320,225},1280,900,1024);});
    reject([&]{RasterizeMissionVisualImage(image,{16,16,320,225},0,900);});
    image.fractionX=image.fractionY=0;
    reject([&]{RasterizeMissionVisualImage(image,{352,16,1e-300,1},1,1);});
    image.fractionX=1;reject([&]{image.sample(80,80);});
    std::cout<<"PASS visual space: endpoints="<<endpoints<<" fractional-samples="<<samples<<" raster-samples="<<rasterSamples
             <<" fixed-zero/OR/HD=PASS rejections="<<rejections<<'\n';return 0;
}catch(const std::exception& e){std::cerr<<"FAIL visual space: "<<e.what()<<'\n';return 1;}}
