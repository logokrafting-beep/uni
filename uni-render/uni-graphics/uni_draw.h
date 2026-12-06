#pragma once
//======================================================================
//  uni/uni-render/uni-graphics/uni_draw.h -- 2D/3D rasterizer for uni::Image
//----------------------------------------------------------------------
//  Merges the two drawing APIs the library had:
//      uni-bpm/unigraphics.h   drawPixel/drawLine/drawFillTriangle/
//                              drawFillRectangle/drawFillCircle/
//                              drawFillRectangleRounded/drawPreview
//      sfml/unifunctions.h      drawPixel/drawLine/drawTriangle over
//                              sf::VertexArray (that one now lives in
//                              uni-render/uni-sfml/uni_sfml_draw.h)
//  Everything here draws into a uni::Image and works without any window,
//  so images can be produced on a server or in a unit test.
//
//  Fixed during the merge:
//      * drawFillTriangle() clipped against width() instead of height()
//      * drawFillRectangle() built a rectangle from two triangles with a
//        duplicated/crossed vertex
//      * the rounded rectangle used pow(x,n)+pow(y,n) with magic 0.4/0.5
//        constants; a real corner radius is used now
//
//  Old -> new (all inside namespace uni::draw, target image first):
//      drawPixel(pos, frame, color)              -> draw::pixel(frame, pos, color)
//      drawLine(a, b, frame, color)              -> draw::line(frame, a, b, color)
//      drawFillTriangle(a,b,c, frame, color)     -> draw::triangleFilled(frame, a, b, c, color)
//      drawFillRectangle(pos,w,h, frame, color)  -> draw::rectFilled(frame, Rect{pos,{w,h}}, color)
//      drawFillCircle(pos, r, frame, color)      -> draw::circleFilled(frame, pos, r, color)
//      drawFillRectangleRounded(...)             -> draw::rectRoundedFilled(frame, rect, radius, color)
//      drawPreview(count, frame)                 -> draw::preview(frame, count)
//======================================================================

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

#include "../../uni-core/uni_color.h"
#include "../../uni-core/uni_log.h"
#include "../../uni-core/uni_math.h"
#include "../../uni-core/uni_vec.h"
#include "../uni-image/uni_image.h"
#include "uni_3d.h"

