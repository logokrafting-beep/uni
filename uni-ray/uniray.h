#pragma once
//======================================================================
//  uni/uni-ray/uniray.h -- raylib backend umbrella
//----------------------------------------------------------------------
//  raylib already ships a full renderer/audio layer, so this backend only
//  adds what raylib does not: a manifest driven asset manager, sprite
//  animation and HUD widgets -- all built on the shared core.
//
//      #include <uni/uni-raylib.h>
//
//      uni::ray::AssetsManager assets("assets.txt");
//      uni::ray::Animation idle("assets/idle", 8, ".png");
//      uni::ray::DefaultAnimator animator{ { uni::ray::AnimState::Move, &idle } };
//      uni::ray::HPBar health(5);
//
//  Careful: raylib puts Color/Image/Model/Camera in the global namespace.
//  Inside namespace uni::ray the unqualified names `Color` and `Image` mean
//  uni::Color / uni::Image, so raylib types are written as ::Color,
//  ::Image, ... here. Do not add `using namespace uni;` to raylib code, and
//  do not include a header that uses `PI` as an identifier before raylib.h
//  (that is why the library constants are lower case: uni::pi).
//======================================================================

// raylib declares CloseWindow()/ShowCursor(), which clash with the
// declarations in <windows.h>. Keeping the core free of <windows.h> avoids
// the conflict entirely (uni::initLocale() then uses `chcp 65001`).
#if defined(_WIN32) && !defined(UNI_NO_WINDOWS_H)
#  define UNI_NO_WINDOWS_H 1
#endif

#include <raylib.h>
#include <raymath.h>

#include "../uni-core/uni_core.h"
#include "anim/uniray_anim.h"
#include "assets-manager/uniray_resources.h"
#include "ui/uniray_ui.h"

namespace uni {
namespace ray {

/// uni::Color -> raylib ::Color.
inline ::Color toRay(const Color& color) {
    return ::Color{ color.r, color.g, color.b, color.a };
}

/// raylib ::Color -> uni::Color.
inline Color fromRay(const ::Color& color) {
    return Color{ color.r, color.g, color.b, color.a };
}

} // namespace ray
} // namespace uni
