#pragma once
//======================================================================
//  uni/uni-core/uni_meta.h
//  Compile-time configuration, version and feature switches.
//----------------------------------------------------------------------
//  The whole library is header-only and lives in `namespace uni`.
//  Include exactly one umbrella header:
//
//      #include <uni/uni.h>          core (vectors, color, math, log, random, locale)
//      #include <uni/unirender.h>    core + images + codecs + 2D/3D drawing + models
//      #include <uni/unigraphics.h>  core + images + 2D/3D drawing
//      #include <uni/uniimage.h>     core + images + codecs (BMP/FAZE)
//      #include <uni/uni-bmp.h>      the pure-C++ BMP pipeline
//      #include <uni/uni-png.h>      + PNG/JPEG/TGA through stb (add-on)
//      #include <uni/uni-sfml.h>     + SFML 3 window/2D/3D backend
//      #include <uni/uni-raylib.h>   + raylib assets/animation/UI systems
//
//  Requires C++17. No .cpp file is needed unless you want PNG support
//  (see uni/uni-render/uni-image/uni_stb_impl.cpp).
//======================================================================

#define UNI_VERSION_MAJOR 1
#define UNI_VERSION_MINOR 0
#define UNI_VERSION_PATCH 1
#define UNI_VERSION_STRING "v1.0.1"

// --- language level -------------------------------------------------
#if defined(_MSVC_LANG)
#  define UNI_CPLUSPLUS _MSVC_LANG
#else
#  define UNI_CPLUSPLUS __cplusplus
#endif

#if UNI_CPLUSPLUS < 201703L
#  error "uni requires C++17 or newer (/std:c++17, -std=c++17)"
#endif

// --- MSVC: keep narrow literals UTF-8 -------------------------------
// Non-ASCII string literals in the library are written with universal
// character names (\uXXXX), so this only guarantees the execution charset.
#if defined(_MSC_VER)
#  pragma execution_character_set("utf-8")
#endif

// --- logging switches -----------------------------------------------
// UNI_NO_LOG         : compile all log output away (LOG_FAIL still throws)
// UNI_LOG_TIMESTAMP  : prefix every message with [HH:MM:SS.mmm]
// UNI_LOG_THREAD_ID  : prefix every message with the thread id
#if !defined(UNI_NO_LOG)
#  define UNI_NO_LOG 0
#endif

// --- misc switches --------------------------------------------------
// UNI_NO_FILESYSTEM  : never touch the file system (no image/model/asset loading)
// UNI_IMAGE_MAX_DIM  : sanity limit used by all image decoders (default 32768)
#if !defined(UNI_IMAGE_MAX_DIM)
#  define UNI_IMAGE_MAX_DIM 32768
#endif

namespace uni {

/// Library version as a single integer (major*10000 + minor*100 + patch).
inline constexpr int version = UNI_VERSION_MAJOR * 10000 + UNI_VERSION_MINOR * 100 + UNI_VERSION_PATCH;

} // namespace uni
