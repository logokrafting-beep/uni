#pragma once
//======================================================================
//  uni/uni-core/uni_color.h -- one RGBA color type for the whole library
//----------------------------------------------------------------------
//  The library used to have two incompatible Color structs:
//      uni-render/uni-color/unicolor.h      Color{uint8 x4} + WHITE/RED/... macros
//      uni-render/uni-color/unicolor-bmp.h  Color{int x4}   + colors:: namespace + macros
//  The global WHITE/RED/... macros collided with raylib's own macros, and
//  `int` channels made BMP/PNG writing awkward. This header keeps one
//  8-bit-per-channel type and makes the palette constexpr values.
//
//  Old -> new:
//      Color{255,0,0,255}          -> uni::Color{255,0,0,255}  (same aggregate init)
//      colors::red                 -> uni::color::red
//      WHITE / RED / ...           -> uni::color::white / .red / ...
//      blendColors(top, bottom)    -> uni::blend(top, bottom)
//      blendColorsInt(top, bottom) -> uni::blend(top, bottom)
//      setAlfa(color, 0.5f)        -> color.withAlpha(0.5f)
//======================================================================

#include <cstdint>
#include <cstdio>
#include <ostream>
#include <string>

#include "uni_meta.h"

namespace uni {

//======================================================================
//  Color
//======================================================================
struct Color {
    std::uint8_t r = 0;
    std::uint8_t g = 0;
    std::uint8_t b = 0;
    std::uint8_t a = 255;

    constexpr Color() = default;
    constexpr Color(std::uint8_t rr, std::uint8_t gg, std::uint8_t bb, std::uint8_t aa = 255)
        : r(rr), g(gg), b(bb), a(aa) {}

    // --- named constructors ---
    static constexpr Color rgb(std::uint8_t rr, std::uint8_t gg, std::uint8_t bb) { return Color{ rr, gg, bb, 255 }; }
    static constexpr Color rgba(std::uint8_t rr, std::uint8_t gg, std::uint8_t bb, std::uint8_t aa) { return Color{ rr, gg, bb, aa }; }
    static constexpr Color gray(std::uint8_t v) { return Color{ v, v, v, 255 }; }

    /// 0xRRGGBB (withAlpha == false) or 0xRRGGBBAA (withAlpha == true).
    static constexpr Color fromHex(std::uint32_t hex, bool withAlpha = false) {
        return withAlpha ? Color{ static_cast<std::uint8_t>((hex >> 24) & 0xFFu),
                                  static_cast<std::uint8_t>((hex >> 16) & 0xFFu),
                                  static_cast<std::uint8_t>((hex >> 8) & 0xFFu),
                                  static_cast<std::uint8_t>(hex & 0xFFu) }
                         : Color{ static_cast<std::uint8_t>((hex >> 16) & 0xFFu),
                                  static_cast<std::uint8_t>((hex >> 8) & 0xFFu),
                                  static_cast<std::uint8_t>(hex & 0xFFu),
                                  255 };
    }

    /// Floats in [0,1] (alpha defaults to 1).
    static constexpr Color fromFloats(float rr, float gg, float bb, float aa = 1.0f) {
        return Color{ toByte(rr), toByte(gg), toByte(bb), toByte(aa) };
    }

    constexpr std::uint32_t toHex(bool withAlpha = false) const {
        return withAlpha ? ((static_cast<std::uint32_t>(r) << 24) | (static_cast<std::uint32_t>(g) << 16) |
                            (static_cast<std::uint32_t>(b) << 8) | static_cast<std::uint32_t>(a))
                         : ((static_cast<std::uint32_t>(r) << 16) | (static_cast<std::uint32_t>(g) << 8) |
                            static_cast<std::uint32_t>(b));
    }

    // --- alpha helpers ---
    constexpr bool isOpaque() const { return a == 255; }
    constexpr bool isTransparent() const { return a == 0; }

    constexpr Color withAlpha(std::uint8_t alpha) const { return Color{ r, g, b, alpha }; }

    /// alpha in [0,1]
    constexpr Color withAlpha(float alpha) const {
        const float clamped = alpha < 0.0f ? 0.0f : (alpha > 1.0f ? 1.0f : alpha);
        return Color{ r, g, b, static_cast<std::uint8_t>(clamped * 255.0f + 0.5f) };
    }

    constexpr bool operator==(const Color& o) const { return r == o.r && g == o.g && b == o.b && a == o.a; }
    constexpr bool operator!=(const Color& o) const { return !(*this == o); }

    std::string toString() const {
        char buf[16];
        std::snprintf(buf, sizeof buf, "#%02X%02X%02X%02X", r, g, b, a);
        return std::string(buf);
    }

    /// Scale every channel by `factor` (1.0 keeps the color, 0.5 darkens it).
    constexpr Color scaled(float factor) const {
        return Color{ byteFromFloat(r * factor), byteFromFloat(g * factor), byteFromFloat(b * factor), a };
    }

private:
    /// 0..1 float -> byte (for Color::fromFloats).
    static constexpr std::uint8_t toByte(float v) {
        return static_cast<std::uint8_t>(v <= 0.0f ? 0.0f : (v >= 1.0f ? 1.0f : v) * 255.0f + 0.5f);
    }

