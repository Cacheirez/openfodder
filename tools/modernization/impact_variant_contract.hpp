// GPL-3.0-or-later. Isolated visual choice contract; not connected to the engine.
#pragma once
#include <cstdint>
#include <initializer_list>
namespace openfodder { namespace impact_variant_contract {
enum class Variant : uint8_t { A=0, B=1 };
struct Birth {
    uint16_t logicalTick=0, emitterSlot=0, effectSlot=0;
    int16_t nativeX=0, nativeY=0;
};
inline uint64_t mix(uint64_t value) {
    value^=value>>30;value*=UINT64_C(0xbf58476d1ce4e5b9);
    value^=value>>27;value*=UINT64_C(0x94d049bb133111eb);
    return value^(value>>31);
}
// Called at logical impact onset, after native placement succeeds, including
// when no HD frame is presented. Never use live frame/camera/FPS or global
// presentation serials. Does not advance or seed the gameplay RNG.
inline Variant choose(const Birth& birth) {
    uint64_t value=UINT64_C(0x494d504143545631);
    for(uint16_t part:{birth.logicalTick,birth.emitterSlot,birth.effectSlot,
                       uint16_t(birth.nativeX),uint16_t(birth.nativeY)})
        value=mix(value^part^UINT64_C(0x9e3779b97f4a7c15));
    return value&1?Variant::B:Variant::A;
}
struct Emission { bool valid=false; Variant variant=Variant::A; Birth birth{}; };
inline Emission create(const Birth& birth) { return {true,choose(birth),birth}; }
inline void clear(Emission& emission) { emission={}; }
inline bool consistent(const Emission& emission) {
    return emission.valid && (emission.variant==Variant::A || emission.variant==Variant::B) &&
           emission.variant==choose(emission.birth);
}
}} // namespace openfodder::impact_variant_contract
