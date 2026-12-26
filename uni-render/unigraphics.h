#pragma once
//======================================================================
//  uni/uni-render/unigraphics.h -- images + 2D/3D drawing
//----------------------------------------------------------------------
//  The "graphics" part of the render branch without the OBJ model loader:
//  core + Image (BMP/FAZE codecs built in) + raster primitives + the
//  mesh projection pipeline used by both the CPU and SFML backends.
//======================================================================

#include "../uni-core/uni_core.h"
#include "uni-graphics/uni_3d.h"
#include "uni-graphics/uni_draw.h"
#include "uni-image/uni_image.h"
