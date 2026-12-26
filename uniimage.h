#pragma once
//======================================================================
//  uni/uniimage.h -- images and codecs only
//======================================================================
//      #include <uni/uniimage.h>
//
//      uni::Image image(256, 256, uni::color::white);
//      image.save("out.bmp");     // built in
//      image.save("out.faze");    // built in (the library's own format)
//      auto loaded = uni::Image::load("out.bmp");
//
//  For PNG/JPEG/TGA include <uni/uni-png.h> instead.
//======================================================================

#include "uni-render/uniimage.h"
