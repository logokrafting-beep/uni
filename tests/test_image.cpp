//======================================================================
//  uni/tests/test_image.cpp -- Image, BMP, FAZE tests
//======================================================================
#include <uni/unirender.h>

#include <cstdio>
#include <fstream>
#include <stdexcept>
#include <string>

#include "test_util.h"

namespace {

const char* kBmpColor = "test_out_color.bmp";
const char* kBmpGray = "test_out_gray.bmp";
const char* kFaze = "test_out_image.faze";
const char* kFazeLegacy = "test_out_legacy.faze";

void testBasics() {
    uni::Image image(8, 6);
    CHECK_EQ(image.width(), 8);
    CHECK_EQ(image.height(), 6);
    CHECK(!image.empty());
    CHECK(image.valid());
    CHECK_EQ(image.channels(), std::uint8_t(4));
    CHECK(image.inBounds(0, 0));
    CHECK(image.inBounds(7, 5));
    CHECK(!image.inBounds(8, 0));
    CHECK(!image.inBounds(-1, 0));

    image.set(2, 3, uni::color::red);
    CHECK(image.at(2, 3) == uni::color::red);

    // Regression: the old set(x, y, color) wrote out of bounds.
    image.set(100, 100, uni::color::red);
    image.set(-5, -5, uni::color::red);
    CHECK(image.at(7, 5) == (uni::Color{ 0, 0, 0, 0 }));

    CHECK(!image.getPixel(uni::Vec2i{ 100, 100 }).has_value());
    CHECK(image.getPixel(uni::Vec2i{ 2, 3 }).has_value());
    CHECK(image.at(100, 100) == (uni::Color{ 0, 0, 0, 0 }));
    CHECK_EQ(image.getColor(2, 3), uni::color::red);

    image.fill(uni::color::blue);
    CHECK(image.at(0, 0) == uni::color::blue);
    image.clear();
    CHECK(image.at(0, 0) == (uni::Color{ 0, 0, 0, 0 }));
}

void testAlphaAndModes() {
    uni::Image rgba(2, 2, uni::color::black);
    rgba.set(0, 0, uni::Color{ 255, 255, 255, 128 });
    const uni::Color blended = rgba.at(0, 0);
    CHECK(blended.r > 120 && blended.r < 135);
    CHECK_EQ(blended.a, 255);

    rgba.set(1, 0, uni::Color{ 10, 20, 30, 0 });
    CHECK(rgba.at(1, 0) == uni::color::black);  // fully transparent is a no-op

    uni::Image rgb(2, 2, uni::RenderMode::RGB);
    rgb.set(0, 0, uni::Color{ 1, 2, 3, 40 });
    CHECK_EQ(rgb.at(0, 0).a, 255);
    CHECK_EQ(rgb.channels(), std::uint8_t(3));

    uni::Image gray(2, 2, uni::RenderMode::GRAYSCALE);
    gray.set(0, 0, uni::color::red);
    CHECK_EQ(gray.at(0, 0).r, gray.at(0, 0).g);
    CHECK_EQ(gray.at(0, 0).g, gray.at(0, 0).b);
    CHECK_EQ(gray.at(0, 0).r, 76);

    uni::Image converted(2, 2, uni::color::red);
    converted.setMode(uni::RenderMode::GRAYSCALE);
    CHECK(converted.mode() == uni::RenderMode::GRAYSCALE);
    CHECK_EQ(converted.at(0, 0).g, 76);
    converted.setMode(uni::RenderMode::RGB);
    CHECK_EQ(converted.at(0, 0).a, 255);
    CHECK_EQ(converted.channels(), std::uint8_t(3));
}

void testFillRect() {
    uni::Image image(4, 4);
    image.fillRect(-2, -2, 4, 4, uni::color::red);
    CHECK(image.at(0, 0) == uni::color::red);
    CHECK(image.at(1, 1) == uni::color::red);
    CHECK(image.at(2, 2) == (uni::Color{ 0, 0, 0, 0 }));
    image.fillRect(3, 3, 10, 10, uni::color::green);
    CHECK(image.at(3, 3) == uni::color::green);
    CHECK(image.at(3, 2) == (uni::Color{ 0, 0, 0, 0 }));
}

void testFlipAndSample() {
    uni::Image image(2, 2);
    image.set(0, 0, uni::color::red);
    image.set(1, 1, uni::color::blue);
    image.flipVertical();
    CHECK(image.at(0, 1) == uni::color::red);
    CHECK(image.at(1, 0) == uni::color::blue);

    uni::Image gradient(2, 1);
    gradient.set(0, 0, uni::color::black);
    gradient.set(1, 0, uni::color::white);
    const uni::Color left = gradient.sampleBilinear(uni::Vec2f{ 0.0f, 0.5f });
    const uni::Color right = gradient.sampleBilinear(uni::Vec2f{ 2.0f, 0.5f });
    CHECK_EQ(left.r, 0);
    CHECK_EQ(right.r, 255);
}

void testBmpRoundTrip() {
    uni::Image source(5, 3, uni::color::black);
    source.set(0, 0, uni::color::red);
    source.set(4, 2, uni::color::green);
    source.set(2, 1, uni::Color{ 10, 20, 30, 255 });
    source.set(3, 0, uni::Color{ 1, 2, 3, 128 });  // alpha is dropped by 24-bit BMP

    CHECK(source.save(kBmpColor));
    auto loaded = uni::Image::load(kBmpColor);
    CHECK(loaded.has_value());
    if (loaded) {
        CHECK_EQ(loaded->width(), 5);
        CHECK_EQ(loaded->height(), 3);
        CHECK(loaded->at(0, 0) == uni::color::red);
        CHECK(loaded->at(4, 2) == uni::color::green);
        CHECK_EQ(loaded->at(2, 1).r, 10);
        CHECK_EQ(loaded->at(2, 1).g, 20);
        CHECK_EQ(loaded->at(2, 1).b, 30);
        CHECK_EQ(loaded->at(3, 0).a, 255);
    }
    std::remove(kBmpColor);
}

void testGrayBmp() {
    uni::Image source(3, 3, uni::RenderMode::GRAYSCALE);
    source.set(0, 0, uni::Color{ 10, 10, 10, 255 });
    source.set(2, 2, uni::Color{ 200, 200, 200, 255 });

    CHECK(source.save(kBmpGray));
    auto loaded = uni::Image::load(kBmpGray);
    CHECK(loaded.has_value());
    if (loaded) {
        CHECK(loaded->mode() == uni::RenderMode::GRAYSCALE);
        CHECK_EQ(loaded->at(0, 0).r, 10);
        CHECK_EQ(loaded->at(2, 2).r, 200);
        CHECK_EQ(loaded->at(1, 1).r, 0);
    }
    std::remove(kBmpGray);
}

void testFazeRoundTrip() {
    uni::Image source(9, 5, uni::RenderMode::RGBA);
    for (int y = 0; y < source.height(); ++y) {
        for (int x = 0; x < source.width(); ++x) {
            source.set(x, y, uni::Color{ static_cast<std::uint8_t>(x * 20),
                                         static_cast<std::uint8_t>(y * 40),
                                         static_cast<std::uint8_t>((x + y) * 7),
                                         static_cast<std::uint8_t>(128 + x) });
        }
    }
    // A run of identical pixels, so the [N] path is exercised.
    source.fillRect(6, 0, 3, 5, uni::Color{ 7, 8, 9, 200 });

    CHECK(source.save(kFaze));
    auto loaded = uni::Image::load(kFaze);
    CHECK(loaded.has_value());
    if (loaded) {
        CHECK(loaded->mode() == uni::RenderMode::RGBA);
        bool identical = loaded->width() == source.width() && loaded->height() == source.height();
        for (int y = 0; identical && y < source.height(); ++y) {
            for (int x = 0; x < source.width(); ++x) {
                if (loaded->at(x, y) != source.at(x, y)) {
                    identical = false;
                    break;
                }
            }
        }
        CHECK(identical);
    }
    std::remove(kFaze);
}

void testFazeLegacyFile() {
    // Old writer format: no magic, no channel letters on the first pixel,
    // rows terminated by '|'. Must still decode correctly.
    {
        std::ofstream file(kFazeLegacy, std::ios::binary);
        file << "2:2;255/0/0;0/255/0;|0/0/255;255/255/255;|";
    }
    auto loaded = uni::Image::load(kFazeLegacy);
    CHECK(loaded.has_value());
    if (loaded) {
        CHECK(loaded->at(0, 0) == uni::color::red);
        CHECK(loaded->at(1, 0) == uni::color::green);
        CHECK(loaded->at(0, 1) == uni::color::blue);
        CHECK(loaded->at(1, 1) == uni::color::white);
    }
    std::remove(kFazeLegacy);
}

void testErrors() {
    uni::Image empty;
    CHECK(empty.empty());
    CHECK(!empty.save("test_out_empty.bmp"));

    uni::Image image(2, 2, uni::color::red);
    CHECK(!image.save("test_out_image.unknown"));
    CHECK(!image.save("no_such_directory/test_out.bmp"));
    CHECK(!uni::Image::load("no_such_directory/test_in.bmp").has_value());

    bool threw = false;
    try {
        image.imageSave("no_such_directory/test_out.bmp");
    } catch (const std::runtime_error&) {
        threw = true;
    }
    CHECK(threw);
}

} // namespace

int main() {
    testBasics();
    testAlphaAndModes();
    testFillRect();
    testFlipAndSample();
    testBmpRoundTrip();
    testGrayBmp();
    testFazeRoundTrip();
    testFazeLegacyFile();
    testErrors();
    return unit::summary("image");
}
