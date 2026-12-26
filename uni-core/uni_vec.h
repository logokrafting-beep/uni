#pragma once
//======================================================================
//  uni/uni-core/uni_vec.h -- 2D/3D/4D vectors and the Rect helper
//----------------------------------------------------------------------
//  One templated vector family replaces the four different hand-written
//  vector headers the library used to have:
//
//      old uni-bpm  Vec2{int}  fVec2  dVec2  Vec3{int} ... uint8Vec4
//      old png/sfml Vec2{float} Vec3{float}
//
//  Idiomatic spellings:
//      uni::Vec2f / Vec3f / Vec4f        geometry (float, default)
//      uni::Vec2i / Vec3i / Vec4i        integer pixel/grid coordinates
//      uni::Vec2d / Vec3d / Vec4d        double precision
//      uni::Vec2b / Vec3b / Vec4b        bytes (0..255), handy for color math
//
//  The template itself is uni::Vec2<T> with T defaulting to float, so
//  uni::Vec2<> works too. There is deliberately no bare `Vec2` alias:
//  always say Vec2f or Vec2i, so a pixel coordinate can never silently
//  become a float one.
//======================================================================

#include <cmath>
#include <cstdint>
#include <ostream>
#include <string>
#include <type_traits>

#include "uni_meta.h"

namespace uni {

//======================================================================
//  Vec2
//======================================================================
template <typename T = float>
struct Vec2 {
    T x{};
    T y{};

    constexpr Vec2() = default;
    constexpr Vec2(T vx, T vy) : x(vx), y(vy) {}
    template <typename U>
    constexpr explicit Vec2(const Vec2<U>& o) : x(static_cast<T>(o.x)), y(static_cast<T>(o.y)) {}

    // --- in-place arithmetic ---
    constexpr Vec2& operator+=(const Vec2& o) { x = static_cast<T>(x + o.x); y = static_cast<T>(y + o.y); return *this; }
    constexpr Vec2& operator-=(const Vec2& o) { x = static_cast<T>(x - o.x); y = static_cast<T>(y - o.y); return *this; }
    constexpr Vec2& operator*=(T s) { x = static_cast<T>(x * s); y = static_cast<T>(y * s); return *this; }
    constexpr Vec2& operator/=(T s) { x = static_cast<T>(x / s); y = static_cast<T>(y / s); return *this; }

    constexpr Vec2 operator-() const { return Vec2{ static_cast<T>(-x), static_cast<T>(-y) }; }

    // --- comparison ---
    constexpr bool operator==(const Vec2& o) const { return x == o.x && y == o.y; }
    constexpr bool operator!=(const Vec2& o) const { return !(*this == o); }

    // --- geometry ---
    constexpr T dot(const Vec2& o) const { return static_cast<T>(x * o.x + y * o.y); }
    constexpr T lengthSq() const { return static_cast<T>(x * x + y * y); }
    double length() const { return std::sqrt(static_cast<double>(x * x + y * y)); }
    double distanceTo(const Vec2& o) const { return static_cast<Vec2>(o - *this).length(); }

    /// Unit vector (zero vector is returned unchanged). Floating point only.
    Vec2 normalized() const {
        static_assert(std::is_floating_point<T>::value, "normalized() needs a floating point vector");
        const double len = length();
        if (len <= 0.0) return Vec2{};
        const T inv = static_cast<T>(1.0 / len);
        return Vec2{ static_cast<T>(x * inv), static_cast<T>(y * inv) };
    }
    void normalize() { *this = normalized(); }

    /// Angle of the vector in radians, measured from +X towards +Y.
    double angle() const { return std::atan2(static_cast<double>(y), static_cast<double>(x)); }

    /// Rotated by `radians` (counter-clockwise in a Y-up system).
    Vec2 rotated(double radians) const {
        const double c = std::cos(radians);
        const double s = std::sin(radians);
        return Vec2{ static_cast<T>(x * c - y * s), static_cast<T>(x * s + y * c) };
    }

    /// (-y, x): +90 degrees, same length.
    constexpr Vec2 perpendicular() const { return Vec2{ static_cast<T>(-y), x }; }

    /// Value cast to another scalar type.
    template <typename U>
    constexpr Vec2<U> as() const { return Vec2<U>{ static_cast<U>(x), static_cast<U>(y) }; }

