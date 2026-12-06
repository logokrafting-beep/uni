#pragma once
//======================================================================
//  uni/uni-ray/anim/uniray_anim.h -- raylib sprite animation
//----------------------------------------------------------------------
//  The original file could not compile and mixed two ideas:
//    * it declared `AssetsManager` again (clashing with
//      assets-manager/uniray_resources.h) and used `Animation` before
//      declaring it
//    * Animation::load_frames() hard-coded "assets/" in the manager
//    * AnimatorController::getCurrentFrame() returned a reference from a
//      const method and threw std::out_of_range when no state was set
//  Now: Animation is a movable RAII frame list, AnimatorController is
//  templated on the state enum so the library no longer forces a
//  game-specific `Move/Attack/None`, and nothing is loaded implicitly.
//
//  Old -> new:
//      Animation(pfx, count, ext, reversible)   -> same
//      AnimatorController({ {State::Move, &anim} }) -> same, but templated
//      getCurrentFrame()                        -> currentFrame() (nullptr when unset)
//      (AssetsManager from this file)           -> uni::ray::AssetsManager
//======================================================================

#include <raylib.h>

#include <cstddef>
#include <initializer_list>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "../../uni-core/uni_log.h"

namespace uni {
namespace ray {

//======================================================================
//  States
//======================================================================
/// Default state set; AnimatorController works with any enum you like.
enum class AnimState {
    None = 0,
    Move,
    Attack
};

//======================================================================
//  Animation
//======================================================================
/// Owns a list of raylib textures and unloads them on destruction.
class Animation {
public:
    Animation() = default;

    /// Loads `<prefix><index><extension>` for index in [0, frameCount).
    Animation(std::string prefix, int frameCount, std::string extension = ".png", bool reversible = false,
              float frameTime = 0.1f)
        : m_frameTime(frameTime > 0.0f ? frameTime : 0.1f), m_reversible(reversible) {
        load(prefix, frameCount, extension);
    }

    ~Animation() { unload(); }

    Animation(const Animation&) = delete;
    Animation& operator=(const Animation&) = delete;

    Animation(Animation&& other) noexcept
        : m_frames(std::move(other.m_frames)), m_frameTime(other.m_frameTime), m_reversible(other.m_reversible) {
        other.m_frames.clear();
    }

    Animation& operator=(Animation&& other) noexcept {
        if (this != &other) {
            unload();
            m_frames = std::move(other.m_frames);
            m_frameTime = other.m_frameTime;
            m_reversible = other.m_reversible;
            other.m_frames.clear();
        }
        return *this;
    }

    /// (Re)loads the frame sequence. Existing frames are unloaded first.
    bool load(const std::string& prefix, int frameCount, const std::string& extension = ".png") {
        unload();
        if (frameCount <= 0) {
            log(LOG_WARNING, "ray::Animation: frame count must be positive (", frameCount, ")");
            return false;
        }

        m_frames.reserve(static_cast<std::size_t>(frameCount));
        for (int i = 0; i < frameCount; ++i) {
            const std::string file = prefix + std::to_string(i) + extension;
            const Texture2D texture = ::LoadTexture(file.c_str());
            if (!::IsTextureValid(texture)) {
                log(LOG_ERROR, "ray::Animation: cannot load frame '", file, "'");
                unload();
                return false;
            }
            m_frames.push_back(texture);
        }

        log(LOG_DEBUG, "ray::Animation: loaded ", m_frames.size(), " frames from '", prefix, "'");
        return true;
    }

    void unload() {
        for (Texture2D& texture : m_frames) ::UnloadTexture(texture);
        m_frames.clear();
    }

    bool valid() const { return !m_frames.empty(); }
    std::size_t frameCount() const { return m_frames.size(); }

    /// Frame texture, or nullptr when the index is out of range.
    const Texture2D* frame(std::size_t index) const {
        if (index >= m_frames.size()) return nullptr;
        return &m_frames[index];
    }

    float frameTime() const { return m_frameTime; }
    void setFrameTime(float seconds) { m_frameTime = seconds > 0.0f ? seconds : 0.1f; }
    bool reversible() const { return m_reversible; }
    void setReversible(bool reversible) { m_reversible = reversible; }

private:
    std::vector<Texture2D> m_frames;
    float m_frameTime = 0.1f;
    bool m_reversible = false;
};

//======================================================================
//  AnimatorController
//======================================================================
/// Drives one Animation per state. Does not own the animations.
template <typename StateT = AnimState>
class AnimatorController {
public:
    AnimatorController() = default;

    AnimatorController(std::initializer_list<std::pair<StateT, Animation*>> animations) {
        for (const auto& pair : animations) m_animations[pair.first] = pair.second;
    }

    void addState(StateT state, Animation* animation) { m_animations[state] = animation; }

    void setState(StateT state) {
        if (m_hasState && state == m_state) return;
        m_state = state;
        m_hasState = true;
        m_frameIndex = 0;
        m_time = 0.0f;
        m_direction = 1;
    }

    StateT state() const { return m_state; }
    bool hasState() const { return m_hasState; }

    void update(float deltaTime) {
        const Animation* animation = currentAnimation();
        if (animation == nullptr || !animation->valid()) return;

        const std::size_t count = animation->frameCount();
        m_time += deltaTime;
        if (m_time < animation->frameTime()) return;
        m_time = 0.0f;

        if (animation->reversible() && count > 1) {
            if (m_direction > 0) {
                if (m_frameIndex + 1 >= count - 1) {
                    m_frameIndex = count - 1;
                    m_direction = -1;
                } else {
                    ++m_frameIndex;
                }
            } else {
                if (m_frameIndex == 0) {
                    m_direction = 1;
                    ++m_frameIndex;
                } else {
                    --m_frameIndex;
                }
            }
        } else {
            m_frameIndex = (m_frameIndex + 1) % count;
        }
    }

    const Animation* currentAnimation() const {
        if (!m_hasState) return nullptr;
        const auto it = m_animations.find(m_state);
        return it == m_animations.end() ? nullptr : it->second;
    }

    /// Texture of the current frame, nullptr when no state/animation is set.
    const Texture2D* currentFrame() const {
        const Animation* animation = currentAnimation();
        if (animation == nullptr) return nullptr;
        return animation->frame(m_frameIndex);
    }

    std::size_t currentFrameIndex() const { return m_frameIndex; }

    /// Draws the current frame. Returns false when there is nothing to draw.
    bool draw(const Vector2& position, float scale = 1.0f, float rotationDegrees = 0.0f) const {
        const Texture2D* texture = currentFrame();
        if (texture == nullptr) return false;
        const ::Color tint{ 255, 255, 255, 255 };
        ::DrawTextureEx(*texture, position, rotationDegrees, scale, tint);
        return true;
    }

private:
    std::unordered_map<StateT, Animation*> m_animations;
    StateT m_state{};
    std::size_t m_frameIndex = 0;
    float m_time = 0.0f;
    int m_direction = 1;
    bool m_hasState = false;
};

/// Convenience alias for the default state enum.
using DefaultAnimator = AnimatorController<AnimState>;

} // namespace ray
} // namespace uni
