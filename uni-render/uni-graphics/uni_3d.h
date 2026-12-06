#pragma once
//======================================================================
//  uni/uni-render/uni-graphics/uni_3d.h -- 3D primitives for the library
//----------------------------------------------------------------------
//  Before, 3D was two unrelated stubs:
//      png/unimath.h            projectPoint() (divide by z, no camera)
//                               transformVertex() (scale -> rotXYZ -> translate)
//      sfml/unifunctions.h      Camera{pos,target,up} with translation-only
//                               toView(), drawModel() painting random colors
//  Now the whole pipeline lives here once and is backend independent:
//      Mesh -> transform -> camera view -> projection -> ScreenTriangle list
//  The SFML backend turns the list into sf::Vertex triangles, the CPU
//  backend (uni_draw.h) rasterizes it into a uni::Image. Both share the
//  same sorting, culling and flat-lambert shading.
//
//  Coordinate convention: the camera looks towards +Z (view.z > 0 is in
//  front of it), Y is up, the screen origin is the top-left corner.
//  That is exactly what the old projectPoint() assumed, so existing
//  scenes keep their orientation.
//
//  Old -> new:
//      projectPoint(view, scale, cx, cy)        -> uni::projectPoint(...) (same)
//      transformVertex(v, pos, rot, scale)      -> uni::transformVertex(v, pos, rot, scale) (same)
//      drawModel(model, cam, pos, rot, scale, w)-> uni::sfml::drawMesh(w, mesh, cam, transform)
//      random per-face colors                   -> stable lambert shading (no flicker)
//======================================================================

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

#include "../../uni-core/uni_color.h"
#include "../../uni-core/uni_log.h"
#include "../../uni-core/uni_math.h"
#include "../../uni-core/uni_vec.h"

namespace uni {

//======================================================================
//  Transform
//======================================================================
/// Local -> world transform. Rotation is in radians, applied X, then Y, then Z.
struct Transform {
    Vec3f position{ 0.0f, 0.0f, 0.0f };
    Vec3f rotation{ 0.0f, 0.0f, 0.0f };
    Vec3f scale{ 1.0f, 1.0f, 1.0f };
};

//======================================================================
//  Camera
//======================================================================
/// Pinhole camera looking towards +Z in view space.
struct Camera {
    Vec3f position{ 0.0f, 0.0f, 0.0f };
    Vec3f target{ 0.0f, 0.0f, 1.0f };
    Vec3f up{ 0.0f, 1.0f, 0.0f };
    float fovDegrees = 60.0f;
    float nearPlane = 0.1f;

    /// Normalized viewing direction (falls back to +Z for a degenerate target).
    Vec3f forward() const {
        const Vec3f direction = target - position;
        if (direction.lengthSq() <= 0.0f) return Vec3f{ 0.0f, 0.0f, 1.0f };
        return direction.normalized();
    }

    /// Right vector (camera local +X).
    Vec3f right() const {
        const Vec3f r = cross(up, forward());
        if (r.lengthSq() <= 0.0f) return Vec3f{ 1.0f, 0.0f, 0.0f };
        return r.normalized();
    }

    /// Camera local +Y.
    Vec3f upVector() const {
        const Vec3f u = cross(forward(), right());
        if (u.lengthSq() <= 0.0f) return Vec3f{ 0.0f, 1.0f, 0.0f };
        return u.normalized();
    }

    /// World -> view. Note: +Z is forward, so `view.z > 0` means "in front".
    Vec3f toView(const Vec3f& world) const {
        const Vec3f d = world - position;
        const Vec3f f = forward();
        const Vec3f r = right();
        const Vec3f u = cross(f, r);
        return Vec3f{ d.dot(r), d.dot(u), d.dot(f) };
    }

    /// Screen space focal length in pixels for a viewport height.
    float focalLength(const Vec2i& viewport) const {
        const float fov = clamp(fovDegrees, 1.0f, 179.0f);
        const float halfHeight = static_cast<float>(viewport.y) * 0.5f;
        return halfHeight / std::tan(radians(fov) * 0.5f);
    }
};

//======================================================================
//  Mesh
//======================================================================
/// One polygon of a mesh. Kept quads/ngons on purpose: OBJ files are full
/// of them, and they are fanned into triangles at projection time.
struct Face {
    std::vector<int> vertexIndices;
    Vec3f normal{ 0.0f, 0.0f, 1.0f };  ///< filled by Mesh::computeFaceNormals()

    std::size_t triangleCount() const {
        return vertexIndices.size() < 3 ? 0u : vertexIndices.size() - 2u;
    }
};

struct Bounds {
    Vec3f minimum{ 0.0f, 0.0f, 0.0f };
    Vec3f maximum{ 0.0f, 0.0f, 0.0f };
    bool valid = false;

    Vec3f center() const { return (minimum + maximum) * 0.5f; }
    Vec3f size() const { return maximum - minimum; }
    float radius() const { return valid ? static_cast<float>((size() * 0.5f).length()) : 0.0f; }
};

struct Mesh {
    std::vector<Vec3f> vertices;
    std::vector<Face> faces;

