#pragma once
//======================================================================
//  uni/uni-core/uni_random.h -- random numbers, colors and vectors
//----------------------------------------------------------------------
//  The library used to have two random headers:
//      uni-bpm/unirandom.h    global functions, returned uni::Color
//      png/unirandom.h        global functions, included SFML only to
//                             return sf::Color (and asked for 0..256,
//                             one past the end of the byte range)
//  Now: one header, no render dependency, everything in namespace uni.
//
//  Old -> new:
//      randomInt(min,max)   -> uni::randomInt(min, max)      (inclusive)
//      randomColor()        -> uni::randomColor()            (opaque now!)
//                              uni::randomColorWithAlpha()  (old behaviour)
//======================================================================

#include <algorithm>
#include <cstdint>
#include <random>
#include <utility>
#include <vector>

#include "uni_color.h"
#include "uni_math.h"
#include "uni_meta.h"
#include "uni_vec.h"

namespace uni {

/// One thread-local Mersenne Twister, seeded once from std::random_device.
inline std::mt19937& randomEngine() {
    static thread_local std::mt19937 engine{ std::random_device{}() };
    return engine;
}

/// Reseed deterministically (reproducible tests / worlds).
inline void randomSeed(std::uint32_t seed) { randomEngine().seed(seed); }

/// Reseed from the system entropy source.
inline void randomSeed() { randomEngine().seed(std::random_device{}()); }

/// Inclusive integer range; arguments may be given in any order.
inline int randomInt(int min, int max) {
    if (max < min) std::swap(min, max);
    std::uniform_int_distribution<int> dist(min, max);
    return dist(randomEngine());
}

/// Uniform integer over the full positive int range.
inline int randomNum() { return randomInt(0, 2147483647); }

/// True with probability `p` (clamped to [0,1]).
inline bool randomBool(float p = 0.5f) {
    std::bernoulli_distribution dist(static_cast<double>(clamp(p, 0.0f, 1.0f)));
    return dist(randomEngine());
}

/// Uniform float in [min, max).
inline float randomFloat(float min = 0.0f, float max = 1.0f) {
    if (max < min) std::swap(min, max);
    std::uniform_real_distribution<float> dist(min, max);
    return dist(randomEngine());
}

/// Uniform double in [min, max).
inline double randomDouble(double min = 0.0, double max = 1.0) {
    if (max < min) std::swap(min, max);
    std::uniform_real_distribution<double> dist(min, max);
    return dist(randomEngine());
}

/// Random color with the given alpha (default: fully opaque).
inline Color randomColor(std::uint8_t alpha = 255) {
    return Color{ static_cast<std::uint8_t>(randomInt(0, 255)),
                  static_cast<std::uint8_t>(randomInt(0, 255)),
                  static_cast<std::uint8_t>(randomInt(0, 255)),
                  alpha };
}

/// Random color including a random alpha channel (old randomColor()).
inline Color randomColorWithAlpha() { return randomColor(static_cast<std::uint8_t>(randomInt(0, 255))); }

/// Random element of a vector. Returns a value-initialized T when empty.
template <typename T>
inline T randomChoice(const std::vector<T>& values) {
    if (values.empty()) return T{};
    return values[static_cast<std::size_t>(randomInt(0, static_cast<int>(values.size()) - 1))];
}

/// In-place Fisher-Yates shuffle.
template <typename T>
inline void shuffle(std::vector<T>& values) {
    std::shuffle(values.begin(), values.end(), randomEngine());
}

inline Vec2i randomVec2i(Vec2i min, Vec2i max) {
    return Vec2i{ randomInt(min.x, max.x), randomInt(min.y, max.y) };
}
inline Vec2f randomVec2f(Vec2f min, Vec2f max) {
    return Vec2f{ randomFloat(min.x, max.x), randomFloat(min.y, max.y) };
}
inline Vec3i randomVec3i(Vec3i min, Vec3i max) {
    return Vec3i{ randomInt(min.x, max.x), randomInt(min.y, max.y), randomInt(min.z, max.z) };
}
inline Vec3f randomVec3f(Vec3f min, Vec3f max) {
    return Vec3f{ randomFloat(min.x, max.x), randomFloat(min.y, max.y), randomFloat(min.z, max.z) };
}
inline Vec4i randomVec4i(Vec4i min, Vec4i max) {
    return Vec4i{ randomInt(min.x, max.x), randomInt(min.y, max.y), randomInt(min.z, max.z), randomInt(min.w, max.w) };
}
inline Vec4f randomVec4f(Vec4f min, Vec4f max) {
    return Vec4f{ randomFloat(min.x, max.x), randomFloat(min.y, max.y), randomFloat(min.z, max.z),
                  randomFloat(min.w, max.w) };
}

/// A random point inside a rectangle.
inline Vec2f randomPoint(const Rect& rect) {
    return Vec2f{ randomFloat(rect.left(), rect.right()), randomFloat(rect.top(), rect.bottom()) };
}

//======================================================================
//  Backwards compatible spellings (deprecated)
//======================================================================
inline Vec2i randomVec2(Vec2i min, Vec2i max) { return randomVec2i(min, max); }
inline Vec3i randomVec3(Vec3i min, Vec3i max) { return randomVec3i(min, max); }
inline Vec4i randomVec4(Vec4i min, Vec4i max) { return randomVec4i(min, max); }

} // namespace uni
