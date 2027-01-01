// SPDX-License-Identifier: GPL-3.0-or-later
// Fault injection into presentation capture only; no game or private data.
#include "../../../Source/Utils/NativeSceneRecorder.hpp"
#include <stdexcept>
int main(){try{
    using namespace openfodder;
    _putenv_s("OPENFODDER_SCENE_WIDE","");
    _putenv_s("OPENFODDER_SCENE_PLAYER_ART","");
    _putenv_s("OPENFODDER_SCENE_VERIFY","1");
    const auto id="scene_failure_"+std::to_string(GetCurrentProcessId());
    NativeSceneFeed reader(id.c_str(),true);NativeSceneRecorder recorder(id.c_str());
    if(!reader.valid() || !recorder.valid())throw std::runtime_error("test channel");
    NativeCameraSample camera;camera.active=1;camera.scene=131073;camera.width=64;camera.height=32;
    std::array<uint32_t,255> palette{};palette[1]=0x123456;
    std::vector<uint8_t> map(64),oracle(128*64);
    TerrainDraw terrain;terrain.format=TerrainFormat::Amiga;
    terrain.base=std::make_shared<const std::vector<uint8_t>>(128,0);
    terrain.tiles.push_back({0,64,16,0,0,0});
    int surface=0;
    auto begin=[&]{recorder.begin(camera,&surface,128,64,8,4,0,0,palette.data());recorder.terrain(terrain,map);};
    begin();if(!recorder.worldValid())throw std::runtime_error("valid terrain rejected");
    IndexedProducerDraw bad;bad.writes.push_back({128*64,1,false});
    recorder.pixels(bad,&surface);recorder.end(oracle.data(),oracle.size());
    auto packet=std::make_unique<NativeSceneFrame>();
    if(!reader.transfer(*packet,false) || packet->h.valid || recorder.worldValid())
        throw std::runtime_error("invalid write no longer rejects scene");
    begin();IndexedProducerDraw good;const size_t at=20*128+65;
    good.writes.push_back({int64_t(at),1,false});oracle[at]=1;
    recorder.pixels(good,&surface);recorder.end(oracle.data(),oracle.size());
    NativeSceneComposition replay;
    if(!reader.transfer(*packet,false) || !packet->h.valid || !replay.compose(*packet) || replay.indices!=oracle)
        throw std::runtime_error("subsequent coherent capture or oracle changed");
    std::puts("PASS scene failure: invalid bounds still rejected; next capture and native oracle intact");return 0;
}catch(const std::exception& e){std::fprintf(stderr,"FAIL scene failure: %s\n",e.what());return 1;}}
