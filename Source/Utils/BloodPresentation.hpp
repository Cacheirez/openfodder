// GPL-3.0-or-later. Presentation-only birth selection and HD origin contract; no gameplay RNG.
#pragma once
#include <cstdint>
#include <initializer_list>
namespace openfodder { namespace blood_direction {
enum class Direction : uint8_t { Right=0, Left=1 };
struct Birth {
    uint16_t logicalTick=0, emitterSlot=0, effectSlot=0;
    int16_t nativeX=0, nativeY=0;
};
inline uint64_t mix(uint64_t value) {
    value^=value>>30;value*=UINT64_C(0xbf58476d1ce4e5b9);
    value^=value>>27;value*=UINT64_C(0x94d049bb133111eb);
    return value^(value>>31);
}
// Inputs are logical birth values only: no pointer, render serial, frame,
// camera, density, presentation count, SDL timing or gameplay RNG.
inline Direction choose(const Birth& birth) {
    uint64_t value=UINT64_C(0x424c4f4f44444952);
    for(uint16_t part:{birth.logicalTick,birth.emitterSlot,birth.effectSlot,
                       uint16_t(birth.nativeX),uint16_t(birth.nativeY)})
        value=mix(value^part^UINT64_C(0x9e3779b97f4a7c15));
    return value&1?Direction::Left:Direction::Right;
}
struct Emission {
    bool valid=false;
    Direction direction=Direction::Right;
    Birth birth{};
};
inline Emission create(const Birth& birth) {return {true,choose(birth),birth};}
inline void clear(Emission& emission) {emission={};}
struct Paint {
    int width=16,height=6,offsetX=0,offsetY=0,rootX=3,rootY=6;
};
inline Paint paint(Direction direction) {
    return direction==Direction::Left?Paint{16,6,-10,0,13,6}:Paint{};
}
inline bool valid(const Paint& p,Direction d,unsigned density) {
    if(density!=8 && density!=12)return false;
    if(d!=Direction::Right && d!=Direction::Left)return false;
    const auto expected=paint(d);
    return p.width==16 && p.height==6 && p.offsetX==expected.offsetX && p.offsetY==0 &&
           p.rootX==expected.rootX && p.rootY==6;
}
struct Point {int64_t x,y;};
// origin is the UNCLIPPED native prepared origin, including its current native
// height. XY stay governed by native code, including caller adjustments after
// creation. This contract does not freeze height or follow a live parent.
inline Point root(int16_t originX,int16_t originY,const Paint& p,unsigned density) {
    return {(int64_t(originX)+p.offsetX+p.rootX)*density,
            (int64_t(originY)+p.offsetY+p.rootY)*density};
}
struct Rect {int64_t left,top,right,bottom;};
inline Rect footprint(int16_t originX,int16_t originY,const Paint& p,unsigned density) {
    const int64_t x=(int64_t(originX)+p.offsetX)*density,y=(int64_t(originY)+p.offsetY)*density;
    return {x,y,x+int64_t(p.width)*density,y+int64_t(p.height)*density};
}
// Native provenance is validated before painting; preserve
// use the same backing/view bounds, draw turn, budget and Save/Restore sequence.
inline Rect clip(Rect r,int64_t width,int64_t height) {
    auto bound=[](int64_t value,int64_t limit){return value<0?int64_t(0):value>limit?limit:value;};
    return {bound(r.left,width),bound(r.top,height),bound(r.right,width),bound(r.bottom,height)};
}
}} // namespace openfodder::blood_direction
