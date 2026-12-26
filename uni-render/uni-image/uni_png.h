#pragma once
//======================================================================
//  uni/uni-render/uni-image/uni_png.h -- PNG add-on on top of stb
//----------------------------------------------------------------------
//  PNG/JPEG/TGA support is optional: stb is only parsed when this header
//  is included. Two ways to get the implementation:
//
//    a) one translation unit includes this file with the implementation
//       switch on:
//           #define UNI_PNG_IMPLEMENTATION
//           #include <uni/uni-png.h>
//    b) add uni/uni-render/uni-image/uni_stb_impl.cpp to your project
//
//  Do not do both (duplicate stb symbols). After including this header,
//  call `uni::png::install()` once (also attempted automatically) and then
//  image.save("x.png") / uni::Image::load("x.png") work as well.
//
//  Old -> new:
//      image.save("x.png") (stb branch)  -> uni::png::write(image, path)
//                                           or image.save("x.png") after install()
//      (there was no loader)             -> uni::Image::load("x.png")
//======================================================================

// --- optional stb implementation ------------------------------------
#if defined(UNI_PNG_IMPLEMENTATION) || defined(UNI_STB_IMPLEMENTATION)
#  ifndef STB_IMAGE_IMPLEMENTATION
#    define STB_IMAGE_IMPLEMENTATION
#  endif
#  ifndef STB_IMAGE_WRITE_IMPLEMENTATION
#    define STB_IMAGE_WRITE_IMPLEMENTATION
#  endif
#endif

#if defined(_MSC_VER)
#  pragma warning(push)
#  pragma warning(disable : 4100 4127 4244 4245 4267 4305 4456 4457 4459 4505 4701 4706 4996)
#elif defined(__GNUC__) || defined(__clang__)
#  pragma GCC diagnostic push
#  pragma GCC diagnostic ignored "-Wunused-function"
#  pragma GCC diagnostic ignored "-Wcast-qual"
#  pragma GCC diagnostic ignored "-Wsign-compare"
#  pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#endif

#include "../../third_party/stb/stb_image.h"
#include "../../third_party/stb/stb_image_write.h"

#if defined(_MSC_VER)
#  pragma warning(pop)
#elif defined(__GNUC__) || defined(__clang__)
#  pragma GCC diagnostic pop
#endif

#include <cstring>
#include <string>
#include <type_traits>
#include <vector>

#include "uni_image.h"

