// GPL-3.0-or-later. Finite CF1 blood artwork; native emission and timing stay untouched.
#pragma once
#include "NativePlayerCatalog.hpp"
namespace openfodder {
class NativeBloodCatalog {
    struct Pose {std::set<std::string> signatures;std::string asset;};
    std::map<std::tuple<int,int,int>,Pose> poses;
    unsigned density;
    bool directional=false;
    static int integer(const nlohmann::json& row,const char* key,int limit) {
        const auto& v=row.at(key);
        if(!v.is_number_integer() || v.get<int64_t>()<0 || v.get<uint64_t>()>unsigned(limit))
            throw std::invalid_argument("blood catalog integer");
        return v.get<int>();
    }
public:
    NativeBloodCatalog(const nlohmann::json& input,const std::map<std::string,OrderedSoldierAsset>& art,unsigned selected):density(selected) {
        const int schema=integer(input,"schema",2);
        if((density!=8 && density!=12) || (schema!=1 && schema!=2) || integer(input,"density",12)!=int(density))
            throw std::invalid_argument("blood catalog schema/density");
        directional=schema==2;
        const auto& entries=input.at("poses");
        if(!entries.is_array() || entries.size()!=(directional?16u:8u))throw std::invalid_argument("blood catalog completeness");
        for(const auto& entry:entries){
            const int fmt=integer(entry,"format",1),frame=integer(entry,"frame",3);
            const int direction=directional?integer(entry,"direction",1):0;
            if(integer(entry,"type",23)!=23 || integer(entry,"sheet",150)!=150)
                throw std::invalid_argument("blood catalog slot");
            Pose pose;const auto& signatures=entry.at("native_signatures");
            if(!signatures.is_array() || signatures.empty() || signatures.size()>32)
                throw std::invalid_argument("blood catalog signatures");
            for(const auto& item:signatures){const auto sha=item.get<std::string>();
                if(sha.size()!=64 || sha.find_first_not_of("0123456789abcdef")!=std::string::npos || !pose.signatures.insert(sha).second)
                    throw std::invalid_argument("blood catalog signature");
            }
            const auto& ids=entry.at("assets");
            if(!ids.is_object() || ids.size()!=1)throw std::invalid_argument("blood catalog assets");
            pose.asset=ids.at(std::to_string(density)).get<std::string>();const auto found=art.find(pose.asset);
            if(found==art.end() || found->second.decision!=SoldierArtDecision::Replace || !found->second.pixels ||
               found->second.width!=16 || found->second.height!=6 || found->second.density!=density || found->second.groundShadow.pixels)
                throw std::invalid_argument("blood catalog asset geometry/shadow");
            if(!poses.emplace(std::make_tuple(fmt,frame,direction),std::move(pose)).second)
                throw std::invalid_argument("blood catalog duplicate");
        }
    }
    OrderedSoldierAsset resolve(const PreparedSpriteDraw& p,unsigned requested,size_t targetWidth,size_t targetSize,
                               const std::map<std::string,OrderedSoldierAsset>& art,const NativePlayerCatalog& native,
                               bool directionalPaint=CF1BloodDirectionsEnabled()) const {
        if(requested!=density)throw std::invalid_argument("blood catalog requested density");
        // This performs full provenance, bounds, prepared draw and retained bank SHA
        // validation, including a cropped draw. Unknown native resources never pass.
        const auto verified=native.resolve(p,requested,targetWidth,targetSize,art);
        if(verified.decision!=SoldierArtDecision::KeepClassic)throw std::invalid_argument("blood catalog native decision");
        const auto& s=p.soldier;const auto& g=s.geometry;const auto& n=p.nativeAmiga8;
        const bool pc=g.format==SpriteDrawFormat::PC;
        if(s.type!=23 || s.sheet!=0x96 || s.frame<0 || s.frame>3 || s.segment!=1 || n.role!=0 ||
           g.columns!=(pc?16:2) || g.rows!=6 || g.modX || g.modY || g.palette!=(pc?176:0) ||
           n.frameOffset!=size_t((pc?9088:2272)+s.frame*(pc?8:2)))
            throw std::invalid_argument("blood catalog native slot");
        const bool enabled=directionalPaint;
        int direction=0;
        if(enabled){
            if(!directional || !s.blood.valid || s.blood.birth.effectSlot!=s.slot ||
               (s.blood.direction!=blood_direction::Direction::Right && s.blood.direction!=blood_direction::Direction::Left) ||
               blood_direction::choose(s.blood.birth)!=s.blood.direction)
                throw std::invalid_argument("blood direction birth contract");
            direction=int(s.blood.direction);
        }
        const auto& pose=poses.at({int(g.format),s.frame,direction});
        if(!pose.signatures.count(CF1NativePoseSignature(p)))throw std::invalid_argument("blood catalog unverified raster");
        // No owner attachment, shadow, animation reselection or height exclusion.
        auto out=art.at(pose.asset);
        if(enabled){out.directionalBlood=true;out.bloodDirection=s.blood.direction;}
        return out;
    }
};
} // namespace openfodder
