#pragma once
//======================================================================
//  uni/uni-core/uni_faze.h -- compatibility forwarder
//----------------------------------------------------------------------
//  The Faze codec works on uni::Image, so it lives next to the other
//  image codecs in uni-render/uni-image/uni_faze.h. This file only keeps
//  the old include path working:
//
//      #include <uni/uni-core/uni_faze.h>   // still fine
//      #include <uni/uni-render/uni-image/uni_faze.h>   // canonical
//======================================================================

#include "../uni-render/uni-image/uni_faze.h"
