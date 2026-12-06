#pragma once
//======================================================================
//  uni/uni-render/uni-image/uni_image.h -- one Image class for every branch
//----------------------------------------------------------------------
//  Before: two unrelated Image classes.
//      uni-bpm branch      Image(w,h,RenderMode) + Color{int} + BMP only
//                          set() blended, set(x,y) did NOT bounds-check
//                          (out-of-bounds write), save threw
//      stb branch          Image(w,h,channels) + uint8 buffer + PNG only
//  Now: one class, one pixel type (uni::Color), one save()/load() entry
//  point that dispatches by extension:
//      .bmp   built in            (always available, pure C++)
//      .faze  built in            (the library's own compressed format)
//      .png   through stb         (include <uni/uni-png.h> to link it)
//
//  Behaviour changes worth knowing:
//      * every write is bounds checked (the old set(x,y) was not)
//      * alpha compositing keeps the destination alpha (correct source-over)
//        instead of forcing 255
//      * save() returns bool; imageSave() keeps the old throwing behaviour
//      * RenderMode::GRAYSCALE is honoured by every codec
//======================================================================

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "../../uni-core/uni_color.h"
#include "../../uni-core/uni_log.h"
#include "../../uni-core/uni_math.h"
#include "../../uni-core/uni_vec.h"

namespace uni {

//======================================================================
//  Pixel storage description
//======================================================================
enum class RenderMode : std::uint8_t {
    RGB = 0,        ///< 3 channels, alpha is forced to 255
    RGBA = 1,       ///< 4 channels, alpha is kept and composited
    GRAYSCALE = 2   ///< 1 channel, stored as r == g == b
};

inline constexpr std::uint8_t channelCount(RenderMode mode) {
    return mode == RenderMode::GRAYSCALE ? std::uint8_t(1) : (mode == RenderMode::RGB ? std::uint8_t(3) : std::uint8_t(4));
}

inline RenderMode renderModeFromChannels(int channels) {
    if (channels <= 1) return RenderMode::GRAYSCALE;
    if (channels == 3) return RenderMode::RGB;
    return RenderMode::RGBA;
}

enum class ImageFormat : std::uint8_t {
    Auto = 0,  ///< guess from the file extension
    BMP,
    FAZE,
    PNG,
    JPG,
    TGA
};

//======================================================================
//  Codec plug-in points
//----------------------------------------------------------------------
//  The BMP and FAZE codecs are part of the library and are implemented in
//  the headers included at the bottom of this file. PNG needs stb, which
//  stays optional, so it registers itself through these two hooks when
//  <uni/uni-png.h> is included anywhere in the program.
//======================================================================
class Image;

namespace detail {

struct ImageCodecHooks {
    bool (*writePng)(const Image& image, const std::string& path) = nullptr;
    bool (*writeJpg)(const Image& image, const std::string& path, int quality) = nullptr;
    bool (*writeTga)(const Image& image, const std::string& path) = nullptr;
    /// Reads any format the stb codec knows (png, jpg, bmp, tga, gif, psd, ...).
    bool (*readAny)(const std::string& path, Image& out) = nullptr;
};

inline ImageCodecHooks& imageCodecHooks() {
    static ImageCodecHooks hooks;
    return hooks;
}

} // namespace detail

namespace bmp {
// defined in uni_bmp.h
bool write(const Image& image, const std::string& path);
bool read(const std::string& path, Image& out);
} // namespace bmp

namespace faze {
// defined in uni_faze.h
bool write(const Image& image, const std::string& path);
bool read(const std::string& path, Image& out);
} // namespace faze

//======================================================================
//  Image
//======================================================================
class Image {
public:
    Image() = default;

    /// Creates a width x height canvas filled with transparent black.
    Image(int width, int height, RenderMode mode = RenderMode::RGBA)
        : m_width(width > 0 ? width : 0),
          m_height(height > 0 ? height : 0),
          m_mode(mode),
          m_pixels(static_cast<std::size_t>(m_width) * static_cast<std::size_t>(m_height), Color{ 0, 0, 0, 0 }) {
        if (width < 0 || height < 0) {
            log(LOG_WARNING, "Image: negative size clamped to 0 (", width, "x", height, ")");
        }
        checkLimits();
    }

    /// Legacy constructor: channel count instead of RenderMode (4 -> RGBA).
    Image(int width, int height, int channels)
        : Image(width, height, renderModeFromChannels(channels)) {}

    /// Canvas of one solid color.
    Image(int width, int height, Color fillColor, RenderMode mode = RenderMode::RGBA)
        : Image(width, height, mode) {
        fill(fillColor);
    }

    static Image filled(int width, int height, Color fillColor, RenderMode mode = RenderMode::RGBA) {
        return Image(width, height, fillColor, mode);
    }

