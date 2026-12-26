#pragma once
//======================================================================
//  uni/uni-render/uni-image/uni_faze.h -- the library's own image format
//----------------------------------------------------------------------
//  "Faze" is a tiny lossless RGB(A) text format with delta + run-length
//  coding. It came from uni-bpm/unicompress.h and had three problems:
//    * the writer never emitted a magic number, so nothing could tell a
//      Faze file from random text
//    * the first pixel was written as "r/g/b" but the reader only accepted
//      letter-prefixed channels, so the first pixel always decoded as black
//    * faze()/fazeLoad() were non-inline free functions in a header
//  This version introduces the "FAZE1 <w>:<h>:<channels>;" header, keeps
//  reading files without it (including the letter-less first pixel), and
//  supports the alpha channel for RenderMode::RGBA.
//
//  Grammar (whitespace is ignored):
//      header   := "FAZE1" W ":" H ":" C ";"
//      payload  := item*
//      item     := run | pixel | "|"
//      run      := "[" N "]" ";"          N pixels identical to the previous one
//      pixel    := channel ("/" channel)* ";"
//      channel  := ("R"|"G"|"B"|"A") value
//      value    := ["+"|"-"] digits       signed value = delta, unsigned = absolute
//
//  Old -> new:
//      faze(frame, name)         -> image.saveFaze(name) / uni::faze::write(image, name)
//      fazeLoad(name)            -> uni::Image::load(name) / uni::faze::read(name, out)
//======================================================================

#include <cstdint>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#include "uni_image.h"  // no-op when this header is reached from uni_image.h

namespace uni {
namespace faze {

namespace detail {

inline bool parseSigned(std::string_view text, std::size_t& index, int& value) {
    std::size_t i = index;
    int sign = 1;
    if (i < text.size() && (text[i] == '+' || text[i] == '-')) {
        sign = (text[i] == '-') ? -1 : 1;
        ++i;
    }
    if (i >= text.size() || text[i] < '0' || text[i] > '9') return false;

    long long number = 0;
    while (i < text.size() && text[i] >= '0' && text[i] <= '9') {
        number = number * 10 + (text[i] - '0');
        if (number > 100000000) return false;
        ++i;
    }
    value = static_cast<int>(number) * sign;
    index = i;
    return true;
}

inline void writeChannel(std::ostream& out, char name, int value, int previous, bool forceAbsolute) {
    const int delta = value - previous;
    if (forceAbsolute || delta > 127 || delta < -127) {
        out << name << value << '/';
    } else if (delta != 0) {
        out << name << (delta > 0 ? "+" : "") << delta << '/';
    }
}

} // namespace detail

//======================================================================
//  write
//======================================================================
inline bool write(const Image& image, const std::string& path) {
    if (image.empty()) {
        log(LOG_ERROR, "faze::write: refusing to write an empty image");
        return false;
    }

    std::ofstream file(path, std::ios::binary);
    if (!file.is_open()) {
        log(LOG_ERROR, "faze::write: cannot open '", path, "' for writing");
        return false;
    }

    const int width = image.width();
    const int height = image.height();
    const int channels = static_cast<int>(image.channels());

    file << "FAZE1 " << width << ':' << height << ':' << channels << ';';

    Color previous{ 0, 0, 0, 0 };
    bool firstPixel = true;

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const Color pixel = image.at(x, y);

            // Run of identical pixels inside this row (the first pixel cannot be a run).
            if (!firstPixel && pixel == previous) {
                int run = 1;
                while (x + run < width && image.at(x + run, y) == previous) ++run;
                file << '[' << run << "];";
                x += run - 1;
                continue;
            }

            const bool absolute = firstPixel;
            std::ostringstream token;
            detail::writeChannel(token, 'R', pixel.r, previous.r, absolute);
            detail::writeChannel(token, 'G', pixel.g, previous.g, absolute);
            detail::writeChannel(token, 'B', pixel.b, previous.b, absolute);
            if (channels == 4) {
                detail::writeChannel(token, 'A', pixel.a, previous.a, absolute);
            }

            std::string text = token.str();
            if (!text.empty()) text.pop_back();  // drop the trailing '/'
            file << text << ';';

            previous = pixel;
            firstPixel = false;
        }
        file << '|';
    }

    file.flush();
    if (!file.good()) {
        log(LOG_ERROR, "faze::write: stream error while writing '", path, "'");
        return false;
    }

    log(LOG_DEBUG, "faze::write: saved ", width, "x", height, " (", channels, "ch) -> ", path);
    return true;
}