namespace uni {
namespace draw {

//======================================================================
//  Pixels and lines
//======================================================================
inline void pixel(Image& target, const Vec2i& position, const Color& color) {
    target.set(position, color);
}

inline void pixel(Image& target, int x, int y, const Color& color) {
    target.set(x, y, color);
}

/// Integer Bresenham line, endpoints are rounded to the pixel grid.
inline void line(Image& target, const Vec2f& from, const Vec2f& to, const Color& color) {
    int x0 = static_cast<int>(std::lround(from.x));
    int y0 = static_cast<int>(std::lround(from.y));
    const int x1 = static_cast<int>(std::lround(to.x));
    const int y1 = static_cast<int>(std::lround(to.y));

    const int dx = std::abs(x1 - x0);
    const int dy = -std::abs(y1 - y0);
    const int stepX = x0 < x1 ? 1 : -1;
    const int stepY = y0 < y1 ? 1 : -1;
    int error = dx + dy;

    for (;;) {
        target.set(x0, y0, color);
        if (x0 == x1 && y0 == y1) break;
        const int doubled = 2 * error;
        if (doubled >= dy) {
            error += dy;
            x0 += stepX;
        }
        if (doubled <= dx) {
            error += dx;
            y0 += stepY;
        }
    }
}

inline void line(Image& target, int x0, int y0, int x1, int y1, const Color& color) {
    line(target, Vec2f{ static_cast<float>(x0), static_cast<float>(y0) },
         Vec2f{ static_cast<float>(x1), static_cast<float>(y1) }, color);
}

//======================================================================
//  Triangles
//======================================================================
namespace detail {

/// X coordinate of the segment p..q at scanline y.
inline float interpolateX(const Vec2f& p, const Vec2f& q, float y) {
    if (p.y == q.y) return p.x;
    return p.x + (q.x - p.x) * (y - p.y) / (q.y - p.y);
}

} // namespace detail

/// Filled triangle (scanline, works for any winding, clipped to the canvas).
inline void triangleFilled(Image& target, Vec2f a, Vec2f b, Vec2f c, const Color& color) {
    if (a.y > b.y) std::swap(a, b);
    if (a.y > c.y) std::swap(a, c);
    if (b.y > c.y) std::swap(b, c);

    const int firstRow = std::max(0, static_cast<int>(std::ceil(a.y)));
    const int lastRow = std::min(target.height() - 1, static_cast<int>(std::floor(c.y)));
    if (firstRow > lastRow) return;

    for (int y = firstRow; y <= lastRow; ++y) {
        const float rowY = static_cast<float>(y);
        const float left = detail::interpolateX(a, c, rowY);
        const float right = (rowY < b.y) ? detail::interpolateX(a, b, rowY) : detail::interpolateX(b, c, rowY);

        int x0 = static_cast<int>(std::ceil(std::min(left, right)));
        int x1 = static_cast<int>(std::floor(std::max(left, right)));
        if (x0 < 0) x0 = 0;
        if (x1 >= target.width()) x1 = target.width() - 1;
        if (x0 > x1) continue;

        target.fillRect(x0, y, x1 - x0 + 1, 1, color);
    }
}

/// Triangle outline.
inline void triangleOutline(Image& target, const Vec2f& a, const Vec2f& b, const Vec2f& c, const Color& color) {
    line(target, a, b, color);
    line(target, b, c, color);
    line(target, c, a, color);
}

//======================================================================
//  Rectangles
//======================================================================
inline void rectFilled(Image& target, const Rect& rect, const Color& color) {
    target.fillRect(static_cast<int>(std::floor(rect.left())), static_cast<int>(std::floor(rect.top())),
                    static_cast<int>(std::ceil(rect.width())), static_cast<int>(std::ceil(rect.height())), color);
}

inline void rectOutline(Image& target, const Rect& rect, const Color& color) {
    const float x0 = rect.left();
    const float y0 = rect.top();
    const float x1 = rect.right() - 1.0f;
    const float y1 = rect.bottom() - 1.0f;
    line(target, Vec2f{ x0, y0 }, Vec2f{ x1, y0 }, color);
    line(target, Vec2f{ x1, y0 }, Vec2f{ x1, y1 }, color);
    line(target, Vec2f{ x1, y1 }, Vec2f{ x0, y1 }, color);
    line(target, Vec2f{ x0, y1 }, Vec2f{ x0, y0 }, color);
}

/// Signed distance to a rounded box, negative inside. Used by both rounded helpers.
inline float roundedRectDistance(const Vec2f& point, const Rect& rect, float radius) {
    const float halfWidth = rect.width() * 0.5f;
    const float halfHeight = rect.height() * 0.5f;
    const float r = clamp(radius, 0.0f, std::min(halfWidth, halfHeight));
    const Vec2f center = rect.center();

    const float qx = std::fabs(point.x - center.x) - (halfWidth - r);
    const float qy = std::fabs(point.y - center.y) - (halfHeight - r);

    const float outsideX = std::max(qx, 0.0f);
    const float outsideY = std::max(qy, 0.0f);
    return std::sqrt(outsideX * outsideX + outsideY * outsideY) + std::min(std::max(qx, qy), 0.0f) - r;
}

inline void rectRoundedFilled(Image& target, const Rect& rect, float radius, const Color& color) {
    if (rect.empty()) return;

    const int x0 = std::max(0, static_cast<int>(std::floor(rect.left())));
    const int y0 = std::max(0, static_cast<int>(std::floor(rect.top())));
    const int x1 = std::min(target.width() - 1, static_cast<int>(std::ceil(rect.right())));
    const int y1 = std::min(target.height() - 1, static_cast<int>(std::ceil(rect.bottom())));

    for (int y = y0; y <= y1; ++y) {
        for (int x = x0; x <= x1; ++x) {
            if (roundedRectDistance(Vec2f{ static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f }, rect, radius) <= 0.0f) {
                target.set(x, y, color);
            }
        }
    }
}

inline void rectRoundedOutline(Image& target, const Rect& rect, float radius, const Color& color) {
    if (rect.empty()) return;

    const int x0 = std::max(0, static_cast<int>(std::floor(rect.left())) - 1);
    const int y0 = std::max(0, static_cast<int>(std::floor(rect.top())) - 1);
    const int x1 = std::min(target.width() - 1, static_cast<int>(std::ceil(rect.right())) + 1);
    const int y1 = std::min(target.height() - 1, static_cast<int>(std::ceil(rect.bottom())) + 1);

    for (int y = y0; y <= y1; ++y) {
        for (int x = x0; x <= x1; ++x) {
            const float distance =
                roundedRectDistance(Vec2f{ static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f }, rect, radius);
            if (std::fabs(distance) <= 0.5f) target.set(x, y, color);
        }
    }
}

//======================================================================
//  Circles
//======================================================================
inline void circleFilled(Image& target, const Vec2f& center, float radius, const Color& color) {
    if (radius <= 0.0f) return;

    const int firstRow = std::max(0, static_cast<int>(std::floor(center.y - radius)));
    const int lastRow = std::min(target.height() - 1, static_cast<int>(std::ceil(center.y + radius)));

    for (int y = firstRow; y <= lastRow; ++y) {
        const float dy = (static_cast<float>(y) + 0.5f) - center.y;
        const float inside = radius * radius - dy * dy;
        if (inside < 0.0f) continue;

        const float halfSpan = std::sqrt(inside);
        int x0 = static_cast<int>(std::ceil(center.x - halfSpan));
        int x1 = static_cast<int>(std::floor(center.x + halfSpan));
        if (x0 < 0) x0 = 0;
        if (x1 >= target.width()) x1 = target.width() - 1;
        if (x0 > x1) continue;

        target.fillRect(x0, y, x1 - x0 + 1, 1, color);
    }
}

inline void circleOutline(Image& target, const Vec2f& center, float radius, const Color& color) {
    if (radius <= 0.0f) return;

    // Midpoint circle, drawn eight times around the center.
    int x = static_cast<int>(std::lround(radius));
    int y = 0;
    int error = 1 - x;
    const int cx = static_cast<int>(std::lround(center.x));
    const int cy = static_cast<int>(std::lround(center.y));

    while (x >= y) {
        target.set(cx + x, cy + y, color);
        target.set(cx + y, cy + x, color);
        target.set(cx - y, cy + x, color);
        target.set(cx - x, cy + y, color);
        target.set(cx - x, cy - y, color);
        target.set(cx - y, cy - x, color);
        target.set(cx + y, cy - x, color);
        target.set(cx + x, cy - y, color);

        ++y;
        if (error < 0) {
            error += 2 * y + 1;
        } else {
            --x;
            error += 2 * (y - x) + 1;
        }
    }
}

//======================================================================
//  Polygons
//======================================================================
/// Filled polygon via a triangle fan from the first vertex.
/// Correct for convex polygons and star-shaped ones.
inline void polygonFilled(Image& target, const std::vector<Vec2f>& points, const Color& color) {
    if (points.size() < 3) return;
    for (std::size_t i = 1; i + 1 < points.size(); ++i) {
        triangleFilled(target, points[0], points[i], points[i + 1], color);
    }
}

/// Blits `source` onto `target` at `position` with alpha compositing.
inline void blit(Image& target, const Image& source, const Vec2i& position) {
    for (int y = 0; y < source.height(); ++y) {
        for (int x = 0; x < source.width(); ++x) {
            target.set(position.x + x, position.y + y, source.at(x, y));
        }
    }
}

//======================================================================
//  3D
//======================================================================
/// Rasterizes a projected mesh with the painter's algorithm.
inline void mesh(Image& target, const Mesh& sourceMesh, const Camera& camera, const Transform& transform,
                 const ShadingOptions& shading = ShadingOptions{}, bool wireframe = false) {
    if (target.empty()) return;

    const std::vector<ScreenTriangle> triangles = projectMesh(sourceMesh, camera, transform, target.size(), shading);
    for (const ScreenTriangle& triangle : triangles) {
        if (wireframe) {
            triangleOutline(target, triangle.a, triangle.b, triangle.c, triangle.color);
        } else {
            triangleFilled(target, triangle.a, triangle.b, triangle.c, triangle.color);
        }
    }
}

/// Same, with a single base color.
inline void mesh(Image& target, const Mesh& sourceMesh, const Camera& camera, const Transform& transform,
                 const Color& baseColor, bool wireframe = false) {
    ShadingOptions shading;
    shading.baseColor = baseColor;
    mesh(target, sourceMesh, camera, transform, shading, wireframe);
}

//======================================================================
//  Demo helper (kept from the BMP branch)
//======================================================================
/// Draws a circle of `count` translucent dots; useful as a smoke test.
inline void preview(Image& target, int count = 9) {
    if (target.empty() || count <= 0) return;

    const float radius = static_cast<float>(std::min(target.width(), target.height())) / 3.0f;
    const float dotRadius = radius * 0.5f;
    const Vec2f center{ static_cast<float>(target.width()) * 0.5f, static_cast<float>(target.height()) * 0.5f };

    const Color palette[9] = { color::red,   color::orange, color::yellow, color::green, color::blue,
                               color::navy,  color::purple, color::pink,   color::white };

    for (int i = 0; i < count; ++i) {
        const float angle = tau * static_cast<float>(i) / static_cast<float>(count);
        const Vec2f dot{ center.x + radius * std::cos(angle), center.y + radius * std::sin(angle) };
        circleFilled(target, dot, dotRadius, palette[static_cast<std::size_t>(i) % 9u].withAlpha(0.9f));
    }
}

} // namespace draw
} // namespace uni
