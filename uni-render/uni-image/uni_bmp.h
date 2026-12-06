#pragma once
//======================================================================
//  uni/uni-render/uni-image/uni_bmp.h -- built-in BMP codec
//----------------------------------------------------------------------
//  Replaces the BMP writer that used to live inside uni-bpm/uniimage.h.
//  Everything is inline, the writer needs no third-party code.
//
//  Written:   24-bit BI_RGB  for RenderMode::RGB / RGBA (alpha dropped)
//             8-bit  indexed with a 256 entry gray palette for GRAYSCALE
//  Read:      24-bit, 32-bit BI_RGB and 8-bit indexed files, bottom-up or
//             top-down, any palette (converted to grayscale by luma)
//
//  Old -> new:
//      image.imageSave("x.bmp")  -> image.save("x.bmp")  (or image.imageSave for the old throwing version)
//      (there was no loader)     -> uni::bmp::read("x.bmp", img) / uni::Image::load("x.bmp")
//======================================================================

#include <cstdint>
#include <cstring>
#include <fstream>
#include <optional>
#include <string>
#include <vector>

#include "uni_image.h"  // no-op when this header is reached from uni_image.h

namespace uni {
namespace bmp {

namespace detail {

#pragma pack(push, 1)
struct FileHeader {
    std::uint16_t type = 0x4D42;  // "BM"
    std::uint32_t fileSize = 0;
    std::uint16_t reserved1 = 0;
    std::uint16_t reserved2 = 0;
    std::uint32_t dataOffset = 0;
};

struct InfoHeader {
    std::uint32_t size = 40;
    std::int32_t width = 0;
    std::int32_t height = 0;
    std::uint16_t planes = 1;
    std::uint16_t bitCount = 24;
    std::uint32_t compression = 0;  // BI_RGB
    std::uint32_t imageSize = 0;
    std::int32_t xPixelsPerMeter = 2835;
    std::int32_t yPixelsPerMeter = 2835;
    std::uint32_t colorsUsed = 0;
    std::uint32_t colorsImportant = 0;
};

struct PaletteEntry {
    std::uint8_t b = 0;
    std::uint8_t g = 0;
    std::uint8_t r = 0;
    std::uint8_t reserved = 0;
};
#pragma pack(pop)

static_assert(sizeof(FileHeader) == 14, "BMP file header must stay 14 bytes");
static_assert(sizeof(InfoHeader) == 40, "BMP info header must stay 40 bytes");

inline int rowStride(int width, int bitsPerPixel) {
    return ((width * bitsPerPixel + 31) / 32) * 4;
}

inline bool writeAll(std::ofstream& file, const void* data, std::size_t bytes) {
    file.write(reinterpret_cast<const char*>(data), static_cast<std::streamsize>(bytes));
    return file.good();
}

} // namespace detail

//======================================================================
//  write
//======================================================================
inline bool write(const Image& image, const std::string& path) {
    if (image.empty()) {
        log(LOG_ERROR, "bmp::write: refusing to write an empty image");
        return false;
    }

    const bool grayscale = image.mode() == RenderMode::GRAYSCALE;
    const int bitsPerPixel = grayscale ? 8 : 24;
    const int stride = detail::rowStride(image.width(), bitsPerPixel);
    const std::uint32_t imageSize = static_cast<std::uint32_t>(stride) * static_cast<std::uint32_t>(image.height());
    const std::uint32_t paletteSize = grayscale ? 256u * 4u : 0u;

    detail::FileHeader fileHeader{};
    detail::InfoHeader infoHeader{};

    infoHeader.width = image.width();
    infoHeader.height = image.height();
    infoHeader.bitCount = static_cast<std::uint16_t>(bitsPerPixel);
    infoHeader.imageSize = imageSize;
    infoHeader.colorsUsed = grayscale ? 256u : 0u;
    infoHeader.colorsImportant = grayscale ? 256u : 0u;

    fileHeader.dataOffset = static_cast<std::uint32_t>(sizeof(detail::FileHeader) + sizeof(detail::InfoHeader)) + paletteSize;
    fileHeader.fileSize = fileHeader.dataOffset + imageSize;

    std::ofstream file(path, std::ios::binary);
    if (!file.is_open()) {
        log(LOG_ERROR, "bmp::write: cannot open '", path, "' for writing");
        return false;
    }

    if (!detail::writeAll(file, &fileHeader, sizeof(fileHeader)) ||
        !detail::writeAll(file, &infoHeader, sizeof(infoHeader))) {
        log(LOG_ERROR, "bmp::write: failed to write headers to '", path, "'");
        return false;
    }

    if (grayscale) {
        for (int i = 0; i < 256; ++i) {
            const detail::PaletteEntry entry{ static_cast<std::uint8_t>(i), static_cast<std::uint8_t>(i),
                                              static_cast<std::uint8_t>(i), 0 };
            if (!detail::writeAll(file, &entry, sizeof(entry))) {
                log(LOG_ERROR, "bmp::write: failed to write palette to '", path, "'");
                return false;
            }
        }
    }

    std::vector<std::uint8_t> row(static_cast<std::size_t>(stride), 0);

    for (int y = image.height() - 1; y >= 0; --y) {  // BMP rows are stored bottom-up
        const Color* source = image.row(y);
        std::fill(row.begin(), row.end(), std::uint8_t(0));

        if (grayscale) {
            for (int x = 0; x < image.width(); ++x) {
                row[static_cast<std::size_t>(x)] = toGrayscale(source[x]).r;
            }
        } else {
            std::size_t offset = 0;
            for (int x = 0; x < image.width(); ++x) {
                row[offset + 0] = source[x].b;
                row[offset + 1] = source[x].g;
                row[offset + 2] = source[x].r;
                offset += 3;
            }
        }

        if (!detail::writeAll(file, row.data(), row.size())) {
            log(LOG_ERROR, "bmp::write: failed to write row ", y, " to '", path, "'");
            return false;
        }
    }

    file.flush();
    if (!file.good()) {
        log(LOG_ERROR, "bmp::write: stream error while writing '", path, "'");
        return false;
    }

    log(LOG_DEBUG, "bmp::write: saved ", image.width(), "x", image.height(), " (", bitsPerPixel, "bpp) -> ", path);
    return true;
}

//======================================================================
//  read
//======================================================================
inline bool read(const std::string& path, Image& out) {
    std::ifstream file(path, std::ios::binary);
    if (!file.is_open()) {
        log(LOG_ERROR, "bmp::read: cannot open '", path, "'");
        return false;
    }

    detail::FileHeader fileHeader{};
    detail::InfoHeader infoHeader{};

    if (!file.read(reinterpret_cast<char*>(&fileHeader), sizeof(fileHeader)) ||
        !file.read(reinterpret_cast<char*>(&infoHeader), sizeof(infoHeader))) {
        log(LOG_ERROR, "bmp::read: '", path, "' is too short to be a BMP file");
        return false;
    }

    if (fileHeader.type != 0x4D42) {
        log(LOG_ERROR, "bmp::read: '", path, "' is not a BMP file (bad magic)");
        return false;
    }
    if (infoHeader.size < sizeof(detail::InfoHeader)) {
        log(LOG_ERROR, "bmp::read: '", path, "' uses an unsupported (OS/2?) info header: ", infoHeader.size, " bytes");
        return false;
    }
    if (infoHeader.compression != 0) {
        log(LOG_ERROR, "bmp::read: '", path, "' is compressed (compression=", infoHeader.compression,
            "); only BI_RGB is supported");
        return false;
    }

    const int bitsPerPixel = infoHeader.bitCount;
    if (bitsPerPixel != 8 && bitsPerPixel != 24 && bitsPerPixel != 32) {
        log(LOG_ERROR, "bmp::read: '", path, "' has unsupported bit depth ", bitsPerPixel);
        return false;
    }

    const bool topDown = infoHeader.height < 0;
    const int width = static_cast<int>(infoHeader.width);
    const int height = topDown ? -static_cast<int>(infoHeader.height) : static_cast<int>(infoHeader.height);

    if (width <= 0 || height <= 0) {
        log(LOG_ERROR, "bmp::read: '", path, "' has invalid dimensions ", width, "x", height);
        return false;
    }
    if (width > UNI_IMAGE_MAX_DIM || height > UNI_IMAGE_MAX_DIM) {
        log(LOG_ERROR, "bmp::read: '", path, "' is larger than UNI_IMAGE_MAX_DIM (", UNI_IMAGE_MAX_DIM, ")");
        return false;
    }

    const RenderMode mode = (bitsPerPixel == 8) ? RenderMode::GRAYSCALE
                                               : (bitsPerPixel == 32 ? RenderMode::RGBA : RenderMode::RGB);
    Image image(width, height, mode);

    // 8-bit files carry a palette; convert it to grayscale once.
    std::vector<std::uint8_t> grayPalette(256, 0);
    if (bitsPerPixel == 8) {
        const std::uint32_t paletteCount = infoHeader.colorsUsed > 0 ? infoHeader.colorsUsed : 256u;
        std::vector<detail::PaletteEntry> palette(paletteCount);
        if (!file.read(reinterpret_cast<char*>(palette.data()), static_cast<std::streamsize>(palette.size() * sizeof(detail::PaletteEntry)))) {
            log(LOG_ERROR, "bmp::read: '", path, "' has a truncated palette");
            return false;
        }
        for (std::uint32_t i = 0; i < paletteCount && i < 256; ++i) {
            grayPalette[i] = toGrayscale(Color{ palette[i].r, palette[i].g, palette[i].b, 255 }).r;
        }
    }

    file.seekg(static_cast<std::streamoff>(fileHeader.dataOffset), std::ios::beg);
    if (!file.good()) {
        log(LOG_ERROR, "bmp::read: '", path, "' has an invalid pixel data offset");
        return false;
    }

    const int stride = detail::rowStride(width, bitsPerPixel);
    std::vector<std::uint8_t> row(static_cast<std::size_t>(stride), 0);

    for (int stored = 0; stored < height; ++stored) {
        if (!file.read(reinterpret_cast<char*>(row.data()), static_cast<std::streamsize>(row.size()))) {
            log(LOG_ERROR, "bmp::read: '", path, "' ends inside row ", stored);
            return false;
        }

        const int y = topDown ? stored : (height - 1 - stored);

        if (bitsPerPixel == 8) {
            for (int x = 0; x < width; ++x) {
                const std::uint8_t gray = grayPalette[row[static_cast<std::size_t>(x)]];
                image.setRaw(x, y, Color{ gray, gray, gray, 255 });
            }
        } else {
            std::size_t offset = 0;
            const std::size_t step = static_cast<std::size_t>(bitsPerPixel / 8);
            for (int x = 0; x < width; ++x) {
                const Color pixel{ row[offset + 2], row[offset + 1], row[offset + 0],
                                   bitsPerPixel == 32 ? row[offset + 3] : std::uint8_t(255) };
                image.setRaw(x, y, pixel);
                offset += step;
            }
        }
    }

    // A 32-bit BMP usually leaves the alpha byte at 0; treat that as opaque.
    if (bitsPerPixel == 32) {
        bool anyAlpha = false;
        for (const Color& pixel : image.pixels()) {
            if (pixel.a != 0) { anyAlpha = true; break; }
        }
        if (!anyAlpha) image.setMode(RenderMode::RGB);
    }

    out = std::move(image);
    log(LOG_DEBUG, "bmp::read: loaded ", width, "x", height, " (", bitsPerPixel, "bpp) <- ", path);
    return true;
}

} // namespace bmp
} // namespace uni
