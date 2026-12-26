#pragma once
//======================================================================
//  uni/uni-render/uni-color/unicolor.h -- compatibility forwarder
//----------------------------------------------------------------------
//  The color type is part of the core now (uni-core/uni_color.h), because
//  logging, random and the image codecs all need it and none of them
//  should drag in a render backend.
//
//      #include <uni/uni-render/uni-color/unicolor.h>   // still fine
//      #include <uni/uni-core/uni_color.h>              // canonical
//
//  Note: the old global WHITE/RED/BLUE macros are gone on purpose -- they
//  collided with raylib's macros. Use uni::color::white etc.
//======================================================================

#include "../../uni-core/uni_color.h"
