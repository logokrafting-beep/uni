//======================================================================
//  uni/tests/test_core.cpp -- core branch tests
//======================================================================
#include <uni/uni.h>

#include <algorithm>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <vector>

#include "test_util.h"

namespace {

void testVectors() {
    const uni::Vec2f a{ 3.0f, 4.0f };
    const uni::Vec2f b{ 1.0f, 2.0f };

    CHECK((a + b) == (uni::Vec2f{ 4.0f, 6.0f }));
    CHECK((a - b) == (uni::Vec2f{ 2.0f, 2.0f }));
    CHECK((a * 2.0f) == (uni::Vec2f{ 6.0f, 8.0f }));
    CHECK((2.0f * a) == (uni::Vec2f{ 6.0f, 8.0f }));
    CHECK((a / 2.0f) == (uni::Vec2f{ 1.5f, 2.0f }));
    CHECK_EQ(a.dot(b), 3.0f * 1.0f + 4.0f * 2.0f);
    CHECK_NEAR(a.length(), 5.0, 1e-6);
    CHECK_NEAR(a.lengthSq(), 25.0, 1e-6);
    CHECK_NEAR(b.normalized().length(), 1.0, 1e-6);
    CHECK_NEAR(a.perpendicular().dot(a), 0.0, 1e-6);
    CHECK_NEAR(a.rotated(uni::halfPi).x, -4.0, 1e-5);
    CHECK_NEAR(a.rotated(uni::halfPi).y, 3.0, 1e-5);
    CHECK(uni::Vec2f{}.normalized() == uni::Vec2f{});
    CHECK_EQ(a.as<int>().x, 3);
    CHECK(uni::Vec2i{ 1, 2 } == (uni::Vec2i{ 1, 2 }));

    const uni::Vec3f u{ 1.0f, 0.0f, 0.0f };
    const uni::Vec3f v{ 0.0f, 1.0f, 0.0f };
    CHECK((uni::cross(u, v) == (uni::Vec3f{ 0.0f, 0.0f, 1.0f })));
    CHECK_NEAR(uni::dot(u, v), 0.0, 1e-6);
    CHECK_NEAR((uni::Vec3f{ 1.0f, 2.0f, 2.0f }).length(), 3.0, 1e-6);

    CHECK_EQ(uni::rounded(uni::Vec2f{ 1.4f, -1.6f }).x, 1);
    CHECK_EQ(uni::rounded(uni::Vec2f{ 1.4f, -1.6f }).y, -2);
    CHECK_EQ(uni::floored(uni::Vec2f{ -1.2f, 2.9f }).x, -2);
    CHECK_EQ(uni::ceiled(uni::Vec2f{ 1.2f, 2.1f }).y, 3);
}

void testRect() {
    const uni::Rect rect{ 10.0f, 20.0f, 100.0f, 50.0f };
    CHECK_NEAR(rect.right(), 110.0, 1e-6);
    CHECK_NEAR(rect.bottom(), 70.0, 1e-6);
    CHECK_NEAR(rect.center().x, 60.0, 1e-6);
    CHECK(rect.contains(uni::Vec2f{ 50.0f, 40.0f }));
    CHECK(!rect.contains(uni::Vec2f{ 110.0f, 40.0f }));
    CHECK(rect.intersects(uni::Rect{ 100.0f, 60.0f, 50.0f, 50.0f }));
    CHECK(!rect.intersects(uni::Rect{ 200.0f, 200.0f, 10.0f, 10.0f }));

    const uni::Rect overlap = rect.intersection(uni::Rect{ 60.0f, 0.0f, 100.0f, 30.0f });
    CHECK_NEAR(overlap.left(), 60.0, 1e-6);
    CHECK_NEAR(overlap.top(), 20.0, 1e-6);
    CHECK_NEAR(overlap.width(), 50.0, 1e-6);
    CHECK_NEAR(overlap.height(), 10.0, 1e-6);
}

void testColor() {
    const uni::Color red = uni::color::red;
    CHECK(red == (uni::Color{ 255, 0, 0, 255 }));
    CHECK(uni::Color::fromHex(0x1A2B3C) == (uni::Color{ 0x1A, 0x2B, 0x3C, 255 }));
    CHECK(uni::Color::fromHex(0x1A2B3C80, true) == (uni::Color{ 0x1A, 0x2B, 0x3C, 0x80 }));
    CHECK_EQ((uni::Color{ 0x1A, 0x2B, 0x3C, 0x80 }).toHex(true), 0x1A2B3C80u);
    CHECK_EQ(uni::Color::fromFloats(1.0f, 0.0f, 0.5f, 1.0f).g, 0);

    // source-over
    const uni::Color opaqueOver = uni::blend(uni::color::white, uni::color::black);
    CHECK(opaqueOver == uni::color::white);
    const uni::Color transparentOver = uni::blend(uni::color::transparent, uni::color::blue);
    CHECK(transparentOver == uni::color::blue);

    const uni::Color half = uni::blend(uni::Color{ 255, 255, 255, 128 }, uni::color::black);
    CHECK(half.r > 120 && half.r < 135);
    CHECK_EQ(half.a, 255);

    const uni::Color overTransparent = uni::blend(uni::Color{ 10, 20, 30, 128 }, uni::color::transparent);
    CHECK_EQ(overTransparent.r, 10);
    CHECK_EQ(overTransparent.a, 128);

    CHECK(uni::toGrayscale(uni::color::white) == uni::Color{ 255, 255, 255, 255 });
    CHECK(uni::toGrayscale(uni::color::black) == uni::Color{ 0, 0, 0, 255 });
    CHECK_EQ(uni::toGrayscale(uni::color::red).r, 76);

    CHECK(uni::color::red.withAlpha(0.0f) == (uni::Color{ 255, 0, 0, 0 }));
    CHECK(uni::color::red.withAlpha(1.0f) == uni::color::red);
    CHECK(uni::color::red.scaled(0.5f).r < 255);

    const uni::Color mixed = uni::mix(uni::color::black, uni::color::white, 0.5f);
    CHECK_EQ(mixed.r, 128);
    CHECK_EQ(uni::color::red.toString(), "#FF0000FF");
}

void testMath() {
    CHECK_NEAR(uni::pi, 3.14159265f, 1e-6);
    CHECK_NEAR(uni::tau, 2.0f * uni::pi, 1e-6);
    CHECK_NEAR(uni::radians(180.0f), uni::pi, 1e-6);
    CHECK_NEAR(uni::degrees(uni::pi), 180.0f, 1e-4);
    CHECK_EQ(uni::clamp(5, 0, 3), 3);
    CHECK_EQ(uni::clamp(-5, 0, 3), 0);
    CHECK_EQ(uni::clamp01(2.0f), 1.0f);
    CHECK_NEAR(uni::lerp(0.0f, 10.0f, 0.25f), 2.5, 1e-6);
    CHECK_EQ(uni::sign(-3.0f), -1);
    CHECK_EQ(uni::sign(0.0f), 0);
    CHECK_EQ(uni::square(3), 9);
    CHECK(uni::approximatelyEqual(0.1f + 0.2f, 0.3f));
    CHECK_NEAR(uni::normalizeAngle(-0.5f), uni::tau - 0.5f, 1e-5);
    CHECK_NEAR(uni::normalizeAngle(uni::tau * 2.5f), uni::pi, 1e-4);
    CHECK_NEAR(uni::smoothstep(0.0f, 1.0f, 0.5f), 0.5, 1e-6);
    CHECK_NEAR(uni::smoothstep(0.0f, 1.0f, -1.0f), 0.0, 1e-6);
    CHECK_NEAR(uni::angleDelta(0.1f, -0.1f), -0.2, 1e-5);
}

void testLocale() {
    // The array is written as raw UTF-8 bytes: А == D0 90.
    CHECK_EQ(std::string(uni::RU_ALPHABET[0]), std::string("\xD0\x90"));
    CHECK_EQ(std::string(uni::RU_ALPHABET[6]), std::string("\xD0\x81"));  // Ё
    CHECK_EQ(std::string(uni::EN_ALPHABET[25]), std::string("Z"));

    const std::string text = std::string("\xD0\x9F\xD1\x80\xD0\xB8\xD0\xB2\xD0\xB5\xD1\x82");  // "Привет"
    CHECK_EQ(uni::utf8Length(text), 6u);
    CHECK_EQ(uni::utf8Length("abc"), 3u);
    CHECK_EQ(uni::utf8Length(std::string()), 0u);

    char32_t codePoint = 0;
    CHECK_EQ(uni::decodeUtf8(text, 0, codePoint), 2u);
    CHECK_EQ(static_cast<unsigned>(codePoint), 0x041Fu);
    CHECK(uni::encodeUtf8(0x041Fu) == std::string("\xD0\x9F"));

    CHECK(uni::isLetter(0x041F));
    CHECK(uni::isLetter(U'A'));
    CHECK(!uni::isLetter(U'-'));
    CHECK(uni::isNameChar(U'-'));
    CHECK_EQ(static_cast<unsigned>(uni::toLower(0x041F)), 0x043Fu);
    CHECK_EQ(static_cast<unsigned>(uni::toUpper(0x043F)), 0x041Fu);
    CHECK_EQ(static_cast<unsigned>(uni::toLower(0x0401u)), 0x0451u);  // Ё -> ё

    CHECK(uni::filterName(std::string("  ab-1 cd! ")) == std::string("ab-cd"));
    CHECK(uni::toUpper(std::string("abc")) == std::string("ABC"));
}

void testRandom() {
    uni::randomSeed(12345);
    for (int i = 0; i < 100; ++i) {
        const int value = uni::randomInt(5, 10);
        CHECK(value >= 5 && value <= 10);
    }
    uni::randomSeed(12345);
    const int first = uni::randomInt(0, 1000);
    uni::randomSeed(12345);
    CHECK_EQ(uni::randomInt(0, 1000), first);

    const float f = uni::randomFloat(1.0f, 2.0f);
    CHECK(f >= 1.0f && f < 2.0f);

    const uni::Color color = uni::randomColor();
    CHECK_EQ(color.a, 255);

    const std::vector<int> values{ 1, 2, 3, 4, 5 };
    std::vector<int> shuffled = values;
    uni::shuffle(shuffled);
    std::sort(shuffled.begin(), shuffled.end());
    CHECK(shuffled == values);
    const int choice = uni::randomChoice(values);
    CHECK(choice >= 1 && choice <= 5);
    CHECK_EQ(uni::randomChoice(std::vector<int>{}), 0);
}

void testManifest() {
    const std::string text =
        "# comment line\n"
        "\n"
        "tex player assets/player.png\n"
        "fnt ui assets/ui.ttf\n"
        "sfx hit assets/hit.ogg\n"
        "mic theme assets/theme.ogg\n"
        "mdl crate assets/crate.obj\n"
        "shd bloom assets/bloom.glsl\n"
        "zzz mystery assets/mystery.bin\n"
        "tex player assets/duplicate.png\n"
        "bad_line_without_path\n";

    uni::AssetManifest manifest;
    CHECK(manifest.parse(text, "test"));
    CHECK_EQ(manifest.entries().size(), 7u);  // the duplicate and the bad line are dropped
    CHECK(manifest.contains("player", uni::AssetType::Texture));
    CHECK(!manifest.contains("player", uni::AssetType::Font));
    CHECK_EQ(manifest.byType(uni::AssetType::Texture).size(), 1u);

    const uni::AssetEntry* player = manifest.find("player");
    CHECK(player != nullptr);
    CHECK(player->path == "assets/player.png");
    CHECK(manifest.find("mystery")->type == uni::AssetType::Other);
    CHECK(manifest.find("nope") == nullptr);

    CHECK_EQ(uni::assetTypeTag(uni::AssetType::Texture), std::string("tex"));
    CHECK(uni::assetTypeFromTag("mic") == uni::AssetType::Music);
    CHECK(uni::trim("  a b \t") == std::string("a b"));

    uni::AssetManifest missing;
    CHECK(!missing.loadFromFile("this_file_does_not_exist_manifest.txt"));
    CHECK(!missing.error().empty());
}

void testLog() {
    bool threw = false;
    try {
        uni::log(uni::LOG_FAIL, "expected failure");
    } catch (const std::runtime_error&) {
        threw = true;
    }
    CHECK(threw);

    uni::setLogLevel(uni::LOG_ERROR);
    CHECK(!uni::logEnabled(uni::LOG_INFO));
    CHECK(uni::logEnabled(uni::LOG_ERROR));
    CHECK(uni::logEnabled(uni::LOG_FAIL));
    uni::setLogLevel(uni::LOG_DEBUG);

    uni::Log("[TEST]", " : legacy logger");
    CHECK_EQ(uni::version, 10000);
}

} // namespace

int main() {
    testVectors();
    testRect();
    testColor();
    testMath();
    testLocale();
    testRandom();
    testManifest();
    testLog();
    return unit::summary("core");
}
