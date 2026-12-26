#pragma once
//======================================================================
//  uni/uni-png.h -- PNG/JPEG/TGA add-on (stb)
//======================================================================
//      #include <uni/uni-png.h>            // in exactly one .cpp:
//      #define UNI_PNG_IMPLEMENTATION
//
//  or add uni/uni-render/uni-image/uni_stb_impl.cpp to the project and
//  include this header normally everywhere.
//
//      #include <uni/uni-png.h>
//      uni::png::install();                       // once (also automatic)
//      image.save("out.png");                     // via Image::save
//      uni::png::write(image, "out.png");         // direct
//      auto loaded = uni::Image::load("out.png"); // decode anything stb knows
//
//  stb headers live in uni/third_party/stb/ and stay untouched.
//======================================================================

#include "uni-render/uni-image/uni_png.h"