    bool empty() const { return vertices.empty() || faces.empty(); }

    std::size_t triangleCount() const {
        std::size_t total = 0;
        for (const Face& face : faces) total += face.triangleCount();
        return total;
    }

    /// Recomputes every face normal with Newell's method (robust for n-gons).
    void computeFaceNormals();

    Bounds bounds() const;

    /// Axis aligned cube centered on the origin, every face a quad.
    static Mesh cube(float halfSize = 0.5f);

    /// Flat quad in the XY plane (handy for quick tests).
    static Mesh plane(float size = 1.0f);
};

//======================================================================
//  Projection
//======================================================================
/// One triangle ready to be drawn: screen positions, shaded color, depth.
struct ScreenTriangle {
    Vec2f a{};
    Vec2f b{};
    Vec2f c{};
    Color color{ 255, 255, 255, 255 };
    float depth = 0.0f;  ///< average view-space z (bigger = farther)
};

/// Shading and culling options for projectMesh().
struct ShadingOptions {
    Color baseColor = Color{ 200, 200, 200, 255 };
    Vec3f lightDirection = Vec3f{ 0.4f, 0.8f, 0.5f }.normalized();
    float ambient = 0.25f;          ///< 0 = fully dark, 1 = no shading
    bool cullBackFaces = false;     ///< painter's algorithm does not need it
};

//======================================================================
//  Inline implementation
//======================================================================
inline Vec3f transformVertex(const Vec3f& v, const Vec3f& position, const Vec3f& rotation, const Vec3f& scale) {
    // 1) local scale
    float x = v.x * scale.x;
    float y = v.y * scale.y;
    float z = v.z * scale.z;

    // 2) rotate around X
    const float cx = std::cos(rotation.x);
    const float sx = std::sin(rotation.x);
    float y1 = y * cx - z * sx;
    float z1 = y * sx + z * cx;
    y = y1;
    z = z1;

    // 3) rotate around Y
    const float cy = std::cos(rotation.y);
    const float sy = std::sin(rotation.y);
    const float x1 = x * cy + z * sy;
    const float z2 = -x * sy + z * cy;
    x = x1;
    z = z2;

    // 4) rotate around Z
    const float cz = std::cos(rotation.z);
    const float sz = std::sin(rotation.z);
    const float x2 = x * cz - y * sz;
    const float y2 = x * sz + y * cz;
    x = x2;
    y = y2;

    // 5) translate
    return Vec3f{ x + position.x, y + position.y, z + position.z };
}

inline Vec3f transformVertex(const Vec3f& v, const Transform& transform) {
    return transformVertex(v, transform.position, transform.rotation, transform.scale);
}

/// Rotates a normal into world space (scale is ignored on purpose: for flat
/// shading a uniform scale does not change the direction).
inline Vec3f transformNormal(const Vec3f& normal, const Vec3f& rotation) {
    const Vec3f origin{ 0.0f, 0.0f, 0.0f };
    const Vec3f one{ 1.0f, 1.0f, 1.0f };
    return transformVertex(normal, origin, rotation, one).normalized();
}

/// Perspective divide. `view.z` must be > nearPlane.
inline Vec2f projectPoint(const Vec3f& view, float scale, float centerX, float centerY) {
    if (view.z <= 0.0f) return Vec2f{ centerX, centerY };
    const float f = scale / view.z;
    return Vec2f{ centerX + view.x * f, centerY - view.y * f };
}

inline Vec2f projectPoint(const Vec3f& view, float scale, const Vec2f& center) {
    return projectPoint(view, scale, center.x, center.y);
}

inline void Mesh::computeFaceNormals() {
    for (Face& face : faces) {
        Vec3f normal{ 0.0f, 0.0f, 0.0f };
        const std::size_t count = face.vertexIndices.size();
        for (std::size_t i = 0; i < count; ++i) {
            const int currentIndex = face.vertexIndices[i];
            const int nextIndex = face.vertexIndices[(i + 1) % count];
            if (currentIndex < 0 || nextIndex < 0) continue;
            if (currentIndex >= static_cast<int>(vertices.size()) || nextIndex >= static_cast<int>(vertices.size())) continue;

            const Vec3f& current = vertices[static_cast<std::size_t>(currentIndex)];
            const Vec3f& next = vertices[static_cast<std::size_t>(nextIndex)];

            // Newell's method
            normal.x += (current.y - next.y) * (current.z + next.z);
            normal.y += (current.z - next.z) * (current.x + next.x);
            normal.z += (current.x - next.x) * (current.y + next.y);
        }
        face.normal = normal.lengthSq() > 0.0f ? normal.normalized() : Vec3f{ 0.0f, 0.0f, 1.0f };
    }
}

inline Bounds Mesh::bounds() const {
    Bounds out;
    if (vertices.empty()) return out;

    out.minimum = vertices.front();
    out.maximum = vertices.front();
    for (const Vec3f& v : vertices) {
        out.minimum.x = v.x < out.minimum.x ? v.x : out.minimum.x;
        out.minimum.y = v.y < out.minimum.y ? v.y : out.minimum.y;
        out.minimum.z = v.z < out.minimum.z ? v.z : out.minimum.z;
        out.maximum.x = v.x > out.maximum.x ? v.x : out.maximum.x;
        out.maximum.y = v.y > out.maximum.y ? v.y : out.maximum.y;
        out.maximum.z = v.z > out.maximum.z ? v.z : out.maximum.z;
    }
    out.valid = true;
    return out;
}

inline Mesh Mesh::cube(float halfSize) {
    const float h = halfSize;
    Mesh mesh;
    mesh.vertices = {
        { -h, -h, -h }, { h, -h, -h }, { h, h, -h }, { -h, h, -h },  // back face  (0..3)
        { -h, -h, h },  { h, -h, h },  { h, h, h },  { -h, h, h }    // front face (4..7)
    };
    mesh.faces = {
        Face{ { 0, 3, 2, 1 } },  // -Z
        Face{ { 4, 5, 6, 7 } },  // +Z
        Face{ { 0, 4, 7, 3 } },  // -X
        Face{ { 1, 2, 6, 5 } },  // +X
        Face{ { 0, 1, 5, 4 } },  // -Y
        Face{ { 3, 7, 6, 2 } }   // +Y
    };
    mesh.computeFaceNormals();
    return mesh;
}

inline Mesh Mesh::plane(float size) {
    const float h = size * 0.5f;
    Mesh mesh;
    mesh.vertices = { { -h, 0.0f, -h }, { h, 0.0f, -h }, { h, 0.0f, h }, { -h, 0.0f, h } };
    mesh.faces = { Face{ { 0, 1, 2, 3 } } };
    mesh.computeFaceNormals();
    return mesh;
}

/// Back-to-front sorting for the painter's algorithm.
inline void sortBackToFront(std::vector<ScreenTriangle>& triangles) {
    std::sort(triangles.begin(), triangles.end(), [](const ScreenTriangle& left, const ScreenTriangle& right) {
        return left.depth > right.depth;
    });
}

/// Full mesh pipeline: transform -> view -> project -> shade -> sort.
/// Triangles touching the near plane are dropped (no clipping yet: that is
/// the documented stub of this 3D layer).
inline std::vector<ScreenTriangle> projectMesh(const Mesh& mesh, const Camera& camera, const Transform& transform,
                                               const Vec2i& viewport, const ShadingOptions& options = ShadingOptions{}) {
    std::vector<ScreenTriangle> triangles;
    if (mesh.vertices.empty() || mesh.faces.empty() || viewport.x <= 0 || viewport.y <= 0) return triangles;

    const float focal = camera.focalLength(viewport);
    const Vec2f center{ static_cast<float>(viewport.x) * 0.5f, static_cast<float>(viewport.y) * 0.5f };

    std::vector<Vec3f> viewPositions;
    viewPositions.reserve(mesh.vertices.size());
    for (const Vec3f& vertex : mesh.vertices) {
        viewPositions.push_back(camera.toView(transformVertex(vertex, transform)));
    }

    std::vector<Vec2f> screenPositions;
    screenPositions.reserve(viewPositions.size());
    for (const Vec3f& view : viewPositions) {
        screenPositions.push_back(projectPoint(view, focal, center));
    }

    triangles.reserve(mesh.triangleCount());

    for (const Face& face : mesh.faces) {
        const std::size_t count = face.vertexIndices.size();
        if (count < 3) continue;

        const Vec3f worldNormal = transformNormal(face.normal, transform.rotation);

        float shade = 1.0f;
        if (options.ambient < 1.0f) {
            const float lambert = worldNormal.dot(options.lightDirection);
            shade = options.ambient + (1.0f - options.ambient) * (lambert > 0.0f ? lambert : 0.0f);
        }
        const Color faceColor = options.baseColor.scaled(shade);

        for (std::size_t i = 1; i + 1 < count; ++i) {
            const int ia = face.vertexIndices[0];
            const int ib = face.vertexIndices[i];
            const int ic = face.vertexIndices[i + 1];
            const int vertexCount = static_cast<int>(viewPositions.size());
            if (ia < 0 || ib < 0 || ic < 0 || ia >= vertexCount || ib >= vertexCount || ic >= vertexCount) continue;

            const Vec3f& va = viewPositions[static_cast<std::size_t>(ia)];
            const Vec3f& vb = viewPositions[static_cast<std::size_t>(ib)];
            const Vec3f& vc = viewPositions[static_cast<std::size_t>(ic)];

            if (va.z <= camera.nearPlane || vb.z <= camera.nearPlane || vc.z <= camera.nearPlane) continue;

            ScreenTriangle triangle;
            triangle.a = screenPositions[static_cast<std::size_t>(ia)];
            triangle.b = screenPositions[static_cast<std::size_t>(ib)];
            triangle.c = screenPositions[static_cast<std::size_t>(ic)];
            triangle.color = faceColor;
            triangle.depth = (va.z + vb.z + vc.z) / 3.0f;
            triangles.push_back(triangle);
        }
    }

    sortBackToFront(triangles);
    return triangles;
}

} // namespace uni
