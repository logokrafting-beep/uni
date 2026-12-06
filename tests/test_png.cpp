//======================================================================
//  uni/tests/test_png.cpp -- PNG/JPEG/TGA add-on tests
//  Build this one with uni-render/uni-image/uni_stb_impl.cpp (that file
//  carries the stb implementation; see the build script / CMakeLists).
//======================================================================
#include <uni/uni-png.h>

#include <cstdio>
#include <string>

#include "test_util.h"

namespace {

const char* kPng = "test_out_image.png";
const char* kPngPlain = "test_out_plain.png";
const char* kJpg = "test_out_image.jpg";
const char* kTga = "test_out_image.tga";
const char* kBmp = "test_out_image_stb.bmp";

void testPngRoundTrip() {
    uni::Image source(16, 9, uni::RenderMode::RGBA);
    for (int y = 0; y < source.height(); ++y) {
        for (int x = 0; x < source.width(); ++x) {
            source.set(x, y, uni::Color{ static_cast<std::uint8_t>(x * 16),
                                         static_cast<std::uint8_t>(y * 28),
                                         static_cast<std::uint8_t>((x * y) % 256),
                                         static_cast<std::uint8_t>(255 - x * 8) });
        }
    }

    // Image::save() dispatches to the PNG codec registered by this header.
    CHECK(source.save(kPng));

    auto loaded = uni::Image::load(kPng);
    CHECK(loaded.has_value());
    if (loaded) {
        CHECK_EQ(loaded->width(), 16);
        CHECK_EQ(loaded->height(), 9);
        CHECK(loaded->mode() == uni::RenderMode::RGBA);

        bool identical = true;
        for (int y = 0; y < source.height() && identical; ++y) {
            for (int x = 0; x < source.width(); ++x) {
                if (loaded->at(x, y) != source.at(x, y)) {
                    identical = false;
                    break;
                }
            }
        }
        CHECK(identical);
    }

    // Direct codec call, bypassing Image::save.
    CHECK(uni::png::write(source, kPngPlain));
    CHECK(std::remove(kPngPlain) == 0);
    std::remove(kPng);
}

void testGrayPng() {
    uni::Image source(5, 5, uni::RenderMode::GRAYSCALE);
    source.set(0, 0, uni::Color{ 200, 200, 200, 255 });

    CHECK(uni::png::write(source, kPngPlain));
    auto loaded = uni::Image::load(kPngPlain);
    CHECK(loaded.has_value());
    if (loaded) {
        CHECK(loaded->mode() == uni::RenderMode::GRAYSCALE);
        CHECK_EQ(loaded->at(0, 0).r, 200);
    }
    std::remove(kPngPlain);
}

void testJpgAndTga() {
    uni::Image source(8, 8, uni::color::orange);

    CHECK(uni::png::writeJpg(source, kJpg, 90));
    auto jpg = uni::Image::load(kJpg);
    CHECK(jpg.has_value());
    if (jpg) {
        CHECK_EQ(jpg->width(), 8);
        CHECK_EQ(jpg->height(), 8);
    }
    std::remove(kJpg);

    CHECK(uni::png::writeTga(source, kTga));
    auto tga = uni::Image::load(kTga);
    CHECK(tga.has_value());
    if (tga) {
        CHECK_EQ(tga->width(), 8);
        CHECK(tga->at(0, 0) == uni::color::orange);
    }
    std::remove(kTga);
}

void testCrossCodecRead() {
    // stb can read the BMP files produced by the built-in codec.
    uni::Image source(6, 4, uni::color::teal);
    source.set(0, 0, uni::color::red);
    CHECK(source.saveBmp(kBmp));

    auto loaded = uni::Image::load(kBmp);
    CHECK(loaded.has_value());
    if (loaded) {
        CHECK_EQ(loaded->width(), 6);
        CHECK_EQ(loaded->at(0, 0), uni::color::red);
    }
    std::remove(kBmp);

    // And it fails cleanly on garbage.
    CHECK(!uni::png::read("no_such_directory/file.png", source));

    bool threw = false;
    try {
        uni::png::write(uni::Image{}, "test_out_empty.png");
    } catch (...) {
        threw = true;
    }
    CHECK(!threw);  // failures are reported, not thrown
}

} // namespace

int main() {
    testPngRoundTrip();
    testGrayPng();
    testJpgAndTga();
    testCrossCodecRead();
    return unit::summary("png");
}