namespace uni {
namespace png {

namespace detail {

static_assert(sizeof(Color) == 4, "Color must stay 4 bytes so RGBA images can be handed to stb directly");
static_assert(std::is_standard_layout<Color>::value, "Color must be standard layout");

/// Packs an image into the interleaved byte layout stb expects.
inline std::vector<unsigned char> pack(const Image& image, int targetChannels) {
    const int width = image.width();
    const int height = image.height();

    if (targetChannels == 4 && image.channels() == 4) {
        std::vector<unsigned char> buffer(static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * 4u);
        std::memcpy(buffer.data(), image.data(), buffer.size());
        return buffer;
    }

    std::vector<unsigned char> buffer(static_cast<std::size_t>(width) * static_cast<std::size_t>(height) *
                                      static_cast<std::size_t>(targetChannels));
    std::size_t offset = 0;
    for (int y = 0; y < height; ++y) {
        const Color* source = image.row(y);
        for (int x = 0; x < width; ++x) {
            const Color& pixel = source[x];
            switch (targetChannels) {
            case 1:
                buffer[offset++] = toGrayscale(pixel).r;
                break;
            case 3:
                buffer[offset++] = pixel.r;
                buffer[offset++] = pixel.g;
                buffer[offset++] = pixel.b;
                break;
            case 4:
            default:
                buffer[offset++] = pixel.r;
                buffer[offset++] = pixel.g;
                buffer[offset++] = pixel.b;
                buffer[offset++] = pixel.a;
                break;
            }
        }
    }
    return buffer;
}

inline int packChannels(const Image& image) {
    return image.channels() == 1 ? 1 : (image.channels() == 3 ? 3 : 4);
}

} // namespace detail

//======================================================================
//  Writers
//======================================================================
/// PNG, lossless. stb's compression level is fixed at 8 (max).
inline bool write(const Image& image, const std::string& path) {
    if (image.empty()) {
        log(LOG_ERROR, "png::write: refusing to write an empty image");
        return false;
    }

    const int channels = detail::packChannels(image);
    const std::vector<unsigned char> buffer = detail::pack(image, channels);
    const int stride = image.width() * channels;

    if (stbi_write_png(path.c_str(), image.width(), image.height(), channels, buffer.data(), stride) == 0) {
        log(LOG_ERROR, "png::write: stb failed to write '", path, "'");
        return false;
    }
    log(LOG_DEBUG, "png::write: saved ", image.width(), "x", image.height(), " (", channels, "ch) -> ", path);
    return true;
}

/// JPEG (lossy, quality 1..100).
inline bool writeJpg(const Image& image, const std::string& path, int quality = 90) {
    if (image.empty()) {
        log(LOG_ERROR, "png::writeJpg: refusing to write an empty image");
        return false;
    }
    const std::vector<unsigned char> buffer = detail::pack(image, 3);
    const int clampedQuality = quality < 1 ? 1 : (quality > 100 ? 100 : quality);
    if (stbi_write_jpg(path.c_str(), image.width(), image.height(), 3, buffer.data(), clampedQuality) == 0) {
        log(LOG_ERROR, "png::writeJpg: stb failed to write '", path, "'");
        return false;
    }
    return true;
}

/// TGA (uncompressed, keeps alpha).
inline bool writeTga(const Image& image, const std::string& path) {
    if (image.empty()) {
        log(LOG_ERROR, "png::writeTga: refusing to write an empty image");
        return false;
    }
    const int channels = detail::packChannels(image);
    const std::vector<unsigned char> buffer = detail::pack(image, channels);
    if (stbi_write_tga(path.c_str(), image.width(), image.height(), channels, buffer.data()) == 0) {
        log(LOG_ERROR, "png::writeTga: stb failed to write '", path, "'");
        return false;
    }
    return true;
}

//======================================================================
//  Reader (PNG, JPEG, BMP, TGA, GIF, PSD, HDR, PIC -- whatever stb knows)
//======================================================================
inline bool read(const std::string& path, Image& out) {
    int width = 0;
    int height = 0;
    int fileChannels = 0;

    stbi_uc* pixels = stbi_load(path.c_str(), &width, &height, &fileChannels, 0);
    if (pixels == nullptr) {
        const char* reason = stbi_failure_reason();
        log(LOG_ERROR, "png::read: cannot decode '", path, "': ", (reason ? reason : "unknown stb error"));
        return false;
    }

    if (width <= 0 || height <= 0 || width > UNI_IMAGE_MAX_DIM || height > UNI_IMAGE_MAX_DIM) {
        stbi_image_free(pixels);
        log(LOG_ERROR, "png::read: '", path, "' has unsupported dimensions ", width, "x", height);
        return false;
    }

    RenderMode mode = RenderMode::RGBA;
    if (fileChannels == 1) mode = RenderMode::GRAYSCALE;
    else if (fileChannels == 3) mode = RenderMode::RGB;

    Image image(width, height, mode);

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const stbi_uc* source = pixels + (static_cast<std::size_t>(y) * static_cast<std::size_t>(width) +
                                              static_cast<std::size_t>(x)) * static_cast<std::size_t>(fileChannels);
            switch (fileChannels) {
            case 1:
                image.setRaw(x, y, Color{ source[0], source[0], source[0], 255 });
                break;
            case 2:
                image.setRaw(x, y, Color{ source[0], source[0], source[0], source[1] });
                break;
            case 3:
                image.setRaw(x, y, Color{ source[0], source[1], source[2], 255 });
                break;
            case 4:
            default:
                image.setRaw(x, y, Color{ source[0], source[1], source[2], source[3] });
                break;
            }
        }
    }

    stbi_image_free(pixels);
    out = std::move(image);
    log(LOG_DEBUG, "png::read: loaded ", width, "x", height, " (", fileChannels, "ch) <- ", path);
    return true;
}

//======================================================================
//  Hooking into Image::save/savePng/savePng dispatch
//======================================================================
inline void install() {
    uni::detail::ImageCodecHooks& hooks = uni::detail::imageCodecHooks();
    hooks.writePng = &uni::png::write;
    hooks.writeJpg = &uni::png::writeJpg;
    hooks.writeTga = &uni::png::writeTga;
    hooks.readAny = &uni::png::read;
}

namespace detail {

/// Registers the PNG codec at static-init time, but only in the translation
/// unit that carries the stb implementation (otherwise the registration would
/// reference stb symbols that this TU cannot provide, and every user of the
/// header would have to link the implementation).
///
/// With the uni_stb_impl.cpp file this happens automatically; with the
/// UNI_PNG_IMPLEMENTATION macro it happens in that TU as well. If you would
/// rather call it yourself, `uni::png::install()` is idempotent.
struct AutoInstall {
    AutoInstall() { uni::png::install(); }
};

#if defined(UNI_PNG_IMPLEMENTATION) || defined(UNI_STB_IMPLEMENTATION)
[[maybe_unused]] inline const AutoInstall autoInstall{};
#endif

} // namespace detail

} // namespace png
} // namespace uni
