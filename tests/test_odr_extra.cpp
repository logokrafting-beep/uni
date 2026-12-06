//======================================================================
//  uni/tests/test_odr_extra.cpp -- second TU for the ODR/link test
//======================================================================
#include <uni/uni-sfml.h>
#include <uni/uni.h>
#include <uni/uni-bmp.h>
#include <uni/uni-png.h>
#include <uni/uniimage.h>
#include <uni/unigraphics.h>
#include <uni/unirender.h>

#include <string>

std::string extraDescription() {
    return "extra-tu";
}

uni::Image extraMakeImage() {
    uni::Image image(3, 3, uni::color::black);
    image.set(0, 0, uni::color::red);
    return image;
}

uni::Mesh extraMakeMesh() {
    uni::Mesh mesh;
    mesh.vertices = { { 0.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } };
    mesh.faces = { uni::Face{ { 0, 1, 2 } } };
    mesh.computeFaceNormals();
    return mesh;
}
