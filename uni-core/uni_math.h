#pragma once
//======================================================================
//  uni/uni-core/uni_math.h -- scalar math helpers and constants
//----------------------------------------------------------------------
//  Two `unimath.h` files existed:
//      uni-bpm/unimath.h     only `#define uni_PI 3.14159265258` (typo: wrong digits)
//      png/unimath.h         projectPoint() + transformVertex() (3D helpers)
//  Scalar math lives here; the 3D helpers moved to uni-graphics/uni_3d.h,
//  where they can use Vec3f and the camera properly.
//
//  Constants are lower case on purpose. Many C libraries (raylib 4/5,
//  math.h wrappers, ...) define PI / TAU / DEG2RAD as macros, and a macro
//  would rewrite `uni::PI` into nonsense at the call site. `uni::pi`
//  cannot collide with anything.
//
//  The old `uni_PI` macro is gone; use uni::pi.
//======================================================================

#include <cmath>
#include <type_traits>

#include "uni_meta.h"

namespace uni {

//======================================================================
//  Constants
//======================================================================
inline constexpr float pi = 3.14159265358979323846f;
inline constexpr float tau = 2.0f * pi;
inline constexpr float halfPi = 0.5f * pi;
inline constexpr float quarterPi = 0.25f * pi;
inline constexpr float euler = 2.71828182845904523536f;
inline constexpr float sqrt2 = 1.41421356237309504880f;
inline constexpr float degToRad = pi / 180.0f;
inline constexpr float radToDeg = 180.0f / pi;
inline constexpr float epsilon = 1.0e-6f;

//======================================================================
//  Scalar helpers
//======================================================================
template <typename T>
constexpr T clamp(T value, T low, T high) {
    return value < low ? low : (value > high ? high : value);
}

template <typename T>
constexpr T clamp01(T value) {
    return clamp<T>(value, T(0), T(1));
}

/// Scalar linear interpolation (vector overloads live in uni_vec.h).
template <typename T>
constexpr T lerp(T a, T b, float t) {
    return static_cast<T>(a + (b - a) * t);
}

/// Same as lerp(), kept for call sites that want to be explicit about scalars.
template <typename T>
constexpr T lerpValue(T a, T b, float t) {
    return lerp(a, b, t);
}

constexpr float radians(float degrees) { return degrees * degToRad; }
constexpr float degrees(float radians) { return radians * radToDeg; }

constexpr float radians(double degrees) { return static_cast<float>(degrees) * degToRad; }
constexpr float degrees(double radians) { return static_cast<float>(radians) * radToDeg; }

template <typename T>
constexpr int sign(T value) {
    return (T(0) < value) - (value < T(0));
}

template <typename T>
constexpr T square(T value) {
    return static_cast<T>(value * value);
}

constexpr bool approximatelyEqual(float a, float b, float tolerance = epsilon) {
    const float diff = a > b ? a - b : b - a;
    const float scale = (a > b ? a : b);
    const float scaled = scale > 1.0f ? tolerance * scale : tolerance;
    return diff <= scaled;
}

constexpr bool approximatelyEqual(double a, double b, double tolerance = 1.0e-9) {
    const double diff = a > b ? a - b : b - a;
    const double scale = (a > b ? a : b);
    const double scaled = scale > 1.0 ? tolerance * scale : tolerance;
    return diff <= scaled;
}

/// Wrap an angle into [0, 2*pi).
inline float normalizeAngle(float angle) {
    const float wrapped = std::fmod(angle, tau);
    return wrapped < 0.0f ? wrapped + tau : wrapped;
}

/// Hermite interpolation between two edges, result in [0,1].
constexpr float smoothstep(float edge0, float edge1, float x) {
    if (edge0 == edge1) return x < edge0 ? 0.0f : 1.0f;
    float t = (x - edge0) / (edge1 - edge0);
    t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
    return t * t * (3.0f - 2.0f * t);
}

/// Shortest signed difference between two angles, in (-pi, pi].
inline float angleDelta(float from, float to) {
    float d = std::fmod(to - from + pi, tau);
    if (d < 0.0f) d += tau;
    return d - pi;
}

} // namespace uni
