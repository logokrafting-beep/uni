#pragma once
//======================================================================
//  uni/uni-render/uni-color/unicolor-bmp.h -- compatibility forwarder
//----------------------------------------------------------------------
//  The BMP branch's color header is now just the shared core color type:
//  one Color struct (8-bit channels) instead of two incompatible ones
//  (uint8 and int variants), and no global color macros.
//
//      #include <uni/uni-render/uni-color/unicolor-bmp.h>   // still fine
//      #include <uni/uni-core/uni_color.h>                  // canonical
//======================================================================

#include "../../uni-core/uni_color.h"