    std::string toString() const { return std::to_string(x) + "/" + std::to_string(y); }
};

//======================================================================
//  Vec3
//======================================================================
template <typename T = float>
struct Vec3 {
    T x{};
    T y{};
    T z{};

    constexpr Vec3() = default;
    constexpr Vec3(T vx, T vy, T vz) : x(vx), y(vy), z(vz) {}
    template <typename U>
    constexpr explicit Vec3(const Vec3<U>& o)
        : x(static_cast<T>(o.x)), y(static_cast<T>(o.y)), z(static_cast<T>(o.z)) {}

    constexpr Vec3& operator+=(const Vec3& o) { x = static_cast<T>(x + o.x); y = static_cast<T>(y + o.y); z = static_cast<T>(z + o.z); return *this; }
    constexpr Vec3& operator-=(const Vec3& o) { x = static_cast<T>(x - o.x); y = static_cast<T>(y - o.y); z = static_cast<T>(z - o.z); return *this; }
    constexpr Vec3& operator*=(T s) { x = static_cast<T>(x * s); y = static_cast<T>(y * s); z = static_cast<T>(z * s); return *this; }
    constexpr Vec3& operator/=(T s) { x = static_cast<T>(x / s); y = static_cast<T>(y / s); z = static_cast<T>(z / s); return *this; }

    constexpr Vec3 operator-() const { return Vec3{ static_cast<T>(-x), static_cast<T>(-y), static_cast<T>(-z) }; }

    constexpr bool operator==(const Vec3& o) const { return x == o.x && y == o.y && z == o.z; }
    constexpr bool operator!=(const Vec3& o) const { return !(*this == o); }

    constexpr T dot(const Vec3& o) const { return static_cast<T>(x * o.x + y * o.y + z * o.z); }
    constexpr Vec3 cross(const Vec3& o) const {
        return Vec3{ static_cast<T>(y * o.z - z * o.y),
                     static_cast<T>(z * o.x - x * o.z),
                     static_cast<T>(x * o.y - y * o.x) };
    }
    constexpr T lengthSq() const { return static_cast<T>(x * x + y * y + z * z); }
    double length() const { return std::sqrt(static_cast<double>(x * x + y * y + z * z)); }

    Vec3 normalized() const {
        static_assert(std::is_floating_point<T>::value, "normalized() needs a floating point vector");
        const double len = length();
        if (len <= 0.0) return Vec3{};
        const T inv = static_cast<T>(1.0 / len);
        return Vec3{ static_cast<T>(x * inv), static_cast<T>(y * inv), static_cast<T>(z * inv) };
    }
    void normalize() { *this = normalized(); }

    template <typename U>
    constexpr Vec3<U> as() const { return Vec3<U>{ static_cast<U>(x), static_cast<U>(y), static_cast<U>(z) }; }

    std::string toString() const {
        return std::to_string(x) + "/" + std::to_string(y) + "/" + std::to_string(z);
    }
};

//======================================================================
//  Vec4
//======================================================================
template <typename T = float>
struct Vec4 {
    T x{};
    T y{};
    T z{};
    T w{};

    constexpr Vec4() = default;
    constexpr Vec4(T vx, T vy, T vz, T vw) : x(vx), y(vy), z(vz), w(vw) {}
    template <typename U>
    constexpr explicit Vec4(const Vec4<U>& o)
        : x(static_cast<T>(o.x)), y(static_cast<T>(o.y)), z(static_cast<T>(o.z)), w(static_cast<T>(o.w)) {}

    constexpr Vec4& operator+=(const Vec4& o) { x = static_cast<T>(x + o.x); y = static_cast<T>(y + o.y); z = static_cast<T>(z + o.z); w = static_cast<T>(w + o.w); return *this; }
    constexpr Vec4& operator-=(const Vec4& o) { x = static_cast<T>(x - o.x); y = static_cast<T>(y - o.y); z = static_cast<T>(z - o.z); w = static_cast<T>(w - o.w); return *this; }
    constexpr Vec4& operator*=(T s) { x = static_cast<T>(x * s); y = static_cast<T>(y * s); z = static_cast<T>(z * s); w = static_cast<T>(w * s); return *this; }
    constexpr Vec4& operator/=(T s) { x = static_cast<T>(x / s); y = static_cast<T>(y / s); z = static_cast<T>(z / s); w = static_cast<T>(w / s); return *this; }

    constexpr bool operator==(const Vec4& o) const { return x == o.x && y == o.y && z == o.z && w == o.w; }
    constexpr bool operator!=(const Vec4& o) const { return !(*this == o); }

