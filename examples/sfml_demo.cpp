//======================================================================
//  uni/examples/sfml_demo.cpp -- SFML 3 window + 3D + an image sprite
//----------------------------------------------------------------------
//  Interactive: run it and close the window (or press ESC).
//
//  Build (MSVC), adjusting the SFML path:
//      cl /std:c++17 /EHsc /MD /I.. /IC:\SFML\include sfml_demo.cpp ^
//         /link /LIBPATH:C:\SFML\lib sfml-graphics.lib sfml-window.lib sfml-system.lib
//
//  The CPU renderer and SFML share the same 3D pipeline, so a mesh rendered
//  into a uni::Image and a mesh drawn through sf::VertexArray look identical.
//======================================================================
#include <uni/uni-sfml.h>

#include <cmath>
#include <cstdio>

namespace {

uni::Image makeBadge(int size) {
    uni::Image image(size, size, uni::color::transparent);
    const uni::Vec2f center{ static_cast<float>(size) * 0.5f, static_cast<float>(size) * 0.5f };
    const float radius = static_cast<float>(size) * 0.45f;

    uni::draw::circleFilled(image, center, radius, uni::color::darkGray.withAlpha(0.85f));
    uni::draw::circleOutline(image, center, radius, uni::color::lightGray);
    uni::draw::circleFilled(image, center, radius * 0.45f, uni::color::orange);
    for (int i = 0; i < 8; ++i) {
        const float angle = uni::tau * static_cast<float>(i) / 8.0f;
        const uni::Vec2f from{ center.x + std::cos(angle) * radius * 0.55f, center.y + std::sin(angle) * radius * 0.55f };
        const uni::Vec2f to{ center.x + std::cos(angle) * radius * 0.95f, center.y + std::sin(angle) * radius * 0.95f };
        uni::draw::line(image, from, to, uni::color::lightGray);
    }
    return image;
}

} // namespace

int main() {
    uni::initLocale();

    uni::sfml::Window window(1280, 720, "uni :: SFML backend");

    uni::Mesh cube = uni::Mesh::cube(1.0f);
    uni::Camera camera;
    camera.position = { 0.0f, 0.0f, -4.5f };
    camera.target = { 0.0f, 0.0f, 0.0f };
    camera.fovDegrees = 55.0f;

    const uni::Image badgeImage = makeBadge(128);
    uni::sfml::ImageSprite badge;
    if (!badge.setImage(badgeImage)) {
        uni::log(uni::LOG_WARNING, "could not upload the badge texture");
    }

    uni::ShadingOptions shading;
    shading.baseColor = uni::color::orange;
    shading.ambient = 0.25f;

    float angle = 0.0f;
    while (window.isOpen()) {
        window.update();
        angle += window.deltaTime() * 0.8f;

        window.clear(uni::Color{ 16, 16, 24, 255 });

        uni::Transform cubeTransform;
        cubeTransform.rotation = { 0.35f, angle, 0.12f };
        uni::sfml::drawMesh(window, cube, camera, cubeTransform, shading);

        uni::Transform wireTransform;
        wireTransform.position = { 2.2f, 0.6f, 0.0f };
        wireTransform.rotation = { angle * 0.5f, angle, 0.0f };
        uni::sfml::drawMesh(window, cube, camera, wireTransform, uni::color::skyBlue, true);

        if (badge.valid()) badge.draw(window.raw(), { 24.0f, 24.0f });

        window.display();
    }

    std::printf("sfml demo closed\n");
    return 0;
}
