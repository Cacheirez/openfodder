// GPL-3.0-or-later. Ordered per-command motion, native occluders and Save/Restore.
#define main OrderedOriginalContractMain
#include "test_ordered_soldier_art.cpp"
#undef main
#include <cmath>
static OrderedSoldierAsset asset(const PreparedSpriteDraw& p,unsigned d){
    OrderedSoldierAsset a;a.decision=SoldierArtDecision::Replace;a.width=16;a.height=14;a.density=d;
    auto pixels=std::make_shared<std::vector<uint32_t>>(224*d*d);
    for(size_t y=0;y<14*d;++y)for(size_t x=0;x<16*d;++x)
        (*pixels)[y*16*d+x]=((x+y)%5?0xc0000000u:0u)|(p.soldier.slot?0x00aa11:0xdd0022);
    a.pixels=pixels;
    if(p.soldier.type==0){a.groundShadow.width=3;a.groundShadow.height=3;a.groundShadow.density=d;
        a.groundShadow.xQuarters=13;a.groundShadow.yQuarters=52;
        a.groundShadow.pixels=std::make_shared<const std::vector<uint32_t>>(9*d*d,0x80000000u);}
    return a;
}
int main(){size_t checks=0;
 for(bool amiga:{false,true})for(unsigned d:{8u,12u}){
  auto target=surface();const auto id=target.initial.destination;
  auto a=body(amiga,id,20,20),b=body(amiga,id,27,24,1);
  MissionLayer clear;clear.destination=id;clear.operation=MissionLayerOperation::Pixels;
  clear.pixels.writes={{25*96+25,0,false},{26*96+26,5,false},{27*96+27,0,true}};
  MissionLayer save;save.destination=id;save.operation=MissionLayerOperation::Save;
  MissionLayer restore=save;restore.operation=MissionLayerOperation::Restore;
  MissionLayerSequence scene;scene.destinations={target};scene.layers={a,save,b,restore,clear,b};
  auto resolver=[&](const PreparedSpriteDraw& p){return asset(p,d);};
  for(auto shift:{std::pair<double,double>{2,1},{.5,.25},{-.5,.75},{.125,-.5}}){
   const std::function<std::pair<double,double>(const PreparedSpriteDraw&)> motion=
    [&](const PreparedSpriteDraw& p){return p.soldier.slot?std::pair<double,double>{0,0}:shift;};
   auto actual=ComposeOrderedSoldierArt(scene,id,d,resolver,64u*1024u*1024u,nullptr,nullptr,&motion);
   std::vector<uint32_t> expected(96*64*d*d,0xff112233),saved;
   std::vector<uint8_t> indices(96*64,5),savedIndices;
   for(const auto& l:scene.layers){
    if(l.operation==MissionLayerOperation::Save){saved=expected;savedIndices=indices;continue;}
    if(l.operation==MissionLayerOperation::Restore){expected=saved;indices=savedIndices;continue;}
    if(l.operation==MissionLayerOperation::Pixels){for(const auto& write:l.pixels.writes){
      auto& index=indices[size_t(write.offset)];index=write.bitwiseOr?uint8_t(index|write.value):write.value;
      const auto color=index?target.initial.indexed.colors[index]:0;
      for(size_t py=0;py<d;++py)for(size_t px=0;px<d;++px)
        expected[(size_t(write.offset)/96*d+py)*96*d+(size_t(write.offset)%96)*d+px]=color;
     }continue;}
    const auto art=resolver(l.soldier);const auto delta=motion(l.soldier);
    const int dx=int(std::llround(delta.first*d)),dy=int(std::llround(delta.second*d));
    if(art.groundShadow.pixels){
      const int left=l.soldier.draw.x*int(d)+13*int(d)/4+dx,top=l.soldier.draw.y*int(d)+52*int(d)/4+dy;
      for(int y=0;y<3*int(d);++y)for(int x=0;x<3*int(d);++x){
        const int xx=left+x,yy=top+y;
        if(xx>=0 && yy>=0 && xx<96*int(d) && yy<64*int(d))
          expected[size_t(yy)*96*d+xx]=SoldierBlend(0x80000000u,expected[size_t(yy)*96*d+xx]);
      }
    }
    for(int y=0;y<14*int(d);++y)for(int x=0;x<16*int(d);++x){
      const auto pixel=(*art.pixels)[size_t(y)*16*d+x];
      const int xx=l.soldier.draw.x*int(d)+x+dx,yy=l.soldier.draw.y*int(d)+y+dy;
      if(xx>=0 && yy>=0 && xx<96*int(d) && yy<64*int(d))
        expected[size_t(yy)*96*d+xx]=SoldierBlend(pixel,expected[size_t(yy)*96*d+xx]);
    }
   }
   assert(actual.translated==1);
   for(size_t y=0;y<64*d;++y)for(size_t x=0;x<96*d;++x){
    assert(at(actual,x/d,y/d,x%d,y%d)==expected[y*96*d+x]);++checks;
   }
  }
  auto baseline=ComposeOrderedSoldierArt(scene,id,d,resolver);
  const std::function<std::pair<double,double>(const PreparedSpriteDraw&)> zero=[](const PreparedSpriteDraw&){return std::pair<double,double>{0,0};};
  auto endpoint=ComposeOrderedSoldierArt(scene,id,d,resolver,64u*1024u*1024u,nullptr,nullptr,&zero);
  assert(baseline.cells==endpoint.cells && baseline.background.pixels==endpoint.background.pixels && !endpoint.translated);
 }
 std::cout<<"PASS visual command motion: "<<checks<<" pixels, native zero/same/OR0, two actors, Save/Restore and exact endpoints\n";
}