//======================================================================
//  read
//======================================================================
inline bool read(const std::string& path, Image& out) {
    std::ifstream file(path, std::ios::binary);
    if (!file.is_open()) {
        log(LOG_ERROR, "faze::read: cannot open '", path, "'");
        return false;
    }

    std::ostringstream buffer;
    buffer << file.rdbuf();
    const std::string data = buffer.str();
    if (data.empty()) {
        log(LOG_ERROR, "faze::read: '", path, "' is empty");
        return false;
    }

    std::size_t cursor = 0;

    // --- header ---
    bool v1 = false;
    if (data.compare(0, 5, "FAZE1") == 0) {
        v1 = true;
        cursor = 5;
    }
    while (cursor < data.size() && (data[cursor] == ' ' || data[cursor] == '\t')) ++cursor;

    int width = 0;
    int height = 0;
    int channels = 3;

    auto expect = [&](char expected) {
        while (cursor < data.size() && (data[cursor] == ' ' || data[cursor] == '\t')) ++cursor;
        if (cursor >= data.size() || data[cursor] != expected) return false;
        ++cursor;
        return true;
    };

    if (!detail::parseSigned(data, cursor, width)) {
        log(LOG_ERROR, "faze::read: '", path, "' has a bad width in the header");
        return false;
    }
    if (!expect(':') || !detail::parseSigned(data, cursor, height)) {
        log(LOG_ERROR, "faze::read: '", path, "' has a bad height in the header");
        return false;
    }
    if (v1) {
        if (!expect(':') || !detail::parseSigned(data, cursor, channels)) {
            log(LOG_ERROR, "faze::read: '", path, "' has a bad channel count in the header");
            return false;
        }
        if (channels != 1 && channels != 3 && channels != 4) {
            log(LOG_ERROR, "faze::read: '", path, "' declares ", channels, " channels (expected 1, 3 or 4)");
            return false;
        }
    }
    if (!expect(';')) {
        log(LOG_ERROR, "faze::read: '", path, "' header is not terminated by ';'");
        return false;
    }
    if (width <= 0 || height <= 0) {
        log(LOG_ERROR, "faze::read: '", path, "' has invalid dimensions ", width, "x", height);
        return false;
    }
    if (width > UNI_IMAGE_MAX_DIM || height > UNI_IMAGE_MAX_DIM) {
        log(LOG_ERROR, "faze::read: '", path, "' is larger than UNI_IMAGE_MAX_DIM (", UNI_IMAGE_MAX_DIM, ")");
        return false;
    }

    Image image(width, height, (channels == 1) ? RenderMode::GRAYSCALE
                                               : (channels == 4 ? RenderMode::RGBA : RenderMode::RGB));

    Color previous{ 0, 0, 0, 255 };
    int x = 0;
    int y = 0;
    std::string token;

    auto put = [&]() {
        image.setRaw(x, y, previous);
        ++x;
    };

    auto applyToken = [&](const std::string& text) {
        if (text.empty()) {  // legacy: an empty token means "same pixel again"
            put();
            return;
        }

        if (text.front() == '[' && text.back() == ']') {
            std::size_t index = 1;
            int count = 0;
            if (!detail::parseSigned(std::string_view(text).substr(0, text.size() - 1), index, count) || count < 0) {
                count = 1;
            }
            for (int i = 0; i < count; ++i) put();
            return;
        }

        // Letter-prefixed channels, or (legacy) bare "r/g/b" numbers.
        bool letterless = text.find_first_of("RGBA") == std::string::npos;
        std::size_t position = 0;
        int channelIndex = 0;

        while (position < text.size()) {
            std::size_t slash = text.find('/', position);
            const std::string part = text.substr(position, slash == std::string::npos ? std::string::npos : slash - position);

            if (!part.empty()) {
                char name = letterless ? static_cast<char>("RGBA"[channelIndex < 4 ? channelIndex : 3]) : part[0];
                const std::string number = letterless ? part : part.substr(1);
                const bool isDelta = !letterless && !number.empty() && (number[0] == '+' || number[0] == '-');

                int value = 0;
                std::size_t numberCursor = 0;
                if (!detail::parseSigned(number, numberCursor, value)) {
                    position = (slash == std::string::npos) ? text.size() : slash + 1;
                    ++channelIndex;
                    continue;
                }

                std::uint8_t* target = nullptr;
                switch (name) {
                case 'R': target = &previous.r; break;
                case 'G': target = &previous.g; break;
                case 'B': target = &previous.b; break;
                case 'A': target = &previous.a; break;
                default: break;
                }

                if (target != nullptr) {
                    const int base = isDelta ? static_cast<int>(*target) : 0;
                    const int result = clamp(base + value, 0, 255);
                    *target = static_cast<std::uint8_t>(result);
                }
                if (letterless) ++channelIndex;
            }

            if (slash == std::string::npos) break;
            position = slash + 1;
        }

        put();
    };

    for (std::size_t i = cursor; i < data.size(); ++i) {
        const char c = data[i];

        if (c == ';') {
            if (!token.empty()) applyToken(token);
            token.clear();
        } else if (c == '|') {
            x = 0;
            ++y;
            token.clear();
            if (y >= height) break;
        } else if (c == '\n' || c == '\r' || c == ' ' || c == '\t') {
            continue;
        } else {
            token.push_back(c);
        }
    }

    // A file that ends without a trailing ';' still has one pending pixel.
    if (!token.empty()) applyToken(token);

    out = std::move(image);
    log(LOG_DEBUG, "faze::read: loaded ", width, "x", height, " (", channels, "ch) <- ", path);
    return true;
}

} // namespace faze
} // namespace uni