    constexpr T dot(const Vec4& o) const { return static_cast<T>(x * o.x + y * o.y + z * o.z + w * o.w); }

    constexpr Vec2<T> xy() const { return Vec2<T>{ x, y }; }
    constexpr Vec3<T> xyz() const { return Vec3<T>{ x, y, z }; }

    template <typename U>
    constexpr Vec4<U> as() const {
        return Vec4<U>{ static_cast<U>(x), static_cast<U>(y), static_cast<U>(z), static_cast<U>(w) };
    }

    std::string toString() const {
        return std::to_string(x) + "/" + std::to_string(y) + "/" + std::to_string(z) + "/" + std::to_string(w);
    }
};

//======================================================================
//  Aliases
//======================================================================
using Vec2f = Vec2<float>;
using Vec2d = Vec2<double>;
using Vec2i = Vec2<int>;
using Vec2u = Vec2<unsigned>;
using Vec2b = Vec2<std::uint8_t>;

using Vec3f = Vec3<float>;
using Vec3d = Vec3<double>;
using Vec3i = Vec3<int>;
using Vec3b = Vec3<std::uint8_t>;

using Vec4f = Vec4<float>;
using Vec4d = Vec4<double>;
using Vec4i = Vec4<int>;
using Vec4b = Vec4<std::uint8_t>;

//======================================================================
//  Free operators (const-correct, so temporaries work)
//======================================================================
template <typename T> constexpr Vec2<T> operator+(Vec2<T> a, const Vec2<T>& b) { return a += b; }
template <typename T> constexpr Vec2<T> operator-(Vec2<T> a, const Vec2<T>& b) { return a -= b; }
template <typename T> constexpr Vec2<T> operator*(Vec2<T> a, T s) { return a *= s; }
template <typename T> constexpr Vec2<T> operator*(T s, Vec2<T> a) { return a *= s; }
template <typename T> constexpr Vec2<T> operator/(Vec2<T> a, T s) { return a /= s; }

template <typename T> constexpr Vec3<T> operator+(Vec3<T> a, const Vec3<T>& b) { return a += b; }
template <typename T> constexpr Vec3<T> operator-(Vec3<T> a, const Vec3<T>& b) { return a -= b; }
template <typename T> constexpr Vec3<T> operator*(Vec3<T> a, T s) { return a *= s; }
template <typename T> constexpr Vec3<T> operator*(T s, Vec3<T> a) { return a *= s; }
template <typename T> constexpr Vec3<T> operator/(Vec3<T> a, T s) { return a /= s; }

template <typename T> constexpr Vec4<T> operator+(Vec4<T> a, const Vec4<T>& b) { return a += b; }
template <typename T> constexpr Vec4<T> operator-(Vec4<T> a, const Vec4<T>& b) { return a -= b; }
template <typename T> constexpr Vec4<T> operator*(Vec4<T> a, T s) { return a *= s; }
template <typename T> constexpr Vec4<T> operator*(T s, Vec4<T> a) { return a *= s; }
template <typename T> constexpr Vec4<T> operator/(Vec4<T> a, T s) { return a /= s; }

//======================================================================
//  Free helpers
//======================================================================
/// Component-wise product (Hadamard): useful for non-uniform scaling.
template <typename T> constexpr Vec2<T> componentMul(const Vec2<T>& a, const Vec2<T>& b) {
    return Vec2<T>{ static_cast<T>(a.x * b.x), static_cast<T>(a.y * b.y) };
}
template <typename T> constexpr Vec3<T> componentMul(const Vec3<T>& a, const Vec3<T>& b) {
    return Vec3<T>{ static_cast<T>(a.x * b.x), static_cast<T>(a.y * b.y), static_cast<T>(a.z * b.z) };
}

template <typename T> constexpr T dot(const Vec2<T>& a, const Vec2<T>& b) { return a.dot(b); }
template <typename T> constexpr T dot(const Vec3<T>& a, const Vec3<T>& b) { return a.dot(b); }
template <typename T> constexpr T dot(const Vec4<T>& a, const Vec4<T>& b) { return a.dot(b); }
template <typename T> constexpr Vec3<T> cross(const Vec3<T>& a, const Vec3<T>& b) { return a.cross(b); }

template <typename T> inline double length(const Vec2<T>& v) { return v.length(); }
template <typename T> inline double length(const Vec3<T>& v) { return v.length(); }
template <typename T> constexpr T lengthSq(const Vec2<T>& v) { return v.lengthSq(); }
template <typename T> constexpr T lengthSq(const Vec3<T>& v) { return v.lengthSq(); }

template <typename T> inline double distance(const Vec2<T>& a, const Vec2<T>& b) { return (b - a).length(); }
template <typename T> inline double distance(const Vec3<T>& a, const Vec3<T>& b) {
    const Vec3<T> d = a - b;
    return d.length();
}

/// Linear interpolation of two vectors, t is not clamped.
template <typename T>
inline Vec2<T> lerp(const Vec2<T>& a, const Vec2<T>& b, float t) {
    return Vec2<T>{ static_cast<T>(a.x + (b.x - a.x) * t),
                    static_cast<T>(a.y + (b.y - a.y) * t) };
}
template <typename T>
inline Vec3<T> lerp(const Vec3<T>& a, const Vec3<T>& b, float t) {
    return Vec3<T>{ static_cast<T>(a.x + (b.x - a.x) * t),
                    static_cast<T>(a.y + (b.y - a.y) * t),
                    static_cast<T>(a.z + (b.z - a.z) * t) };
}

/// Pixel snapping helpers: `floored()`/`rounded()`/`ceiled()` -> integer grid.
inline Vec2i floored(const Vec2f& v) {
    return Vec2i{ static_cast<int>(std::floor(v.x)), static_cast<int>(std::floor(v.y)) };
}
inline Vec2i rounded(const Vec2f& v) {
    return Vec2i{ static_cast<int>(std::lround(v.x)), static_cast<int>(std::lround(v.y)) };
}
inline Vec2i ceiled(const Vec2f& v) {
    return Vec2i{ static_cast<int>(std::ceil(v.x)), static_cast<int>(std::ceil(v.y)) };
}

/// Old spelling kept for the image/drawing code: float -> int pixel.
inline Vec2i toVec2i(const Vec2f& v) { return rounded(v); }

//======================================================================
//  Rect (axis aligned, Y down when used with images)
//======================================================================
struct Rect {
    Vec2f position{};
    Vec2f size{};