    // --- size / state ---
    int width() const { return m_width; }
    int height() const { return m_height; }
    Vec2i size() const { return Vec2i{ m_width, m_height }; }
    Rect bounds() const { return Rect{ 0.0f, 0.0f, static_cast<float>(m_width), static_cast<float>(m_height) }; }
    RenderMode mode() const { return m_mode; }
    std::uint8_t channels() const { return channelCount(m_mode); }
    std::size_t pixelCount() const { return m_pixels.size(); }
    bool empty() const { return m_width <= 0 || m_height <= 0; }
    bool valid() const {
        return m_width > 0 && m_height > 0 && m_pixels.size() == static_cast<std::size_t>(m_width) * static_cast<std::size_t>(m_height);
    }

    bool inBounds(int x, int y) const { return x >= 0 && y >= 0 && x < m_width && y < m_height; }
    bool inBounds(const Vec2i& p) const { return inBounds(p.x, p.y); }
    bool inBounds(const Vec2f& p) const { return p.x >= 0.0f && p.y >= 0.0f && p.x < static_cast<float>(m_width) && p.y < static_cast<float>(m_height); }

    // --- raw pixel access ---
    const std::vector<Color>& pixels() const { return m_pixels; }
    std::vector<Color>& pixels() { return m_pixels; }
    const Color* data() const { return m_pixels.data(); }
    Color* data() { return m_pixels.data(); }

    const Color* row(int y) const {
        if (y < 0 || y >= m_height) return nullptr;
        return m_pixels.data() + static_cast<std::size_t>(y) * static_cast<std::size_t>(m_width);
    }
    Color* row(int y) {
        if (y < 0 || y >= m_height) return nullptr;
        return m_pixels.data() + static_cast<std::size_t>(y) * static_cast<std::size_t>(m_width);
    }

    // --- canvas wide operations ---
    void fill(const Color& color) {
        const Color stored = prepare(color);
        std::fill(m_pixels.begin(), m_pixels.end(), stored);
    }

    void clear() { fill(Color{ 0, 0, 0, 0 }); }

    /// Converts the stored pixels to another RenderMode (in place).
    void setMode(RenderMode mode) {
        if (mode == m_mode) return;
        if (mode == RenderMode::GRAYSCALE) {
            for (Color& pixel : m_pixels) pixel = toGrayscale(pixel);
        } else if (mode == RenderMode::RGB) {
            for (Color& pixel : m_pixels) pixel.a = 255;
        }
        m_mode = mode;
    }

    void flipVertical() {
        for (int y = 0; y < m_height / 2; ++y) {
            Color* top = row(y);
            Color* bottom = row(m_height - 1 - y);
            std::swap_ranges(top, top + m_width, bottom);
        }
    }

    /// Fills an axis aligned rectangle, clipped to the canvas.
    /// Opaque colors take a fast per-row path; translucent ones are composited.
    void fillRect(int x, int y, int w, int h, const Color& color) {
        const int x0 = std::max(0, x);
        const int y0 = std::max(0, y);
        const int x1 = std::min(m_width, x + w);
        const int y1 = std::min(m_height, y + h);
        if (x0 >= x1 || y0 >= y1) return;

        const Color stored = prepare(color);
        if (stored.a == 255) {
            for (int yy = y0; yy < y1; ++yy) {
                Color* begin = row(yy) + x0;
                std::fill(begin, begin + (x1 - x0), stored);
            }
            return;
        }
        for (int yy = y0; yy < y1; ++yy) {
            for (int xx = x0; xx < x1; ++xx) set(xx, yy, color);
        }
    }

    // --- pixel writes ---
    /// Writes a pixel with alpha compositing. Out-of-bounds coordinates are ignored.
    void set(int x, int y, const Color& color) {
        if (!inBounds(x, y)) return;
        if (color.a == 0) return;

        Color& target = m_pixels[index(x, y)];
        if (color.a == 255) {
            target = prepare(color);
        } else {
            target = prepare(blend(color, target));
        }
    }

    void set(const Vec2i& p, const Color& color) { set(p.x, p.y, color); }
    void set(const Vec2f& p, const Color& color) { set(Vec2i{ static_cast<int>(std::lround(p.x)), static_cast<int>(std::lround(p.y)) }, color); }

    /// Writes a pixel without compositing (used by the codecs, so decoding is lossless).
    void setRaw(int x, int y, const Color& color) {
        if (!inBounds(x, y)) return;
        m_pixels[index(x, y)] = prepare(color);
    }

    // --- pixel reads ---
    /// Pixel at (x,y); transparent black outside the canvas.
    Color at(int x, int y) const {
        if (!inBounds(x, y)) return Color{ 0, 0, 0, 0 };
        return m_pixels[index(x, y)];
    }
    Color at(const Vec2i& p) const { return at(p.x, p.y); }

