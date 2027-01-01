// GPL-3.0-or-later. Bounded synthetic CPU preflight; not SDL cadence or art qualification.
#define SCR60_TEMPORAL_FIXTURE_ONLY
#include "validate_scr60_temporal.cpp"
#include "Utils/MissionVisualSpace.hpp"
#include <chrono>
int main(){Fixture fixture("");auto f=fixture.frame(64,64);
f.orders.layers.erase(f.orders.layers.begin()+3,f.orders.layers.begin()+5);
auto t=std::make_shared<MissionTemporalData>(*f.temporal);f.temporal=t;for(auto& raw:t->sprites)raw.beforeLayer-=2;
MissionLayer sidebar;sidebar.destination=f.classic.destination;sidebar.operation=MissionLayerOperation::Sidebar;
sidebar.sidebar.pixels=std::make_shared<const std::vector<uint8_t>>(48*225,3);
sidebar.sidebar.destinationOffset=16*352+16;sidebar.sidebar.destinationStride=352;sidebar.sidebar.rows=225;
f.orders.layers.push_back(sidebar);
auto keep=[](const PreparedSpriteDraw&){OrderedSoldierAsset a;a.decision=SoldierArtDecision::KeepClassic;return a;};
using clock=std::chrono::steady_clock;
double preparation=0;MissionVisualImage image;
for(int i=0;i<10;++i){const auto begin=clock::now();image=ComposeMissionVisualImage(f,64.5,64.5,8,keep);
preparation+=std::chrono::duration<double,std::milli>(clock::now()-begin).count();}
// Diagnostic synthetic precomposited cells; not new art or resource coverage.
for(size_t y=60;y<110;++y)for(size_t x=80;x<100;++x)image.world.cells[y*352+x]=std::vector<uint32_t>(64,0xa0b0c0);
uint64_t checksum=0;std::vector<uint32_t> pixels(1280*900);double total=0;
for(int run=0;run<5;++run){auto begin=clock::now();
for(size_t y=0;y<900;++y)for(size_t x=0;x<1280;++x)pixels[y*1280+x]=image.sample(16+(x+.5)/4,16+(y+.5)/4);
total+=std::chrono::duration<double,std::milli>(clock::now()-begin).count();for(auto pixel:pixels)checksum+=pixel;}
uint64_t optimizedChecksum=0;double optimized=0;
for(int run=0;run<5;++run){auto begin=clock::now();auto raster=RasterizeMissionVisualImage(image,{16,16,320,225},1280,900);
optimized+=std::chrono::duration<double,std::milli>(clock::now()-begin).count();for(auto pixel:raster.pixels)optimizedChecksum+=pixel;}
if(checksum!=optimizedChecksum)return 1;
std::cout<<"{\"preparation_mean_ms\":"<<preparation/10<<",\"sampling_mean_ms\":"<<total/5
<<",\"optimized_mean_ms\":"<<optimized/5<<",\"width\":1280,\"height\":900,\"hd_cells\":1000,\"checksum\":"<<checksum<<"}\n";
}
