// GPL-3.0-or-later. Diagnostic copy only. Original terrain bytes stay private.
#pragma once
#include "Utils/MissionLayers.hpp"
#include "Utils/SoldierVariant.hpp"
#include "Utils/json.hpp"
#include <fstream>
namespace openfodder {
inline void ExportTerrainNativeSnapshot(const MissionLayerSequence& scene,
        const nlohmann::json& context = nullptr) {
    const char* dir=std::getenv("OPENFODDER_TERRAIN_NATIVE_OUT");
    static bool captured=false;
    if(!dir || !*dir || captured)return;
    for(size_t order=0;order<scene.layers.size();++order){
        const auto& layer=scene.layers[order];if(layer.operation!=MissionLayerOperation::Terrain)continue;
        const auto& terrain=layer.terrain;
        if(!terrain.base || terrain.base->empty() || terrain.base->size()>1024*1024 || terrain.tiles.size()>1024)
            throw std::invalid_argument("diagnostic terrain bounds");
        const MissionLayerDestination* dest=nullptr;
        for(const auto& item:scene.destinations)if(item.initial.destination==layer.destination)dest=&item;
        if(!dest)throw std::invalid_argument("diagnostic terrain destination");
        bool nonBlack=false;for(auto c:dest->initial.indexed.colors)nonBlack|=(c&0xffffffu)!=0;
        if(!nonBlack)return;
        const auto hash=SoldierSHA256(*terrain.base);const std::string prefix=std::string(dir)+"/";
        std::ofstream bank(prefix+hash+".bin",std::ios::binary);
        bank.write(reinterpret_cast<const char*>(terrain.base->data()),terrain.base->size());
        if(!bank)throw std::runtime_error("diagnostic terrain bank output");
        nlohmann::json tiles=nlohmann::json::array();
        for(const auto& t:terrain.tiles)tiles.push_back({{"id",t.id},{"x",t.x},{"y",t.y},{"start_x",t.startX},{"start_y",t.startY}});
        nlohmann::json result={{"schema",1},{"format",int(terrain.format)},{"layer_order",order},
            {"base_sha256",hash},{"base_bytes",terrain.base->size()},{"base_file",hash+".bin"},
            {"surface_width",dest->initial.indexed.width},{"surface_height",dest->initial.indexed.height},
            {"colors",dest->initial.indexed.colors},{"tiles",tiles},
            {"status","Original retained terrain and effective destination palette; diagnostic only"}};
        if(terrain.sub)result["sub_bytes"]=terrain.sub->size();
        if(!context.is_null())result["context"]=context;
        std::ofstream out(prefix+"terrain-snapshot.json");out<<result.dump(2)<<'\n';
        if(!out)throw std::runtime_error("diagnostic terrain metadata output");
        captured=true;return;
    }
}
}
