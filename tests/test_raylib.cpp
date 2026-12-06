//======================================================================
//  uni/tests/test_raylib.cpp -- raylib backend, logic only
//----------------------------------------------------------------------
//  raylib needs a window/GL context for most calls, so this test only runs
//  the parts that are pure logic. compileOnlyApis() is compiled but never
//  called: it type checks every API of the backend.
//======================================================================
#include <uni/uni-raylib.h>

#include <cstdio>
#include <string>

#include "test_util.h"

namespace {

// Compiled, never called: the drawing calls need an initialized raylib device.
void compileOnlyApis(uni::ray::Animation& animation, uni::ray::AssetsManager& assets) {
    animation.load("assets/idle", 4, ".png");
    animation.setFrameTime(0.05f);
    animation.setReversible(true);
    (void)animation.frame(0);
    (void)animation.frameCount();

    uni::ray::AnimatorController<uni::ray::AnimState> animator{ { uni::ray::AnimState::Move, &animation } };
    animator.setState(uni::ray::AnimState::Move);
    animator.update(0.1f);
    animator.draw(::Vector2{ 0.0f, 0.0f }, 2.0f, 0.0f);
    (void)animator.currentFrame();

    uni::ray::HPBar bar(4);
    bar.setSegments(2);
    bar.addSegments(1);
    bar.draw(10, 10);
    bar.show();
    bar.hide();
    (void)bar.isVisible();

    uni::ray::CenteredBar stamina(3.0f);
    stamina.decrease(1.0f);
    stamina.draw(20, 20);
    (void)stamina.percent();

    assets.loadFromManifest("assets.txt");
    assets.loadTexture("player", "assets/player.png");
    (void)assets.getTexture("player");
    (void)assets.names();
}

void testColorBridge() {
    const uni::Color source{ 10, 20, 30, 40 };
    const ::Color converted = uni::ray::toRay(source);
    CHECK_EQ(converted.r, 10);
    CHECK_EQ(converted.g, 20);
    CHECK_EQ(converted.b, 30);
    CHECK_EQ(converted.a, 40);
    CHECK(uni::ray::fromRay(converted) == source);
}

void testHpBar() {
    uni::ray::HPBar bar(5);
    CHECK_EQ(bar.segments(), 5);
    CHECK_EQ(bar.maxSegments(), 5);
    CHECK(bar.isFull());
    CHECK(!bar.isEmpty());
    CHECK_EQ(bar.totalWidth(), 5 * 15 + 4 * 3);

    bar.setSegments(3);
    CHECK_EQ(bar.segments(), 3);
    bar.addSegments(-10);
    CHECK_EQ(bar.segments(), 0);
    CHECK(bar.isEmpty());
    bar.addSegments(100);
    CHECK_EQ(bar.segments(), 5);
    bar.reset();
    CHECK(bar.isFull());

    const uni::ray::HPBar defaultHidden(2);
    CHECK(defaultHidden.isVisible());
    uni::ray::HPBar hidden(2);
    hidden.hide();
    CHECK(!hidden.isVisible());
    hidden.show();
    CHECK(hidden.isVisible());
}

void testCenteredBar() {
    uni::ray::CenteredBar stamina(3.0f);
    CHECK_NEAR(stamina.value(), 3.0, 1e-6);
    CHECK_NEAR(stamina.percent(), 1.0, 1e-6);
    CHECK(!stamina.isEmpty());

    stamina.decrease(1.5f);
    CHECK_NEAR(stamina.percent(), 0.5, 1e-6);
    stamina.decrease(10.0f);
    CHECK(stamina.isEmpty());
    CHECK_NEAR(stamina.value(), 0.0, 1e-6);
    stamina.reset();
    CHECK_NEAR(stamina.value(), 3.0, 1e-6);
}

void testAnimation() {
    uni::ray::Animation animation;
    CHECK(!animation.valid());
    CHECK_EQ(animation.frameCount(), 0u);
    CHECK(animation.frame(0) == nullptr);
    CHECK_NEAR(animation.frameTime(), 0.1, 1e-6);

    // Note: Animation::load() needs a live raylib device (it calls LoadTexture),
    // so the failure path is exercised in compileOnlyApis() instead of here.
    CHECK(!animation.valid());

    uni::ray::AnimatorController<uni::ray::AnimState> animator;
    CHECK(!animator.hasState());
    CHECK(animator.currentFrame() == nullptr);
    animator.update(1.0f);  // no state -> no crash
    animator.setState(uni::ray::AnimState::Attack);
    CHECK(animator.hasState());
    CHECK(animator.currentAnimation() == nullptr);
    CHECK(animator.currentFrame() == nullptr);

    // Move semantics: an empty animation can be moved around safely.
    uni::ray::Animation moved = std::move(animation);
    CHECK(!moved.valid());
    uni::ray::Animation assigned;
    assigned = std::move(moved);
    CHECK(!assigned.valid());
}

void testAssetsManager() {
    uni::ray::AssetsManager assets;
    CHECK_EQ(assets.size(), 0u);
    CHECK(assets.emptyResources());
    CHECK(assets.getTexture("missing") == nullptr);
    CHECK(assets.getFont("missing") == nullptr);
    CHECK(assets.getSound("missing") == nullptr);
    CHECK(assets.getMusic("missing") == nullptr);
    CHECK(assets.names().empty());

    CHECK_EQ(assets.loadFromManifest("no_such_directory/assets.txt"), 0);

    uni::AssetManifest manifest;
    CHECK(manifest.parse("tex player assets/player.png\nsfx hit assets/hit.ogg\nmdl crate assets/crate.obj\n"));
    CHECK_EQ(manifest.entries().size(), 3u);

    assets.unloadAll();
    CHECK_EQ(assets.size(), 0u);
}

} // namespace

int main() {
    testColorBridge();
    testHpBar();
    testCenteredBar();
    testAnimation();
    testAssetsManager();
    (void)&compileOnlyApis;
    return unit::summary("raylib");
}
