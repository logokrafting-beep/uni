#pragma once
//======================================================================
//  uni/uni.h -- the core umbrella
//======================================================================
//  This is the entry point of the library:
//
//      #include <uni/uni.h>              // core only
//      #include <uni/unigraphics.h>      // + images and drawing
//      #include <uni/unirender.h>      // + 3D projection and OBJ models
//      #include <uni/uni-png.h>          // + PNG/JPEG/TGA (needs stb)
//      #include <uni/uni-sfml.h>         // + SFML 3 window backend
//      #include <uni/uni-raylib.h>       // + raylib assets/animation/UI
//
//  How to wire it into a project: add the *parent* folder of `uni/` to the
//  include path (so `uni/uni.h` resolves) and compile with C++17. That is
//  everything -- except PNG, which needs one translation unit, see
//  uni-render/uni-image/uni_stb_impl.cpp.
//
//  Contents of the core (all standard library only):
//      uni_meta.h      version, C++ level, feature switches
//      uni_vec.h       Vec2/Vec3/Vec4<T> + Rect
//      uni_color.h     Color, palette, compositing
//      uni_math.h      constants, clamp/lerp/angles
//      uni_log.h       logging with severity levels
//      uni_random.h    RNG helpers
//      uni_locale.h    UTF-8, alphabets, console encoding
//      uni_manifest.h  asset manifest parser used by both backends
//======================================================================

#include "uni-core/uni_core.h"
