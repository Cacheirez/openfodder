// GPL-3.0-or-later. Private bounded census before any individual resolver rejects.
// Diagnostic copy only. Never publish original banks, palette arrays or rasters.
#pragma once
#include "Utils/MissionLayers.hpp"
#include "Utils/SoldierVariant.hpp"
#include "Utils/json.hpp"
#include <fstream>
#include <set>
#include <cstdlib>
namespace openfodder {
inline void ExportSceneNativeCensus(const MissionLayerSequence& scene,
        const std::array<uint32_t,255>& colors) {
    const char* directory=std::getenv("OPENFODDER_NATIVE_SCENE_OUT");
    if(!directory || !*directory)return;
    static std::set<std::string> seen,banks;
    for(const auto& layer:scene.layers){
        if(layer.operation!=MissionLayerOperation::Soldier)continue;
        const auto& p=layer.soldier;const auto& s=p.soldier;const auto& g=s.geometry;
        const auto& r=p.resource;const auto& n=p.nativeAmiga8;
        if(!n.cf1 || !s.valid)continue;
        if(!r.bytes || r.bytes->size()>1024*1024)throw std::length_error("scene census bank limit");
        const auto hash=SoldierSHA256(*r.bytes);
        const std::string identity=hash+":"+std::to_string(int(g.format))+":"+std::to_string(s.type)+":"+
            std::to_string(s.personType)+":"+std::to_string(s.sheet)+":"+std::to_string(s.frame)+":"+
            std::to_string(r.offset)+":"+std::to_string(n.role)+":"+std::to_string(n.ownerType);
        const auto key=SoldierSHA256(std::vector<uint8_t>(identity.begin(),identity.end()));
        if(seen.count(key))continue;
        if(seen.size()>=4096 || banks.size()>=32)throw std::length_error("scene census cardinality limit");
        const std::string prefix=std::string(directory)+"/";
        if(banks.insert(hash).second){
            std::ofstream bank(prefix+hash+".bin",std::ios::binary);
            bank.write(reinterpret_cast<const char*>(r.bytes->data()),r.bytes->size());
            if(!bank)throw std::runtime_error("scene census bank output");
        }
        nlohmann::json row={{"schema",1},{"resource_sha256",hash},{"resource_file",hash+".bin"},
            {"format",int(g.format)},{"segment",s.segment},{"type",s.type},{"person",s.personType},
            {"sheet",s.sheet},{"frame",s.frame},{"animation",s.animation},{"face",s.faceDirection},
            {"offset",r.offset},{"frame_offset",n.frameOffset},{"columns",g.columns},{"rows",g.rows},
            {"mod_x",g.modX},{"mod_y",g.modY},{"palette",g.palette},{"resource_palette",r.palette},
            {"layout_width",r.layout.width},{"layout_height",r.layout.height},{"planes",r.layout.planes},
            {"role",n.role},{"owner_type",n.ownerType},{"owner_person",n.ownerPerson},
            {"colors",colors},{"tick",s.tick},{"height",g.height}};
        std::ofstream out(prefix+key+".json");out<<row.dump(2)<<'\n';
        if(!out)throw std::runtime_error("scene census metadata output");
        seen.insert(key);
    }
}
}
