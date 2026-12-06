//======================================================================
//  uni/tests/test_sfml.cpp -- SFML backend, logic only
//----------------------------------------------------------------------
//  No window is created here (that needs a desktop session), but every
//  class and function of the backend is instantiated in compileOnlyApis()
//  so the header is fully type checked.
//======================================================================
#include <uni/uni-sfml.h>

#include <cstdio>
#include <string>

#include "test_util.h"

namespace {

// Compiled, never called: proves the whole window/drawing API type checks.
void compileOnlyApis(uni::sfml::Window& window, const uni::Mesh& mesh, const uni::Camera& camera,
                     const uni::Image& image) {
    window.clear(uni::color::black);
    window.clear(::sf::Color(1, 2, 3));
    window.update();

    uni::sfml::drawPixel(window, { 1.0f, 2.0f }, uni::color::red);
    uni::sfml::drawLine(window, { 0.0f, 0.0f }, { 10.0f, 10.0f }, uni::color::green);
    uni::sfml::drawTriangle(window, { 0.0f, 0.0f }, { 10.0f, 0.0f }, { 0.0f, 10.0f }, uni::color::blue);
    uni::sfml::drawMesh(window, mesh, camera, uni::Transform{});
    uni::sfml::drawMesh(window, mesh, camera, uni::Transform{}, uni::color::white, true);

    uni::Model model;
    uni::sfml::drawMesh(window, model, camera);

    uni::sfml::ImageSprite sprite(image);
    sprite.setImage(image);
    sprite.draw(window.raw(), { 0.0f, 0.0f }, { 2.0f, 2.0f });

    window.display();
    window.setTitle("uni");
    (void)window.size();
    (void)window.deltaTime();
    (void)window.fps();
    (void)window.isOpen();
    (void)window.isKeyPressed(::sf::Keyboard::Key::A);
    (void)sprite.valid();
    (void)sprite.size();
    (void)sprite.texture();
}

void testColorBridge() {
    const uni::Color source{ 1, 2, 3, 4 };
    const ::sf::Color converted = uni::sfml::toSf(source);
    CHECK_EQ(converted.r, 1);
    CHECK_EQ(converted.g, 2);
    CHECK_EQ(converted.b, 3);
    CHECK_EQ(converted.a, 4);
    CHECK(uni::sfml::fromSf(converted) == source);
}

void testPipeline() {
    uni::Mesh cube = uni::Mesh::cube(1.0f);
    CHECK_EQ(cube.faces.size(), 6u);

    uni::Camera camera;
    camera.position = { 0.0f, 0.0f, -5.0f };
    camera.target = { 0.0f, 0.0f, 0.0f };

    uni::Transform transform;
    transform.rotation = { 0.3f, 0.5f, 0.1f };

    const auto triangles = uni::projectMesh(cube, camera, transform, uni::Vec2i{ 1280, 720 });
    CHECK_EQ(triangles.size(), 12u);

    uni::ShadingOptions shading;
    shading.baseColor = uni::color::orange;
    shading.cullBackFaces = true;
    CHECK(!uni::projectMesh(cube, camera, transform, uni::Vec2i{ 1280, 720 }, shading).empty());
}

void testAssetsManager() {
    uni::sfml::AssetsManager assets;
    CHECK_EQ(assets.size(), 0u);
    CHECK(assets.texture("missing") == nullptr);
    CHECK(assets.font("missing") == nullptr);
    CHECK(assets.sound("missing") == nullptr);
    CHECK(assets.music("missing") == nullptr);
    CHECK(assets.names().empty());

    // A manifest that cannot be opened reports failure instead of throwing.
    CHECK(!assets.loadFromFile("no_such_directory/assets.txt"));

    // In-memory manifest: entries are parsed, textures are not loaded here
    // because that needs a GL context.
    uni::AssetManifest manifest;
    CHECK(manifest.parse("tex player assets/player.png\nfnt ui assets/ui.ttf\n"));
    CHECK_EQ(manifest.entries().size(), 2u);
    CHECK(manifest.contains("player", uni::AssetType::Texture));
}

} // namespace

int main() {
    testColorBridge();
    testPipeline();
    testAssetsManager();
    (void)&compileOnlyApis;
    return unit::summary("sfml");
}
