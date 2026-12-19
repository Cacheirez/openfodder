// GPL-3.0-or-later. Input metadata of a confirmed image; no frame/capture lease.
#pragma once
#include "ScreenTransform.hpp"
#include "MissionVisualSelection.hpp"
#include <cstdint>
#include <limits>
#include <memory>
namespace openfodder {
struct MissionVisualInput {
    ScreenTransform screen;
    uint64_t epoch=0,publication=0,scene=0,expiresNs=0;
    unsigned inputScene=0;
    bool classic=false,visual=false;
    MissionVisualRoster roster;
    // The logical integer camera and drawn map origin belong to the endpoint
    // actually painted. They are distinct in the native scrolling pipeline.
    int32_t cameraX=0,cameraY=0,mapX=0,mapY=0;
    double visualMapX=0,visualMapY=0;
    bool current(uint64_t expectedEpoch,unsigned expectedScene) const {
        return epoch && publication && epoch==expectedEpoch && inputScene==expectedScene;
    }
    bool worldMouse(ScreenPoint canvas,int32_t currentCameraX,int32_t currentCameraY,
                    int16_t& x,int16_t& y) const {
        if(!visual || !screen.valid || !std::isfinite(canvas.x) || !std::isfinite(canvas.y) ||
           !std::isfinite(visualMapX) || !std::isfinite(visualMapY))return false;
        const double mx=std::floor(canvas.x+cameraX+(visualMapX-mapX))-32-currentCameraX;
        const double my=std::floor(canvas.y+cameraY+(visualMapY-mapY))+4-currentCameraY;
        // Native mouse domain is checked by the adapter; never clamp a world click.
        if(mx<std::numeric_limits<int16_t>::min() || mx>std::numeric_limits<int16_t>::max() ||
           my<std::numeric_limits<int16_t>::min() || my>std::numeric_limits<int16_t>::max())return false;
        x=int16_t(mx);y=int16_t(my);return true;
    }
};
// A new physical observation, separate from the immutable original click.
// Sampling never grants admission to a rejected/down event.
struct MissionVisualPointerSample {
    std::shared_ptr<const MissionVisualInput> input;
    ScreenPoint window;
    uint64_t sampledNs=0;
    bool rightOnly=false;
};
inline bool MissionVisualRightHoldCurrent(const MissionVisualPointerSample& sample,
        const std::shared_ptr<const MissionVisualInput>& admitted,
        const std::shared_ptr<const MissionVisualInput>& event,
        uint64_t scene,uint64_t now) {
    const auto& input=sample.input;
    return admitted && event==admitted && sample.rightOnly && input && input->visual &&
        admitted->inputScene==1 && admitted->scene==scene && input->scene==scene &&
        input->current(admitted->epoch,1) && input->publication>=admitted->publication &&
        sample.sampledNs && sample.sampledNs<=now && now<=input->expiresNs &&
        std::isfinite(sample.window.x) && std::isfinite(sample.window.y) &&
        input->screen.valid && sample.window.x>=0 && sample.window.y>=0 &&
        sample.window.x<input->screen.windowW && sample.window.y<input->screen.windowH;
}
} // namespace openfodder
