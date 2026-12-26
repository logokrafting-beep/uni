#pragma once
//======================================================================
//  uni/uni-core/uni_core.h -- aggregate header for the core
//----------------------------------------------------------------------
//  Everything here is dependency free (standard library only) and works
//  in any translation unit, including DLL boundaries and unit tests.
//
//      uni_meta.h      version, C++ level, feature switches
//      uni_vec.h       Vec2/Vec3/Vec4<T>, Rect
//      uni_color.h     Color, palette, compositing
//      uni_math.h      constants, clamp/lerp/angles
//      uni_log.h       logging with severity levels
//      uni_random.h    RNG helpers
//      uni_locale.h    UTF-8, alphabets, console encoding
//      uni_manifest.h  asset manifest parser (shared by the backends)
//======================================================================

#include "uni_meta.h"
#include "uni_vec.h"
#include "uni_color.h"
#include "uni_math.h"
#include "uni_log.h"
#include "uni_random.h"
#include "uni_locale.h"
#include "uni_manifest.h"