    /// 0..255 float -> byte (for scaling/shading).
    static constexpr std::uint8_t byteFromFloat(float v) {
        return static_cast<std::uint8_t>(v <= 0.0f ? 0.0f : (v >= 255.0f ? 255.0f : v) + 0.5f);
    }
};

//======================================================================
//  Compositing
//======================================================================
namespace detail {

inline constexpr std::uint8_t blendChannel(int top, int bottom, int topA, int bottomA, int outA) {
    const int numerator = top * topA * 255 + bottom * bottomA * (255 - topA);
    const int denominator = outA * 255;
    return static_cast<std::uint8_t>((numerator + denominator / 2) / denominator);
}

} // namespace detail

/// Source-over compositing: `top` painted onto `bottom`.
/// Both colors keep their own alpha; a fully transparent `top` returns
/// `bottom` untouched and a fully opaque `top` replaces it (fast paths).
inline constexpr Color blend(const Color& top, const Color& bottom) {
    if (top.a == 255) return top;
    if (top.a == 0) return bottom;

    const int topA = top.a;
    const int bottomA = bottom.a;
    const int outA = topA + bottomA * (255 - topA) / 255;
    if (outA <= 0) return Color{ 0, 0, 0, 0 };

    return Color{ detail::blendChannel(top.r, bottom.r, topA, bottomA, outA),
                  detail::blendChannel(top.g, bottom.g, topA, bottomA, outA),
                  detail::blendChannel(top.b, bottom.b, topA, bottomA, outA),
                  static_cast<std::uint8_t>(outA) };
}

/// Component-wise interpolation, t in [0,1] (not clamped).
inline constexpr Color mix(const Color& a, const Color& b, float t) {
    return Color{ static_cast<std::uint8_t>(a.r + (b.r - a.r) * t + 0.5f),
                  static_cast<std::uint8_t>(a.g + (b.g - a.g) * t + 0.5f),
                  static_cast<std::uint8_t>(a.b + (b.b - a.b) * t + 0.5f),
                  static_cast<std::uint8_t>(a.a + (b.a - a.a) * t + 0.5f) };
}

/// Perceptual luma (ITU-R BT.601). Keeps alpha.
inline constexpr Color toGrayscale(const Color& c) {
    const int luma = (299 * c.r + 587 * c.g + 114 * c.b + 500) / 1000;
    const std::uint8_t v = static_cast<std::uint8_t>(luma < 0 ? 0 : (luma > 255 ? 255 : luma));
    return Color{ v, v, v, c.a };
}

//======================================================================
//  Palette (constexpr, no macros, cannot collide with raylib/SFML)
//======================================================================
namespace color {

inline constexpr Color transparent{ 0, 0, 0, 0 };

inline constexpr Color white{ 255, 255, 255, 255 };
inline constexpr Color black{ 0, 0, 0, 255 };
inline constexpr Color red{ 255, 0, 0, 255 };
inline constexpr Color green{ 0, 255, 0, 255 };
inline constexpr Color blue{ 0, 0, 255, 255 };
inline constexpr Color yellow{ 255, 255, 0, 255 };
inline constexpr Color cyan{ 0, 255, 255, 255 };
inline constexpr Color magenta{ 255, 0, 255, 255 };
inline constexpr Color orange{ 255, 165, 0, 255 };
inline constexpr Color purple{ 128, 0, 128, 255 };
inline constexpr Color pink{ 255, 102, 176, 255 };
inline constexpr Color gray{ 128, 128, 128, 255 };
inline constexpr Color darkGray{ 64, 64, 64, 255 };
inline constexpr Color lightGray{ 192, 192, 192, 255 };
inline constexpr Color brown{ 165, 42, 42, 255 };
inline constexpr Color gold{ 255, 215, 0, 255 };
inline constexpr Color silver{ 192, 192, 192, 255 };
inline constexpr Color maroon{ 128, 0, 0, 255 };
inline constexpr Color olive{ 128, 128, 0, 255 };
inline constexpr Color teal{ 0, 128, 128, 255 };
inline constexpr Color navy{ 0, 0, 128, 255 };
inline constexpr Color coral{ 255, 127, 80, 255 };
inline constexpr Color tomato{ 255, 99, 71, 255 };
inline constexpr Color salmon{ 250, 128, 114, 255 };
inline constexpr Color skyBlue{ 135, 206, 235, 255 };
inline constexpr Color lime{ 0, 255, 0, 255 };
inline constexpr Color turquoise{ 64, 224, 208, 255 };
inline constexpr Color violet{ 238, 130, 238, 255 };
inline constexpr Color indigo{ 75, 0, 130, 255 };
inline constexpr Color beige{ 245, 245, 220, 255 };
inline constexpr Color mint{ 189, 252, 201, 255 };
inline constexpr Color lavender{ 230, 230, 250, 255 };

inline constexpr Color unidark{ 16, 16, 24, 255 };
inline constexpr Color unilight{ 240, 240, 230, 255 };

} // namespace color


//======================================================================
//  Backwards compatible spellings (deprecated, will disappear in 2.0)
//======================================================================
inline constexpr Color blendColors(const Color& top, const Color& bottom) { return blend(top, bottom); }
inline constexpr Color blendColorsInt(const Color& top, const Color& bottom) { return blend(top, bottom); }
inline constexpr Color setAlfa(const Color& c, float alpha) { return c.withAlpha(alpha); }

inline std::ostream& operator<<(std::ostream& os, const Color& c) { return os << c.toString(); }

} // namespace uni
