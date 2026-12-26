//======================================================================
//  uni/examples/core_demo.cpp -- the core, no renderer at all
//----------------------------------------------------------------------
//  Build (MSVC):
//      cl /std:c++17 /EHsc /I.. core_demo.cpp
//======================================================================
#include <uni/uni.h>

#include <cstdio>
#include <string>

int main() {
    uni::initLocale();

    // --- vectors -----------------------------------------------------
    const uni::Vec2f position{ 3.0f, 4.0f };
    const uni::Vec2f velocity = position.normalized() * 2.0f;
    uni::log(uni::LOG_INFO, "position = ", position, " length = ", position.length());
    uni::log(uni::LOG_INFO, "velocity = ", velocity, " angle = ", uni::degrees(static_cast<float>(position.angle())), " deg");

    // --- colors ------------------------------------------------------
    const uni::Color highlight = uni::blend(uni::color::white.withAlpha(0.5f), uni::color::navy);
    uni::log(uni::LOG_INFO, "highlight = ", highlight, " luma = ", static_cast<int>(uni::toGrayscale(highlight).r));

    // --- utf-8 -------------------------------------------------------
    const std::string mixed = uni::toUpper(uni::filterName(std::string("  \xD0\xBF\xD1\x80\xD0\xB8\xD0\xB2\xD0\xB5\xD1\x82-1 ")));
    uni::log(uni::LOG_INFO, "filtered name = ", mixed, " (", uni::utf8Length(mixed), " code points)");

    // --- math --------------------------------------------------------
    uni::log(uni::LOG_INFO, "pi = ", uni::pi, "  180 deg = ", uni::radians(180.0f), " rad");
    uni::log(uni::LOG_INFO, "lerp(0,10,0.25) = ", uni::lerp(0.0f, 10.0f, 0.25f));

    // --- random ------------------------------------------------------
    uni::randomSeed(2024);
    for (int i = 0; i < 3; ++i) {
        uni::log(uni::LOG_INFO, "random point = ", uni::randomPoint(uni::Rect{ 0.0f, 0.0f, 100.0f, 50.0f }));
    }

    // --- manifest ----------------------------------------------------
    uni::AssetManifest manifest;
    if (manifest.parse("tex player assets/player.png\nsfx hit assets/hit.ogg\n# comment\n")) {
        uni::log(uni::LOG_INFO, "manifest entries: ", manifest.entries().size());
        for (const std::string& name : manifest.taggedNames()) {
            uni::log(uni::LOG_INFO, "  ", name);
        }
    }

    std::printf("core demo done\n");
    return 0;
}
