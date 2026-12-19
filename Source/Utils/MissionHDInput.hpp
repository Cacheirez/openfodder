// GPL-3.0-or-later. Frozen HD context; no live game, sprite, map or SDL handles.
#pragma once
#include "MissionFrame.hpp"
#include "OrderedSoldierArt.hpp"
#include <array>
#include <string>

namespace openfodder {
struct MissionWindowInput {
    float sourceWidth=0,sourceHeight=0;
    bool integerScaling=false,transform=false,fit=false,alternate=false,mouseLocked=false;
    unsigned scene=0;
    uint64_t nativeScene=0;
};
struct MissionArtCommand {
    size_t order=0;
    std::string key;
    OrderedSoldierAsset asset;
};
struct MissionHDInput {
    MissionWindowInput window;

    SealedMissionFrame frame;
    PresentationSurface current;
    PresentationTarget pauseText;
    std::vector<MissionArtCommand> art;
    CD32TerrainFragment terrain;
    std::array<uint32_t,255> paletteReference{};
    unsigned density = 0;
    bool frozenPause = false, paletteTransition = false, hybrid = false;
    bool terrainEnabled = false, terrainMapValid = false, batch = false;
    bool diagnostics = false, traceKeys = false, ordered = false, missing = false;
    bool coverageEnabled=false,bloodDirections=false,impactVariants=false;
    const char* coverageOutcome = nullptr;
    const char* rejection = nullptr; // Static reason; never points into live state.
};
} // namespace openfodder
