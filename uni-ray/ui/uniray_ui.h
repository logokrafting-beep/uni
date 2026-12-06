#pragma once
//======================================================================
//  uni/uni-ray/ui/uniray_ui.h -- raylib HUD widgets
//----------------------------------------------------------------------
//  HPBar and CenteredBar were already usable; the merge fixed:
//    * the `isVisiable` typo (now `isVisible`)
//    * HPBar::borderColor was stored but never drawn (it is a real border now)
//    * the global GREEN/DARKGRAY/BLACK macros are gone: they expand to
//      raylib's `Color`, which inside namespace uni::ray would resolve to
//      uni::Color. The widgets take plain ::Color values with defaults
//      written as literals, so including the core headers cannot break them.
//    * getters/actions are camelCase, consistent with the rest of the library
//
//  Old -> new:
//      SetSegments/AddSegments/GetSegments/GetMaxSegments  -> setSegments/addSegments/segments/maxSegments
//      Reset/Show/Hide/Draw                                -> reset/show/hide/draw
//      SetValue/Decrease/GetValue/GetMax/GetPercent/IsEmpty -> setValue/decrease/value/max/percent/isEmpty
//======================================================================

#include <raylib.h>

namespace uni {
namespace ray {

//======================================================================
//  HPBar -- segmented health bar
//======================================================================
class HPBar {
public:
    HPBar(int maxSegments, int segmentWidth = 15, int segmentHeight = 25, int spacing = 3,
          ::Color fullColor = ::Color{ 0, 228, 48, 255 },        // raylib GREEN
          ::Color emptyColor = ::Color{ 80, 80, 80, 255 },       // raylib DARKGRAY
          ::Color backgroundColor = ::Color{ 0, 0, 0, 255 },     // raylib BLACK
          ::Color borderColor = ::Color{ 0, 0, 0, 255 },         // raylib BLACK
          bool visible = true)
        : m_maxSegments(maxSegments > 0 ? maxSegments : 1),
          m_currentSegments(m_maxSegments),
          m_segmentWidth(segmentWidth),
          m_segmentHeight(segmentHeight),
          m_spacing(spacing),
          m_fullColor(fullColor),
          m_emptyColor(emptyColor),
          m_backgroundColor(backgroundColor),
          m_borderColor(borderColor),
          m_visible(visible) {}

    void setSegments(int segments) {
        if (segments < 0) segments = 0;
        if (segments > m_maxSegments) segments = m_maxSegments;
        m_currentSegments = segments;
    }

    void addSegments(int delta) { setSegments(m_currentSegments + delta); }

    int segments() const { return m_currentSegments; }
    int maxSegments() const { return m_maxSegments; }
    bool isEmpty() const { return m_currentSegments == 0; }
    bool isFull() const { return m_currentSegments == m_maxSegments; }
    void reset() { m_currentSegments = m_maxSegments; }

    int totalWidth() const {
        if (m_maxSegments <= 0) return 0;
        return m_maxSegments * m_segmentWidth + (m_maxSegments - 1) * m_spacing;
    }
    int totalHeight() const { return m_segmentHeight; }

    void show() { m_visible = true; }
    void hide() { m_visible = false; }
    bool isVisible() const { return m_visible; }

    void draw(int x, int y) const {
        if (!m_visible) return;

        for (int i = 0; i < m_maxSegments; ++i) {
            const int segmentX = x + i * (m_segmentWidth + m_spacing);

            ::DrawRectangle(segmentX, y, m_segmentWidth, m_segmentHeight, m_backgroundColor);
            ::DrawRectangle(segmentX + 2, y + 2, m_segmentWidth - 4, m_segmentHeight - 4,
                            i < m_currentSegments ? m_fullColor : m_emptyColor);
            ::DrawRectangleLines(segmentX, y, m_segmentWidth, m_segmentHeight, m_borderColor);
        }
    }

private:
    int m_maxSegments;
    int m_currentSegments;
    int m_segmentWidth;
    int m_segmentHeight;
    int m_spacing;
    ::Color m_fullColor;
    ::Color m_emptyColor;
    ::Color m_backgroundColor;
    ::Color m_borderColor;
    bool m_visible;
};

//======================================================================
//  CenteredBar -- a bar that shrinks symmetrically towards its center
//======================================================================
class CenteredBar {
public:
    CenteredBar(float maxValue, int fullWidth = 200, int height = 20,
                ::Color fillColor = ::Color{ 253, 249, 0, 255 },    // raylib YELLOW
                ::Color backgroundColor = ::Color{ 40, 40, 40, 255 },
                ::Color borderColor = ::Color{ 0, 0, 0, 255 },      // raylib BLACK
                bool visible = true)
        : m_maxValue(maxValue > 0.0f ? maxValue : 1.0f),
          m_currentValue(m_maxValue),
          m_fullWidth(fullWidth),
          m_height(height),
          m_fillColor(fillColor),
          m_backgroundColor(backgroundColor),
          m_borderColor(borderColor),
          m_visible(visible) {}

    void setValue(float value) { m_currentValue = clampValue(value); }
    void decrease(float delta) { setValue(m_currentValue - delta); }
    void reset() { m_currentValue = m_maxValue; }

    float value() const { return m_currentValue; }
    float max() const { return m_maxValue; }
    float percent() const { return m_maxValue > 0.0f ? m_currentValue / m_maxValue : 0.0f; }
    bool isEmpty() const { return m_currentValue <= 0.0f; }

    void show() { m_visible = true; }
    void hide() { m_visible = false; }
    bool isVisible() const { return m_visible; }

    /// x, y is the top-left corner of the fully expanded bar; the center stays put.
    void draw(int x, int y) const {
        if (!m_visible) return;

        const int centerX = x + m_fullWidth / 2;
        const int centerY = y + m_height / 2;

        ::DrawRectangle(x - 1, y - 1, m_fullWidth + 2, m_height + 2, m_borderColor);
        ::DrawRectangle(x, y, m_fullWidth, m_height, m_backgroundColor);

        const int fillWidth = static_cast<int>(static_cast<float>(m_fullWidth) * percent());
        if (fillWidth <= 0) return;

        const int fillX = centerX - fillWidth / 2;
        const int fillY = centerY - (m_height - 4) / 2;
        ::DrawRectangle(fillX, fillY, fillWidth, m_height - 4, m_fillColor);
    }

private:
    float clampValue(float value) const {
        if (value < 0.0f) return 0.0f;
        if (value > m_maxValue) return m_maxValue;
        return value;
    }

    float m_maxValue;
    float m_currentValue;
    int m_fullWidth;
    int m_height;
    ::Color m_fillColor;
    ::Color m_backgroundColor;
    ::Color m_borderColor;
    bool m_visible;
};

} // namespace ray
} // namespace uni
