#pragma once
//======================================================================
//  uni/unigraphics.h -- images and 2D/3D drawing
//======================================================================
//      #include <uni/unigraphics.h>
//
//      uni::Image canvas(1280, 720, uni::color::black);
//      uni::draw::circleFilled(canvas, { 640.0f, 360.0f }, 120.0f, uni::color::orange);
//      uni::draw::mesh(canvas, uni::Mesh::cube(1.0f), camera, transform);
//      canvas.save("frame.bmp");
//
//  The old include name was the same; the header is now at the root of the
//  library and only needs the parent folder of uni/ on the include path.
//======================================================================

#include "uni-render/unigraphics.h"