    constexpr Rect() = default;
    constexpr Rect(Vec2f pos, Vec2f sz) : position(pos), size(sz) {}
    constexpr Rect(float x, float y, float w, float h) : position{ x, y }, size{ w, h } {}

    constexpr float left() const { return position.x; }
    constexpr float top() const { return position.y; }
    constexpr float right() const { return position.x + size.x; }
    constexpr float bottom() const { return position.y + size.y; }
    constexpr float width() const { return size.x; }
    constexpr float height() const { return size.y; }
    constexpr Vec2f center() const { return Vec2f{ position.x + size.x * 0.5f, position.y + size.y * 0.5f }; }

    constexpr bool empty() const { return size.x <= 0.0f || size.y <= 0.0f; }
    constexpr bool contains(const Vec2f& p) const {
        return p.x >= left() && p.x < right() && p.y >= top() && p.y < bottom();
    }
    constexpr bool intersects(const Rect& o) const {
        return left() < o.right() && o.left() < right() && top() < o.bottom() && o.top() < bottom();
    }
    constexpr Rect intersection(const Rect& o) const {
        const float l = left() > o.left() ? left() : o.left();
        const float t = top() > o.top() ? top() : o.top();
        const float r = right() < o.right() ? right() : o.right();
        const float b = bottom() < o.bottom() ? bottom() : o.bottom();
        if (r <= l || b <= t) return Rect{};
        return Rect{ l, t, r - l, b - t };
    }
    /// Inflated by `amount` on every side (negative shrinks).
    constexpr Rect inflated(float amount) const {
        return Rect{ position.x - amount, position.y - amount, size.x + amount * 2.0f, size.y + amount * 2.0f };
    }
};

//======================================================================
//  Streaming (so vectors can be passed straight to uni::log)
//======================================================================
template <typename T> inline std::ostream& operator<<(std::ostream& os, const Vec2<T>& v) { return os << v.x << '/' << v.y; }
template <typename T> inline std::ostream& operator<<(std::ostream& os, const Vec3<T>& v) { return os << v.x << '/' << v.y << '/' << v.z; }
template <typename T> inline std::ostream& operator<<(std::ostream& os, const Vec4<T>& v) {
    return os << v.x << '/' << v.y << '/' << v.z << '/' << v.w;
}

} // namespace uni
