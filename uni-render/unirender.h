#pragma once
//======================================================================
//  uni/uni-render/unirender.h -- everything the CPU renderer offers
//----------------------------------------------------------------------
//      #include <uni/unirender.h>
//
//  core + Image + BMP + FAZE + 2D drawing + 3D projection + OBJ models.
//  No window, no GPU, no third-party dependency: it produces files and
//  pixels anywhere (server, CI, unit test, tool).
//
//  PNG is deliberately not included (it pulls in stb, ~350 KB of headers).
//  Include <uni/uni-png.h> when you want it.
//======================================================================

#include "../uni-core/uni_core.h"
#include "uni-graphics/uni_3d.h"
#include "uni-graphics/uni_draw.h"
#include "uni-image/uni_image.h"
#include "uni-model/uni_model.h"
