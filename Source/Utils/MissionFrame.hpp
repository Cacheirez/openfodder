// GPL-3.0-or-later. Sealed, owned mission input at the late conversion boundary.
#pragma once
#include "MissionLayers.hpp"

namespace openfodder {
struct MissionFrame {
    MissionLayerSequence orders;
    PresentationTarget classic;
    uint64_t interval = 0;
};
using SealedMissionFrame = std::shared_ptr<const MissionFrame>;
} // namespace openfodder
