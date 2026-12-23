// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "../../../Source/Utils/NativePlay.hpp"
// Accepted pilot framing: 48 HUD + 32 reserved + 320 world; the native
// interactive world [48,320) occupies [112,384). Extra terrain is observation
// only: never clamp it onto a different native intention or extend selection.
inline bool Viewport16_9Map(double px,double py,int ww,int wh,int pw,int ph,bool ui,double& x,double& y){
    if(!openfodder::NativePlayMap(px,py,ww,wh,pw,ph,400,225,x,y))return false;
    // Fractional DPI can put an exact region boundary one floating-point ULP
    // on the other side. Normalise numerical noise, not physical coordinates.
    const double integer=std::round(x);
    if(std::abs(x-integer)<1e-10)x=integer;
    if(ui){x-=40;return x>=0 && x<320;}
    if(x<48)return true;
    if(x<112 || x>=384)return false;
    x-=64;return true;
}
inline double Viewport16_9DisplayX(double x,bool ui){return x+(ui?40:x>=48?64:0);}
