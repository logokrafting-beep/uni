//======================================================================
//  uni/tests/test_odr_main.cpp -- one of two TUs including the same headers
//----------------------------------------------------------------------
//  Every header of the library is included here and in test_odr_extra.cpp.
//  Linking both objects proves that nothing has external non-inline
//  definitions (the original uni-bpm/unilog.h and unigraphics.h broke
//  exactly that rule).
//======================================================================
#include <uni/uni-sfml.h>
#include <uni/uni.h>
#include <uni/uni-bmp.h>
#include <uni/uni-png.h>
#include <uni/uniimage.h>
#include <uni/unigraphics.h>
#include <uni/unirender.h>

#include <cstdio>
#include <string>

#include "test_util.h"

// Defined in test_odr_extra.cpp
std::string extraDescription();
uni::Image extraMakeImage();
uni::Mesh extraMakeMesh();

int main() {
    const std::string description = extraDescription();
    CHECK(description == "extra-tu");

    uni::Image image = extraMakeImage();
    CHECK_EQ(image.width(), 3);
    CHECK(image.at(0, 0) == uni::color::red);

    uni::Mesh mesh = extraMakeMesh();
    CHECK_EQ(mesh.faces.size(), 1u);

    // Use the same inline facilities from this TU as well.
    uni::Image own(2, 2, uni::color::blue);
    CHECK(own.save("test_odr.bmp"));
    auto loaded = uni::Image::load("test_odr.bmp");
    CHECK(loaded.has_value());
    std::remove("test_odr.bmp");

    CHECK_EQ(uni::version, 10000);
    return unit::summary("odr");
}
