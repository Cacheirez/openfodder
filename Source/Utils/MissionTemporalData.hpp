// GPL-3.0-or-later. Producer-owned values before clipping; no world/SDL pointers.
#pragma once
#include "MissionLayers.hpp"
#include <array>
#include <mutex>
namespace openfodder {
inline bool MissionVisualPresentationEnabled() {
    const auto* p=std::getenv("OPENFODDER_SCR60_VISUAL");
    return p && std::strcmp(p,"1")==0;
}
inline bool MissionTemporalRetentionEnabled() {
    const auto* p=std::getenv("OPENFODDER_SCR60_RETAIN");
    return (p && std::strcmp(p,"1")==0) || MissionVisualPresentationEnabled();
}
struct MissionTemporalStamp {
    uint64_t scene=0,logic=0,producer=0,captureNs=0;
    int32_t cameraX=0,cameraY=0;
    int16_t nativeLogic=0,nativeInterrupt=0,mapX=0,mapY=0;
    int16_t viewWidth=0,viewHeight=0;
};
struct MissionTemporalSprite {
    size_t beforeLayer=0;
    PresentationDestinationId destination;
    PreparedSpriteDraw prepared;
    bool nativeVisible=false;
};
struct TemporalCaptureLease {};
// Three simultaneous capture identities, including frames still in consumption.
// No wait for a consumer, no growing queue and no reference to a game object.
inline std::shared_ptr<const TemporalCaptureLease> TryTemporalCaptureLease() {
    static std::mutex mutex;
    static std::array<std::weak_ptr<const TemporalCaptureLease>,3> slots;
    std::lock_guard<std::mutex> lock(mutex);
    for(auto& slot:slots)if(slot.expired()) {
        auto lease=std::make_shared<const TemporalCaptureLease>();slot=lease;return lease;
    }
    return {};
}
struct MissionTemporalData {
    std::shared_ptr<const TemporalCaptureLease> lease;
    MissionTemporalStamp stamp;
    uint64_t interval=0;
    std::shared_ptr<const std::vector<uint8_t>> map;
    size_t mapWidth=0,mapHeight=0;
    int64_t mapOffset=0;
    int rows=0,columns=0;
    uint16_t rowOffset=0,columnOffset=0;
    std::vector<MissionTemporalSprite> sprites;
    bool hasTerrain=false;
    const char* unavailable=nullptr; // Static capture reason, never live state.
};
} // namespace openfodder
