// GPL-3.0-or-later. Native allocation-order selection from owned image metadata.
#pragma once
#include <array>
#include <cstdint>
#include <cstddef>
#include <cmath>
#include <limits>
namespace openfodder {
struct MissionVisualAlly {
    uint64_t scene=0,generation=0;
    size_t slot=0;
    double x=0,y=0;
    int16_t height=0,squad=0;
    bool valid=false;
};
struct MissionVisualRoster {
    std::array<MissionVisualAlly,9> allies{};
    std::array<int8_t,4> counts{};
    int16_t selected=-1;
    bool vehicle=false,leaderInVehicle=false;
};
enum class MissionVisualClick { Ground, Select, Join, JoinFull, NoSelection };
struct MissionVisualHit {
    size_t allocation=9;
    MissionVisualClick action=MissionVisualClick::Ground;
};
inline MissionVisualHit ProbeMissionVisualAlly(const MissionVisualRoster& roster,double x,double y) {
    if(roster.selected<0 || roster.selected>=4)return {9,MissionVisualClick::NoSelection};
    for(size_t i=0;i<roster.allies.size();++i){const auto& a=roster.allies[i];
        if(!a.valid)continue;
        // Same inclusive native hotspot and priority as Squad_Member_Click_Check.
        if(x<a.x+4 || x>=a.x+11 || y<a.y-a.height-13 || y>=a.y-a.height+1)continue;
        if(a.squad<0 || a.squad>=4)return {i,MissionVisualClick::NoSelection};
        if(a.squad==roster.selected)return {i,MissionVisualClick::Select};
        return {i,roster.counts[size_t(a.squad)]+roster.counts[size_t(roster.selected)]>8?
            MissionVisualClick::JoinFull:MissionVisualClick::Join};
    }
    return {};
}
// Reproject only a new LEFT selection. Right-button fire stays a ground
// intention. The adapter observes the toggle value; it never consumes it here.
inline bool ReprojectMissionVisualSelection(const MissionVisualRoster& shown,
        const MissionVisualRoster& live,int cameraX,int cameraY,int16_t& mouseX,int16_t& mouseY,
        double shownX=std::numeric_limits<double>::quiet_NaN(),
        double shownY=std::numeric_limits<double>::quiet_NaN()) {
    if(shown.selected!=live.selected || shown.vehicle || live.vehicle ||
       shown.leaderInVehicle!=live.leaderInVehicle)return false;
    if(!std::isfinite(shownX))shownX=int(mouseX)+cameraX-15;
    if(!std::isfinite(shownY))shownY=int(mouseY)+cameraY-3;
    const auto intended=ProbeMissionVisualAlly(shown,shownX,shownY);
    int x=mouseX,y=mouseY;
    if(intended.allocation<shown.allies.size()){
        const auto& a=shown.allies[intended.allocation];const auto& b=live.allies[intended.allocation];
        if(!a.valid || !b.valid || !a.scene || a.scene!=b.scene || a.slot!=b.slot ||
           !a.generation || a.generation!=b.generation || a.squad!=b.squad)return false;
        if(intended.action==MissionVisualClick::NoSelection)return false;
        const double projectedX=std::floor(shownX+b.x-a.x)-cameraX+15;
        const double projectedY=std::floor(shownY+(b.y-b.height)-(a.y-a.height))-cameraY+3;
        if(!std::isfinite(projectedX) || !std::isfinite(projectedY) ||
           projectedX<-32768 || projectedX>32767 || projectedY<-32768 || projectedY>32767)return false;
        x=int(projectedX);y=int(projectedY);
        if(x<-32768 || x>32767 || y<-32768 || y>32767)return false;
    }
    const auto actual=ProbeMissionVisualAlly(live,x+cameraX-15,y+cameraY-3);
    if(actual.allocation!=intended.allocation || actual.action!=intended.action)return false;
    mouseX=int16_t(x);mouseY=int16_t(y);return true;
}
} // namespace openfodder
