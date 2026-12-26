//======================================================================
//  uni/examples/bmp_demo.cpp -- the pure C++ image branch
//----------------------------------------------------------------------
//  Produces demo_output/:
//      bmp_demo.bmp          24-bit color canvas
//      bmp_demo_gray.bmp     8-bit grayscale canvas
//      bmp_demo.faze         the library's own compressed format
//
//  Build (MSVC):
//      cl /std:c++17 /EHsc /I.. bmp_demo.cpp
//======================================================================
#include <uni/uni-bmp.h>

#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

namespace {

uni::Image makeCanvas() {
    constexpr int width = 800;
    constexpr int height = 450;

    uni::Image canvas(width, height, uni::color::black);

    // Vertical gradient, one row at a time (fillRect keeps it fast).
    for (int y = 0; y < height; ++y) {
        const float t = static_cast<float>(y) / static_cast<float>(height - 1);
        const uni::Color row = uni::mix(uni::Color{ 16, 16, 36, 255 }, uni::Color{ 58, 28, 86, 255 }, t);
        canvas.fillRect(0, y, width, 1, row);
    }

    // 2D primitives.
    uni::draw::circleFilled(canvas, { 140.0f, 225.0f }, 80.0f, uni::color::orange.withAlpha(0.9f));
    uni::draw::circleOutline(canvas, { 140.0f, 225.0f }, 80.0f, uni::color::white);

    uni::draw::rectRoundedFilled(canvas, uni::Rect{ 250.0f, 150.0f, 170.0f, 150.0f }, 26.0f, uni::color::teal);
    uni::draw::rectRoundedOutline(canvas, uni::Rect{ 250.0f, 150.0f, 170.0f, 150.0f }, 26.0f, uni::color::white);

    const uni::Vec2f trianglePoints[3] = { { 640.0f, 320.0f }, { 700.0f, 120.0f }, { 780.0f, 320.0f } };
    uni::draw::polygonFilled(canvas, std::vector<uni::Vec2f>(trianglePoints, trianglePoints + 3), uni::color::magenta);
    uni::draw::triangleOutline(canvas, trianglePoints[0], trianglePoints[1], trianglePoints[2], uni::color::white);

    uni::draw::line(canvas, { 24.0f, 400.0f }, { 776.0f, 400.0f }, uni::color::lightGray.withAlpha(0.5f));

    // 3D: a shaded cube rendered by the CPU rasterizer.
    uni::Camera camera;
    camera.position = { 0.0f, 0.0f, -5.0f };
    camera.target = { 0.0f, 0.0f, 0.0f };
    camera.fovDegrees = 55.0f;

    uni::Transform transform;
    transform.position = { 1.45f, 0.1f, 0.0f };  // world units, the cube spans -0.6..0.6
    transform.rotation = { 0.5f, 0.85f, 0.12f };
    transform.scale = { 0.6f, 0.6f, 0.6f };

    uni::ShadingOptions shading;
    shading.baseColor = uni::color::gold;
    shading.ambient = 0.35f;
    const uni::Mesh cube = uni::Mesh::cube(1.0f);
    uni::draw::mesh(canvas, cube, camera, transform, shading);
    uni::draw::mesh(canvas, cube, camera, transform, uni::color::white.withAlpha(0.35f), true);

    return canvas;
}

} // namespace

int main() {
    uni::initLocale();
    std::filesystem::create_directories("demo_output");

    const uni::Image canvas = makeCanvas();

    if (!canvas.save("demo_output/bmp_demo.bmp")) return 1;
    if (!canvas.save("demo_output/bmp_demo.faze")) return 2;

    uni::Image grayscale = canvas;
    grayscale.setMode(uni::RenderMode::GRAYSCALE);
    if (!grayscale.save("demo_output/bmp_demo_gray.bmp")) return 3;

    const auto reloaded = uni::Image::load("demo_output/bmp_demo.bmp");
    const auto compressed = uni::Image::load("demo_output/bmp_demo.faze");
    if (!reloaded || !compressed) return 4;

    const std::uintmax_t bmpBytes = std::filesystem::file_size("demo_output/bmp_demo.bmp");
    const std::uintmax_t fazeBytes = std::filesystem::file_size("demo_output/bmp_demo.faze");
    const std::uintmax_t grayBytes = std::filesystem::file_size("demo_output/bmp_demo_gray.bmp");

    uni::log(uni::LOG_INFO, "canvas     : ", canvas.width(), "x", canvas.height());
    uni::log(uni::LOG_INFO, "reloaded   : ", reloaded->width(), "x", reloaded->height());
    uni::log(uni::LOG_INFO, "bmp size   : ", bmpBytes, " bytes");
    uni::log(uni::LOG_INFO, "gray size  : ", grayBytes, " bytes");
    uni::log(uni::LOG_INFO, "faze size  : ", fazeBytes, " bytes");
    uni::log(uni::LOG_INFO, "written to : demo_output/");
    return 0;
}