    /// Legacy accessor: std::nullopt outside the canvas.
    std::optional<Color> getPixel(const Vec2i& p) const {
        if (!inBounds(p)) return std::nullopt;
        return m_pixels[index(p.x, p.y)];
    }
    std::optional<Color> getPixel(int x, int y) const { return getPixel(Vec2i{ x, y }); }

    /// Bilinear sample, coordinates in pixels; clamps to the border.
    Color sampleBilinear(const Vec2f& p) const;

    // --- codecs ---
    bool save(const std::string& path, ImageFormat format = ImageFormat::Auto) const;
    bool saveBmp(const std::string& path) const;
    bool saveFaze(const std::string& path) const;
    bool savePng(const std::string& path) const;
    bool saveJpg(const std::string& path, int quality = 90) const;
    bool saveTga(const std::string& path) const;

    static std::optional<Image> load(const std::string& path, ImageFormat format = ImageFormat::Auto);
    static std::optional<Image> loadBmp(const std::string& path);
    static std::optional<Image> loadFaze(const std::string& path);
    /// Decodes any format the linked stb codec supports (PNG, JPG, TGA, ...).
    static std::optional<Image> loadPng(const std::string& path);

    static ImageFormat formatFromPath(const std::string& path);

    // --- deprecated spellings ---
    void setColor(int x, int y, const Color& color) { set(x, y, color); }
    Color getColor(int x, int y) const { return at(x, y); }
    /// Throws std::runtime_error when saving fails (old uni-bpm behaviour).
    void imageSave(const std::string& path) const {
        if (!save(path)) throw std::runtime_error("Image: cannot save '" + path + "'");
    }

private:
    std::size_t index(int x, int y) const {
        return static_cast<std::size_t>(y) * static_cast<std::size_t>(m_width) + static_cast<std::size_t>(x);
    }

    /// Applies the RenderMode rules to a color that is about to be stored.
    Color prepare(const Color& color) const {
        if (m_mode == RenderMode::GRAYSCALE) return toGrayscale(color);
        if (m_mode == RenderMode::RGB) return Color{ color.r, color.g, color.b, 255 };
        return color;
    }

    void checkLimits() {
        if (m_width > UNI_IMAGE_MAX_DIM || m_height > UNI_IMAGE_MAX_DIM) {
            log(LOG_WARNING, "Image: size ", m_width, "x", m_height, " exceeds UNI_IMAGE_MAX_DIM (",
                UNI_IMAGE_MAX_DIM, "), consider a smaller canvas");
        }
    }

