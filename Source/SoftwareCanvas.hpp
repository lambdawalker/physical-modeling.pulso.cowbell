// SPDX-License-Identifier: MIT
#pragma once
#include "vendor/pulso/common/include/pm/ui/portable_canvas.inc"
#ifdef PULSO_BROWSER_UI
using SoftwareCanvas = PulsoSoftwareCanvas<true>;
#else
#include "NativeColors.hpp"
using SoftwareCanvas = PulsoSoftwareCanvas<true,foundryNativeColor>;
#endif
