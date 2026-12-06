#pragma once
//======================================================================
//  uni/uni-render/uni-sfml/uni_sfml_draw.h -- SFML 2D/3D drawing backend
//----------------------------------------------------------------------
//  Replaces uni-graphics/unifunctions.h. The old file drew a model with
//  a random color per face *every frame* (visible flicker) and had the
//  projection hard-wired to 720x480 / scale 800. Now:
//    * geometry comes from uni::projectMesh (uni-graphics/uni_3d.h), the
//      same pipeline the CPU rasterizer uses
//    * faces are shaded with a stable lambert term
//    * the projection uses the real window size and the camera FOV
//    * ImageSprite uploads a uni::Image to a texture so the 2D rasterizer
//      and the SFML backend can be mixed
//======================================================================

#include <SFML/Graphics.hpp>

#include <cstdint>
#include <vector>

#include "../../uni-core/uni_color.h"
#include "../../uni-core/uni_vec.h"
#include "../uni-graphics/uni_3d.h"
#include "../uni-image/uni_image.h"
#include "../uni-model/uni_model.h"
#include "uni_sfml_window.h"

namespace uni {
namespace sfml {

//======================================================================
//  Primitives (accumulated into the window's vertex arrays)
//======================================================================
inline void drawPixel(Window& window, const Vec2f& position, const Color& color) {
    window.points().append(::sf::Vertex{ ::sf::Vector2f(position.x, position.y), toSf(color) });
}

inline void drawLine(Window& window, const Vec2f& from, const Vec2f& to, const Color& color) {
    const ::sf::Color sfColor = toSf(color);
    window.lines().append(::sf::Vertex{ ::sf::Vector2f(from.x, from.y), sfColor });
    window.lines().append(::sf::Vertex{ ::sf::Vector2f(to.x, to.y), sfColor });
}

inline void drawTriangle(Window& window, const Vec2f& a, const Vec2f& b, const Vec2f& c, const Color& color) {
    const ::sf::Color sfColor = toSf(color);
    window.triangles().append(::sf::Vertex{ ::sf::Vector2f(a.x, a.y), sfColor });
    window.triangles().append(::sf::Vertex{ ::sf::Vector2f(b.x, b.y), sfColor });
    window.triangles().append(::sf::Vertex{ ::sf::Vector2f(c.x, c.y), sfColor });
}

//======================================================================
//  Mesh
//======================================================================
/// Projects and appends a mesh to the window. Call between clear() and display().
inline void drawMesh(Window& window, const Mesh& mesh, const Camera& camera, const Transform& transform,
                     const ShadingOptions& shading = ShadingOptions{}, bool wireframe = false) {
    const std::vector<ScreenTriangle> triangles = projectMesh(mesh, camera, transform, window.size(), shading);

    for (const ScreenTriangle& triangle : triangles) {
        if (wireframe) {
            const ::sf::Color sfColor = toSf(triangle.color);
            const Vec2f corners[3] = { triangle.a, triangle.b, triangle.c };
            for (int i = 0; i < 3; ++i) {
                const Vec2f& from = corners[i];
                const Vec2f& to = corners[(i + 1) % 3];
                window.lines().append(::sf::Vertex{ ::sf::Vector2f(from.x, from.y), sfColor });
                window.lines().append(::sf::Vertex{ ::sf::Vector2f(to.x, to.y), sfColor });
            }
        } else {
            drawTriangle(window, triangle.a, triangle.b, triangle.c, triangle.color);
        }
    }
}

inline void drawMesh(Window& window, const Mesh& mesh, const Camera& camera, const Transform& transform,
                     const Color& baseColor, bool wireframe = false) {
    ShadingOptions shading;
    shading.baseColor = baseColor;
    drawMesh(window, mesh, camera, transform, shading, wireframe);
}

inline void drawMesh(Window& window, const Model& model, const Camera& camera, const ShadingOptions& shading = ShadingOptions{},
                     bool wireframe = false) {
    drawMesh(window, model.mesh(), camera, model.transform(), shading, wireframe);
}

//======================================================================
//  Image -> texture bridge
//======================================================================
/// Keeps a uni::Image uploaded as an sf::Texture so the CPU rasterizer and
/// SFML can be combined (draw an image as a sprite, or use it as a texture).
class ImageSprite {
public:
    ImageSprite() = default;
    explicit ImageSprite(const Image& image) { setImage(image); }

    ImageSprite(const ImageSprite&) = delete;
    ImageSprite& operator=(const ImageSprite&) = delete;

    /// Uploads (or re-uploads) the image contents.
    bool setImage(const Image& image) {
        if (image.empty()) {
            log(LOG_ERROR, "sfml::ImageSprite: refusing an empty image");
            return false;
        }

        const ::sf::Vector2u size{ static_cast<unsigned>(image.width()), static_cast<unsigned>(image.height()) };
        if (!m_texture.resize(size)) {
            log(LOG_ERROR, "sfml::ImageSprite: texture resize failed (", image.width(), "x", image.height(), ")");
            return false;
        }

        m_pixels.resize(static_cast<std::size_t>(image.width()) * static_cast<std::size_t>(image.height()) * 4u);
        std::size_t offset = 0;
        for (const Color& pixel : image.pixels()) {
            m_pixels[offset++] = pixel.r;
            m_pixels[offset++] = pixel.g;
            m_pixels[offset++] = pixel.b;
            m_pixels[offset++] = pixel.a;
        }
        m_texture.update(m_pixels.data());

        m_size = image.size();
        m_valid = true;
        return true;
    }

    bool valid() const { return m_valid; }
    Vec2i size() const { return m_size; }
    const ::sf::Texture& texture() const { return m_texture; }

    /// Draws the image at `position`; `scale` is applied around the top-left corner.
    void draw(::sf::RenderTarget& target, const Vec2f& position = Vec2f{}, const Vec2f& scale = Vec2f{ 1.0f, 1.0f }) const {
        if (!m_valid) return;
        ::sf::Sprite sprite(m_texture);
        sprite.setPosition(::sf::Vector2f(position.x, position.y));
        sprite.setScale(::sf::Vector2f(scale.x, scale.y));
        target.draw(sprite);
    }

private:
    ::sf::Texture m_texture;
    std::vector<std::uint8_t> m_pixels;
    Vec2i m_size{};
    bool m_valid = false;
};

} // namespace sfml
} // namespace uni
