// GPL-3.0-or-later. Frozen HD context; no live game, sprite, map or SDL handles.
#pragma once
#include "MissionFrame.hpp"
#include "PaletteTransfer.hpp"
#include <string>

namespace openfodder {
class OrderedSoldierRegistry;
struct MissionWindowInput {
    float sourceWidth=0,sourceHeight=0;
    bool integerScaling=false,transform=false,fit=false,alternate=false,mouseLocked=false;
    unsigned scene=0;
};
struct MissionHDInput {
    MissionWindowInput window;

    SealedMissionFrame frame;
    PresentationSurface current;
    PresentationTarget pauseText;
    std::shared_ptr<const OrderedSoldierRegistry> registry;
    MissionPaletteArt paletteArt;
    std::array<uint32_t,255> paletteReference{};
    unsigned density = 0;
    bool frozenPause = false, paletteTransition = false, hybrid = false;
    bool terrainEnabled = false, terrainMapValid = false, batch = false;
    bool diagnostics = false, traceKeys = false, ordered = false;
    const char* rejection = nullptr; // Static reason; never points into live state.
};
} // namespace openfodder
