// SPDX-License-Identifier: MIT
#pragma once

#include "vendor/pulso/common/include/pm/ui/controls.hpp"

// Match the Foundry HTML workspace while leaving the shared palette available
// to other instruments. The 3D mesh keeps its own materials.
constexpr unsigned foundryNativeColor(unsigned color){
    using namespace pm::ui::theme;
    switch(color){
        case backgroundColor:return 0x121316;
        case surface:return 0x191b1d;
        case well:return 0x0d0e11;
        case raised:return 0x292a2d;
        case edge:return 0x343538;
        case ink:return 0x003731;
        case paper:return 0xe3e2e6;
        case sand:return 0xd8c3ad;
        case teal:return 0x44e2cd;
        case amber:return 0xffc174;
        case muted:return 0xaaa9a2;
        case 0x222a2e:return 0x303335; // Unassigned controller badge.
        default:return color;
    }
}
