#pragma once
//======================================================================
//  uni/uni-core/uni_locale.h -- UTF-8, alphabets and console code page
//----------------------------------------------------------------------
//  Behaviour kept from the original uni-core/uni_locale.h, cleaned up:
//    * no more EN_ALPHABET(int) / RU_ALPHABET(int) macros (they shadowed
//      the `int` keyword and only worked with a literal index)
//    * no stray <Windows.h> pollution: the header now includes the small
//      <windows.h> only when it actually has to touch the console
//    * Cyrillic code points are written as numeric constants, so the
//      header compiles identically no matter what source code page the
//      compiler assumes (the old file relied on UTF-8 source encoding)
//    * isLetter() no longer treats '-' as a letter; isNameChar() does
//
//  Old -> new:
//      EN_ALPHABET(i)        -> uni::EN_ALPHABET[i]  (const char*)
//      initLocate()          -> uni::initLocale()
//      clear(word)           -> uni::filterName(word)
//======================================================================

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <string_view>

#include "uni_meta.h"

// <windows.h> is pulled in only when it cannot hurt: some libraries (raylib
// is the classic case) declare CloseWindow()/ShowCursor() themselves and
// then clash with winuser.h. Define UNI_NO_WINDOWS_H to keep this header
// free of <windows.h>; initLocale() then falls back to `chcp 65001`.
#if defined(_WIN32) && !defined(UNI_NO_WINDOWS_H)
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  include <windows.h>
#endif

namespace uni {

//======================================================================
//  Code points (no non-ASCII source characters involved)
//======================================================================
inline constexpr char32_t CYR_A = 0x0410;   ///< А
inline constexpr char32_t CYR_YA = 0x042F;  ///< Я
inline constexpr char32_t CYR_a = 0x0430;   ///< а
inline constexpr char32_t CYR_ya = 0x044F;  ///< я
inline constexpr char32_t CYR_YO = 0x0401;  ///< Ё
inline constexpr char32_t CYR_yo = 0x0451;  ///< ё

//======================================================================
//  Alphabets
//======================================================================
/// Latin uppercase letters A..Z, one UTF-8 string each.
inline constexpr const char* EN_ALPHABET[26] = {
    "A", "B", "C", "D", "E", "F", "G", "H", "I", "J", "K", "L", "M",
    "N", "O", "P", "Q", "R", "S", "T", "U", "V", "W", "X", "Y", "Z"
};

/// Russian uppercase alphabet, А..Я with Ё in its dictionary position.
/// Written as explicit UTF-8 bytes so the header compiles the same way no
/// matter which source/execution code page the compiler assumes (MSVC warns
/// C4566 for \uXXXX escapes in narrow literals, and a /utf-8 flag should not
/// be a prerequisite for including a header).
inline constexpr const char* RU_ALPHABET[33] = {
    "\xD0\x90",  // А
    "\xD0\x91",  // Б
    "\xD0\x92",  // В
    "\xD0\x93",  // Г
    "\xD0\x94",  // Д
    "\xD0\x95",  // Е
    "\xD0\x81",  // Ё
    "\xD0\x96",  // Ж
    "\xD0\x97",  // З
    "\xD0\x98",  // И
    "\xD0\x99",  // Й
    "\xD0\x9A",  // К
    "\xD0\x9B",  // Л
    "\xD0\x9C",  // М
    "\xD0\x9D",  // Н
    "\xD0\x9E",  // О
    "\xD0\x9F",  // П
    "\xD0\xA0",  // Р
    "\xD0\xA1",  // С
    "\xD0\xA2",  // Т
    "\xD0\xA3",  // У
    "\xD0\xA4",  // Ф
    "\xD0\xA5",  // Х
    "\xD0\xA6",  // Ц
    "\xD0\xA7",  // Ч
    "\xD0\xA8",  // Ш
    "\xD0\xA9",  // Щ
    "\xD0\xAA",  // Ъ
    "\xD0\xAB",  // Ы
    "\xD0\xAC",  // Ь
    "\xD0\xAD",  // Э
    "\xD0\xAE",  // Ю
    "\xD0\xAF"   // Я
};

//======================================================================
//  Console
//======================================================================
/// Switch the Windows console to UTF-8 so Russian text prints correctly.
/// On other platforms UTF-8 already is the default and this does nothing.
inline void initLocale() {
#if defined(_WIN32) && !defined(UNI_NO_WINDOWS_H)
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#elif defined(_WIN32)
    // Without <windows.h> the console can still be switched through chcp.
    std::system("chcp 65001 > NUL");
#endif
}

/// Old spelling.
inline void initLocate() { initLocale(); }

//======================================================================
//  UTF-8 codec
//======================================================================
/// Decode one code point starting at `index`.
/// Returns the number of bytes consumed, or 0 when the input is invalid.
inline std::size_t decodeUtf8(std::string_view text, std::size_t index, char32_t& codePoint) {
    if (index >= text.size()) return 0;

    const auto byte = [&](std::size_t i) {
        return static_cast<unsigned char>(text[i]);
    };
    const unsigned char first = byte(index);

    if (first < 0x80) {
        codePoint = first;
        return 1;
    }
    if ((first >> 5) == 0x06 && index + 1 < text.size()) {
        codePoint = ((first & 0x1Fu) << 6) | (byte(index + 1) & 0x3Fu);
        return 2;
    }
    if ((first >> 4) == 0x0E && index + 2 < text.size()) {
        codePoint = ((first & 0x0Fu) << 12) | ((byte(index + 1) & 0x3Fu) << 6) | (byte(index + 2) & 0x3Fu);
        return 3;
    }
    if ((first >> 3) == 0x1E && index + 3 < text.size()) {
        codePoint = ((first & 0x07u) << 18) | ((byte(index + 1) & 0x3Fu) << 12) |
                    ((byte(index + 2) & 0x3Fu) << 6) | (byte(index + 3) & 0x3Fu);
        return 4;
    }
    return 0;
}

/// Same, for a std::string (kept because that was the original signature).
inline std::size_t decodeUtf8(const std::string& text, std::size_t index, char32_t& codePoint) {
    return decodeUtf8(std::string_view(text), index, codePoint);
}

/// Append the UTF-8 encoding of `codePoint` to `out`.
inline void encodeUtf8(char32_t codePoint, std::string& out) {
    if (codePoint < 0x80) {
        out += static_cast<char>(codePoint);
    } else if (codePoint < 0x800) {
        out += static_cast<char>(0xC0 | (codePoint >> 6));
        out += static_cast<char>(0x80 | (codePoint & 0x3F));
    } else if (codePoint < 0x10000) {
        out += static_cast<char>(0xE0 | (codePoint >> 12));
        out += static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F));
        out += static_cast<char>(0x80 | (codePoint & 0x3F));
    } else {
        out += static_cast<char>(0xF0 | (codePoint >> 18));
        out += static_cast<char>(0x80 | ((codePoint >> 12) & 0x3F));
        out += static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F));
        out += static_cast<char>(0x80 | (codePoint & 0x3F));
    }
}

