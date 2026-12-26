#pragma once
//======================================================================
//  uni/uni-render/uni-sfml/uni_sfml_window.h -- SFML 3 window wrapper
//----------------------------------------------------------------------
//  Based on uni-graphics/uniwindow.h. Changes made while merging:
//    * the class lives in namespace uni::sfml (no global Window)
//    * `while (const std::optional event = ...)` is kept (SFML 3 API)
//    * update() reports delta time and FPS, and closes on ESC or the
//      window's Close button
//    * the three vertex arrays are exposed by name (points/lines/triangles)
//      as well as through the old get*Array() accessors
//    * color conversion helpers uni::Color <-> sf::Color
//
//  Requires SFML 3.x (3.1 is what this header was tested against).
//======================================================================

#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>

#include <cstdint>
#include <optional>
#include <string>

#include "../../uni-core/uni_color.h"
#include "../../uni-core/uni_log.h"
#include "../../uni-core/uni_vec.h"

namespace uni {
namespace sfml {

//======================================================================
//  Color bridge
//======================================================================
inline ::sf::Color toSf(const Color& color) {
    return ::sf::Color(color.r, color.g, color.b, color.a);
}

inline Color fromSf(const ::sf::Color& color) {
    return Color{ color.r, color.g, color.b, color.a };
}

//======================================================================
//  Window
//======================================================================
class Window {
public:
    Window(int width, int height, const std::string& title, std::uint32_t style = ::sf::Style::Default)
        : m_window(::sf::VideoMode({ static_cast<unsigned>(width > 0 ? width : 1),
                                     static_cast<unsigned>(height > 0 ? height : 1) }),
                   ::sf::String(title), style) {
        m_window.setVerticalSyncEnabled(true);
        log(LOG_INFO, "uni version: ", UNI_VERSION_STRING);
        log(LOG_INFO, "SFML Window created (", width, "x", height, ") '", title, "'");
    }
    ~Window() { log(LOG_INFO, "Window destroied"); }

    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    // --- frame lifecycle ---
    /// Clears the window and the three vertex arrays. Call it first.
    void clear(const Color& color = color::black) {
        m_window.clear(toSf(color));
        m_points.clear();
        m_lines.clear();
        m_triangles.clear();
    }

    void clear(const ::sf::Color& color) { clear(fromSf(color)); }

    /// Polls events, updates delta time/FPS and closes on ESC.
    void update() {
        m_deltaTime = m_clock.restart().asSeconds();

        ++m_frameCount;
        const float elapsed = m_fpsClock.getElapsedTime().asSeconds();
        if (elapsed >= 1.0f) {
            m_fps = static_cast<float>(m_frameCount) / elapsed;
            m_frameCount = 0;
            m_fpsClock.restart();
        }

        while (const std::optional event = m_window.pollEvent()) {
            if (event->is<::sf::Event::Closed>()) m_window.close();
        }
        if (::sf::Keyboard::isKeyPressed(::sf::Keyboard::Key::Escape)) m_window.close();
    }

    /// Draws the accumulated vertex arrays and presents the frame. Call it last.
    void display() {
        if (m_triangles.getVertexCount() > 0) m_window.draw(m_triangles);
        if (m_lines.getVertexCount() > 0) m_window.draw(m_lines);
        if (m_points.getVertexCount() > 0) m_window.draw(m_points);
        m_window.display();
    }

    // --- state ---
    bool isOpen() const { return m_window.isOpen(); }
    void close() { Log(LOG_INFO, "Close called"); m_window.close(); }
    bool isWindowClosed() const { return !isOpen(); }

    float getFrameTime() const { return m_deltaTime; }
    float getFPS() const { return m_fps; }

    Vec2i size() const {
        const ::sf::Vector2u windowSize = m_window.getSize();
        return Vec2i{ static_cast<int>(windowSize.x), static_cast<int>(windowSize.y) };
    }
    void setTitle(const std::string& title) { m_window.setTitle(::sf::String(title)); }

    float& deltaTime() { return m_deltaTime; }
    float& fps() { return m_fps; }
    bool isKeyPressed(::sf::Keyboard::Key key) const { return ::sf::Keyboard::isKeyPressed(key); }

    // --- vertex arrays (append to them between clear() and display()) ---
    ::sf::VertexArray& points() { return m_points; }
    ::sf::VertexArray& lines() { return m_lines; }
    ::sf::VertexArray& triangles() { return m_triangles; }

    ::sf::VertexArray& getPointsArray() { return m_points; }
    ::sf::VertexArray& getLinesArray() { return m_lines; }
    ::sf::VertexArray& getTrianglesArray() { return m_triangles; }

    ::sf::RenderWindow& raw() { return m_window; }
    const ::sf::RenderWindow& raw() const { return m_window; }

private:
    ::sf::RenderWindow m_window;
    ::sf::VertexArray m_points{ ::sf::PrimitiveType::Points };
    ::sf::VertexArray m_lines{ ::sf::PrimitiveType::Lines };
    ::sf::VertexArray m_triangles{ ::sf::PrimitiveType::Triangles };

    ::sf::Clock m_clock;
    ::sf::Clock m_fpsClock;
    float m_deltaTime = 0.0f;
    unsigned int m_frameCount = 0;
    float m_fps = 0.0f;
};

} // namespace sfml
} // namespace uni
