// GPL-3.0-or-later. Synthetic retained bodies/shadows; no new native/art signatures.
#define SCR60_TEMPORAL_FIXTURE_ONLY
#include "validate_scr60_temporal.cpp"
#include "Utils/MissionVisualMotion.hpp"
int main(){try{
    Fixture fixture("");fixture.actors[0].soldier.sheet=2;
    auto& shadow=fixture.actors[2].nativeAmiga8;shadow.cf1=true;shadow.role=3;
    shadow.ownerSlot=0;shadow.ownerGeneration=1;shadow.ownerType=0;
    auto a=fixture.frame(64,64,1,272);
    fixture.actors[0].soldier.geometry.spriteX+=2;fixture.actors[0].soldier.geometry.spriteY+=1;
    fixture.actors[2].soldier.geometry.spriteX+=2;fixture.actors[2].soldier.geometry.spriteY+=1;
    auto b=fixture.frame(64,64,4,272);
    auto modern=[](const PreparedSpriteDraw&){return true;};
    size_t cases=0;
    for(unsigned d:{8u,12u}){
        const auto motion=PrepareMissionVisualMotion(a,b,64,64,.5,d,modern);
        require(motion.size()==2,"body/shadow pair not translated");
        require(motion.at({1,0,1})==std::make_pair(1.,.5) && motion.at({1,2,3})==std::make_pair(1.,.5),"body/shadow delta differs");
        require(PrepareMissionVisualMotion(a,b,64,64,0,d,modern).empty(),"first endpoint moved");
        require(PrepareMissionVisualMotion(a,b,64,64,1,d,modern).empty(),"second endpoint moved twice");
        auto noShadow=[](const PreparedSpriteDraw& p){return p.soldier.type!=22;};
        require(PrepareMissionVisualMotion(a,b,64,64,.5,d,noShadow).empty(),"body moved without modern shadow");
        auto changed=b;auto temporal=std::make_shared<MissionTemporalData>(*b.temporal);changed.temporal=temporal;
        temporal->sprites[2].prepared.soldier.geometry.spriteX++;
        require(PrepareMissionVisualMotion(a,changed,64,64,.5,d,modern).empty(),"inconsistent shadow did not freeze body");
        temporal=std::make_shared<MissionTemporalData>(*b.temporal);changed.temporal=temporal;
        temporal->sprites[0].prepared.soldier.geometry.height=1;
        require(PrepareMissionVisualMotion(a,changed,64,64,.5,d,modern).empty(),"height was interpolated");
        temporal=std::make_shared<MissionTemporalData>(*b.temporal);changed.temporal=temporal;
        temporal->sprites[0].prepared.soldier.generation++;
        require(PrepareMissionVisualMotion(a,changed,64,64,.5,d,modern).empty(),"recycled actor moved");
        cases+=7;
    }
    std::cout<<"PASS motion plan: "<<cases<<" body/shadow/identity/height/endpoint cases\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL motion plan: "<<e.what()<<'\n';return 1;}}