/// UTF-8 encoding of one code point.
inline std::string encodeUtf8(char32_t codePoint) {
    std::string out;
    out.reserve(4);
    encodeUtf8(codePoint, out);
    return out;
}

/// Number of code points (not bytes). Invalid bytes count as one character each.
inline std::size_t utf8Length(const std::string& text) {
    std::size_t count = 0;
    std::size_t i = 0;
    while (i < text.size()) {
        char32_t cp = 0;
        const std::size_t len = decodeUtf8(text, i, cp);
        i += (len == 0 ? 1 : len);
        ++count;
    }
    return count;
}

//======================================================================
//  Character classification
//======================================================================
inline bool isAsciiLetter(char32_t c) {
    return (c >= U'A' && c <= U'Z') || (c >= U'a' && c <= U'z');
}

inline bool isCyrillicLetter(char32_t c) {
    return (c >= CYR_A && c <= CYR_ya) || c == CYR_YO || c == CYR_yo;
}

/// Latin or Cyrillic letter (no punctuation).
inline bool isLetter(char32_t c) { return isAsciiLetter(c) || isCyrillicLetter(c); }

/// Characters allowed in a word/identifier: letters, '-' and '_'.
inline bool isNameChar(char32_t c) { return isLetter(c) || c == U'-' || c == U'_'; }

//======================================================================
//  Case conversion (Latin + Cyrillic, both cases)
//======================================================================
inline char32_t toLower(char32_t c) {
    if (c >= U'A' && c <= U'Z') return static_cast<char32_t>(c + 0x20);
    if (c >= CYR_A && c <= CYR_YA) return static_cast<char32_t>(c + 0x20);
    if (c == CYR_YO) return CYR_yo;
    return c;
}

inline char32_t toUpper(char32_t c) {
    if (c >= U'a' && c <= U'z') return static_cast<char32_t>(c - 0x20);
    if (c >= CYR_a && c <= CYR_ya) return static_cast<char32_t>(c - 0x20);
    if (c == CYR_yo) return CYR_YO;
    return c;
}

inline std::string toLower(std::string_view text) {
    std::string out;
    out.reserve(text.size());
    std::size_t i = 0;
    while (i < text.size()) {
        char32_t cp = 0;
        const std::size_t len = decodeUtf8(text, i, cp);
        if (len == 0) {
            out += text[i];
            ++i;
            continue;
        }
        encodeUtf8(toLower(cp), out);
        i += len;
    }
    return out;
}

inline std::string toUpper(std::string_view text) {
    std::string out;
    out.reserve(text.size());
    std::size_t i = 0;
    while (i < text.size()) {
        char32_t cp = 0;
        const std::size_t len = decodeUtf8(text, i, cp);
        if (len == 0) {
            out += text[i];
            ++i;
            continue;
        }
        encodeUtf8(toUpper(cp), out);
        i += len;
    }
    return out;
}

/// Keep only name characters (letters, '-' and '_'), drop everything else.
inline std::string filterName(std::string_view text) {
    std::string out;
    out.reserve(text.size());
    std::size_t i = 0;
    while (i < text.size()) {
        char32_t cp = 0;
        const std::size_t len = decodeUtf8(text, i, cp);
        if (len == 0) {
            ++i;
            continue;
        }
        if (isNameChar(cp)) encodeUtf8(cp, out);
        i += len;
    }
    return out;
}

/// Old spelling of filterName().
inline std::string clear(std::string_view text) { return filterName(text); }

} // namespace uni
