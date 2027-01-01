// GPL-3.0-or-later. Sealed, owned mission input at the late conversion boundary.
#pragma once
#include "MissionLayers.hpp"
#include "MissionTemporalData.hpp"

namespace openfodder {
struct MissionFrame {
    MissionLayerSequence orders;
    PresentationTarget classic;
    uint64_t interval = 0;
    std::shared_ptr<const MissionTemporalData> temporal;
    bool temporalAllocationFailed = false;
};
using SealedMissionFrame = std::shared_ptr<const MissionFrame>;
} // namespace openfodder
