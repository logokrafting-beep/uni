//======================================================================
//  uni/examples/png_demo.cpp -- the stb add-on (PNG/JPEG/TGA)
//----------------------------------------------------------------------
//  This file also carries the stb implementation, so it can be built as a
//  single translation unit:
//
//      cl /std:c++17 /EHsc /I.. png_demo.cpp
//
//  In a bigger project put UNI_PNG_IMPLEMENTATION in exactly one .cpp (or
//  compile uni-render/uni-image/uni_stb_impl.cpp).
//======================================================================
#define UNI_PNG_IMPLEMENTATION
#include <uni/unigraphics.h>
#include <uni/uni-png.h>

#include <cstdio>
#include <filesystem>
#include <vector>

namespace {

uni::Image makeLogo(int size) {
    uni::Image image(size, size, uni::color::transparent);

    const uni::Vec2f center{ static_cast<float>(size) * 0.5f, static_cast<float>(size) * 0.5f };
    const float outer = static_cast<float>(size) * 0.45f;

    // A simple ring + dot composition, alpha blended.
    uni::draw::circleFilled(image, center, outer, uni::color::navy.withAlpha(0.9f));
    uni::draw::circleFilled(image, center, outer * 0.72f, uni::color::skyBlue.withAlpha(0.9f));
    uni::draw::circleOutline(image, center, outer, uni::color::white);
    uni::draw::circleFilled(image, center, outer * 0.28f, uni::color::gold);
    uni::draw::line(image, { center.x - outer * 0.6f, center.y }, { center.x + outer * 0.6f, center.y },
                    uni::color::white.withAlpha(0.6f));
    return image;
}

} // namespace

int main() {
    uni::initLocale();
    std::filesystem::create_directories("demo_output");

    // Explicit hook installation is optional (this TU defines the stb
    // implementation, so the header installed it automatically), but it makes
    // the intent obvious and is idempotent.
    uni::png::install();

    const uni::Image logo = makeLogo(256);

    if (!logo.save("demo_output/png_demo.png")) return 1;
    if (!uni::png::writeJpg(logo, "demo_output/png_demo.jpg", 92)) return 2;
    if (!uni::png::writeTga(logo, "demo_output/png_demo.tga")) return 3;

    const auto png = uni::Image::load("demo_output/png_demo.png");
    const auto jpg = uni::Image::load("demo_output/png_demo.jpg");
    if (!png || !jpg) return 4;

    uni::log(uni::LOG_INFO, "png reload : ", png->width(), "x", png->height(), " mode ", static_cast<int>(png->mode()));
    uni::log(uni::LOG_INFO, "jpg reload : ", jpg->width(), "x", jpg->height(), " mode ", static_cast<int>(jpg->mode()));
    uni::log(uni::LOG_INFO, "files      : demo_output/png_demo.{png,jpg,tga}");
    return 0;
}