    int m_width = 0;
    int m_height = 0;
    RenderMode m_mode = RenderMode::RGBA;
    std::vector<Color> m_pixels;
};

//======================================================================
//  Inline implementation
//======================================================================
inline Color Image::sampleBilinear(const Vec2f& p) const {
    if (empty()) return Color{ 0, 0, 0, 0 };

    const float fx = clamp(p.x - 0.5f, 0.0f, static_cast<float>(m_width - 1));
    const float fy = clamp(p.y - 0.5f, 0.0f, static_cast<float>(m_height - 1));

    const int x0 = static_cast<int>(fx);
    const int y0 = static_cast<int>(fy);
    const int x1 = std::min(x0 + 1, m_width - 1);
    const int y1 = std::min(y0 + 1, m_height - 1);
    const float tx = fx - static_cast<float>(x0);
    const float ty = fy - static_cast<float>(y0);

    const Color c00 = at(x0, y0);
    const Color c10 = at(x1, y0);
    const Color c01 = at(x0, y1);
    const Color c11 = at(x1, y1);

    const auto channel = [&](std::uint8_t a, std::uint8_t b, std::uint8_t c, std::uint8_t d) {
        const float top = static_cast<float>(a) + (static_cast<float>(b) - static_cast<float>(a)) * tx;
        const float bottom = static_cast<float>(c) + (static_cast<float>(d) - static_cast<float>(c)) * tx;
        return static_cast<std::uint8_t>(top + (bottom - top) * ty + 0.5f);
    };

    return Color{ channel(c00.r, c10.r, c01.r, c11.r),
                  channel(c00.g, c10.g, c01.g, c11.g),
                  channel(c00.b, c10.b, c01.b, c11.b),
                  channel(c00.a, c10.a, c01.a, c11.a) };
}

inline ImageFormat Image::formatFromPath(const std::string& path) {
    const std::size_t dot = path.find_last_of('.');
    if (dot == std::string::npos) return ImageFormat::Auto;

    std::string extension = path.substr(dot + 1);
    std::transform(extension.begin(), extension.end(), extension.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

    if (extension == "bmp") return ImageFormat::BMP;
    if (extension == "faze" || extension == "fz") return ImageFormat::FAZE;
    if (extension == "png") return ImageFormat::PNG;
    if (extension == "jpg" || extension == "jpeg") return ImageFormat::JPG;
    if (extension == "tga") return ImageFormat::TGA;
    return ImageFormat::Auto;
}

inline bool Image::save(const std::string& path, ImageFormat format) const {
    if (format == ImageFormat::Auto) format = formatFromPath(path);

    switch (format) {
    case ImageFormat::BMP: return saveBmp(path);
    case ImageFormat::FAZE: return saveFaze(path);
    case ImageFormat::PNG: return savePng(path);
    case ImageFormat::JPG: return saveJpg(path);
    case ImageFormat::TGA: return saveTga(path);
    case ImageFormat::Auto:
    default:
        log(LOG_ERROR, "Image::save: unknown image extension for '", path,
            "' (supported: .bmp, .faze, .png, .jpg, .tga)");
        return false;
    }
}

inline bool Image::saveBmp(const std::string& path) const {
    if (!valid()) {
        log(LOG_ERROR, "Image::saveBmp: image is empty");
        return false;
    }
    return bmp::write(*this, path);
}

inline bool Image::saveFaze(const std::string& path) const {
    if (!valid()) {
        log(LOG_ERROR, "Image::saveFaze: image is empty");
        return false;
    }
    return faze::write(*this, path);
}

inline bool Image::savePng(const std::string& path) const {
    if (!valid()) {
        log(LOG_ERROR, "Image::savePng: image is empty");
        return false;
    }
    detail::ImageCodecHooks& hooks = detail::imageCodecHooks();
    if (hooks.writePng == nullptr) {
        log(LOG_ERROR, "Image::savePng: the stb image codec is not linked. Include <uni/uni-png.h> and call "
                       "uni::png::install() once, or add uni-render/uni-image/uni_stb_impl.cpp to the project");
        return false;
    }
    return hooks.writePng(*this, path);
}

inline bool Image::saveJpg(const std::string& path, int quality) const {
    if (!valid()) {
        log(LOG_ERROR, "Image::saveJpg: image is empty");
        return false;
    }
    detail::ImageCodecHooks& hooks = detail::imageCodecHooks();
    if (hooks.writeJpg == nullptr) {
        log(LOG_ERROR, "Image::saveJpg: the stb image codec is not linked. Include <uni/uni-png.h> and call "
                       "uni::png::install() once, or add uni-render/uni-image/uni_stb_impl.cpp to the project");
        return false;
    }
    return hooks.writeJpg(*this, path, quality);
}

inline bool Image::saveTga(const std::string& path) const {
    if (!valid()) {
        log(LOG_ERROR, "Image::saveTga: image is empty");
        return false;
    }
    detail::ImageCodecHooks& hooks = detail::imageCodecHooks();
    if (hooks.writeTga == nullptr) {
        log(LOG_ERROR, "Image::saveTga: the stb image codec is not linked. Include <uni/uni-png.h> and call "
                       "uni::png::install() once, or add uni-render/uni-image/uni_stb_impl.cpp to the project");
        return false;
    }
    return hooks.writeTga(*this, path);
}

inline std::optional<Image> Image::load(const std::string& path, ImageFormat format) {
    if (format == ImageFormat::Auto) format = formatFromPath(path);

    switch (format) {
    case ImageFormat::BMP: return loadBmp(path);
    case ImageFormat::FAZE: return loadFaze(path);
    case ImageFormat::PNG:
    case ImageFormat::JPG:
    case ImageFormat::TGA: return loadPng(path);
    case ImageFormat::Auto:
    default:
        log(LOG_ERROR, "Image::load: unknown image extension for '", path, "'");
        return std::nullopt;
    }
}

inline std::optional<Image> Image::loadBmp(const std::string& path) {
    Image image;
    if (!bmp::read(path, image)) return std::nullopt;
    return image;
}

inline std::optional<Image> Image::loadFaze(const std::string& path) {
    Image image;
    if (!faze::read(path, image)) return std::nullopt;
    return image;
}

inline std::optional<Image> Image::loadPng(const std::string& path) {
    detail::ImageCodecHooks& hooks = detail::imageCodecHooks();
    if (hooks.readAny == nullptr) {
        log(LOG_ERROR, "Image::loadPng: the stb image codec is not linked. Include <uni/uni-png.h> and call "
                       "uni::png::install() once, or add uni-render/uni-image/uni_stb_impl.cpp to the project");
        return std::nullopt;
    }
    Image image;
    if (!hooks.readAny(path, image)) return std::nullopt;
    return image;
}

} // namespace uni

// The built-in codecs need the complete Image type, so they are pulled in last.
#include "uni_bmp.h"
#include "uni_faze.h"
