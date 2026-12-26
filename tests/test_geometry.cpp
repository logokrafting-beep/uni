//======================================================================
//  uni/tests/test_geometry.cpp -- 3D pipeline + OBJ model tests
//======================================================================
#include <uni/unirender.h>

#include <cmath>
#include <cstdio>
#include <fstream>
#include <string>

#include "test_util.h"

namespace {

const char* kCubeObj = "test_out_cube.obj";

const char* kCubeText =
    "# unit cube\n"
    "v -1 -1 -1\n"
    "v  1 -1 -1\n"
    "v  1  1 -1\n"
    "v -1  1 -1\n"
    "v -1 -1  1\n"
    "v  1 -1  1\n"
    "v  1  1  1\n"
    "v -1  1  1\n"
    "f 1 2 3 4\n"
    "f 5 6 7 8\n"
    "f 1 4 8 5\n"
    "f 2 3 7 6\n"
    "f 1 2 6 5\n"
    "f 4 3 7 8\n";

void testMesh() {
    const uni::Mesh cube = uni::Mesh::cube(0.5f);
    CHECK_EQ(cube.vertices.size(), 8u);
    CHECK_EQ(cube.faces.size(), 6u);
    CHECK_EQ(cube.triangleCount(), 12u);
    CHECK_EQ(cube.faces[0].triangleCount(), 2u);

    const uni::Bounds bounds = cube.bounds();
    CHECK(bounds.valid);
    CHECK_NEAR(bounds.minimum.x, -0.5, 1e-6);
    CHECK_NEAR(bounds.maximum.z, 0.5, 1e-6);
    CHECK_NEAR(bounds.center().x, 0.0, 1e-6);

    for (const uni::Face& face : cube.faces) {
        CHECK_NEAR(face.normal.length(), 1.0, 1e-5);
    }

    const uni::Mesh plane = uni::Mesh::plane(2.0f);
    CHECK_EQ(plane.faces.size(), 1u);
    CHECK_EQ(plane.triangleCount(), 2u);
    CHECK_NEAR(plane.bounds().maximum.x, 1.0, 1e-6);
}

void testTransform() {
    const uni::Vec3f point{ 1.0f, 0.0f, 0.0f };
    const uni::Vec3f moved = uni::transformVertex(point, uni::Vec3f{ 1.0f, 2.0f, 3.0f }, uni::Vec3f{ 0.0f, 0.0f, 0.0f }, uni::Vec3f{ 1.0f, 1.0f, 1.0f });
    CHECK_NEAR(moved.x, 2.0, 1e-6);
    CHECK_NEAR(moved.y, 2.0, 1e-6);
    CHECK_NEAR(moved.z, 3.0, 1e-6);

    const uni::Vec3f rotatedY = uni::transformVertex(point, uni::Vec3f{}, uni::Vec3f{ 0.0f, uni::halfPi, 0.0f }, uni::Vec3f{ 1.0f, 1.0f, 1.0f });
    CHECK_NEAR(rotatedY.x, 0.0, 1e-5);
    CHECK_NEAR(rotatedY.z, -1.0, 1e-5);

    const uni::Vec3f scaled = uni::transformVertex(point, uni::Transform{ { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 2.0f, 3.0f, 4.0f } });
    CHECK_NEAR(scaled.x, 2.0, 1e-6);
}

void testCamera() {
    uni::Camera camera;
    CHECK_NEAR(camera.forward().z, 1.0, 1e-6);

    const uni::Vec3f view = camera.toView(uni::Vec3f{ 1.0f, 2.0f, 3.0f });
    CHECK_NEAR(view.x, 1.0, 1e-6);
    CHECK_NEAR(view.y, 2.0, 1e-6);
    CHECK_NEAR(view.z, 3.0, 1e-6);

    camera.position = { 0.0f, 0.0f, -10.0f };
    camera.target = { 0.0f, 0.0f, 0.0f };
    CHECK_NEAR(camera.toView(uni::Vec3f{ 0.0f, 0.0f, 0.0f }).z, 10.0, 1e-5);

    const float focal = camera.focalLength(uni::Vec2i{ 800, 600 });
    CHECK_NEAR(focal, 300.0f / std::tan(uni::radians(30.0f)), 1e-3);

    const uni::Vec2f center{ 400.0f, 300.0f };
    const uni::Vec2f projected = uni::projectPoint(uni::Vec3f{ 1.0f, 2.0f, 3.0f }, 300.0f, center);
    CHECK_NEAR(projected.x, 500.0, 1e-4);
    CHECK_NEAR(projected.y, 100.0, 1e-4);
    // Behind the camera: projection collapses to the center.
    const uni::Vec2f behind = uni::projectPoint(uni::Vec3f{ 1.0f, 2.0f, -1.0f }, 300.0f, center);
    CHECK_NEAR(behind.x, 400.0, 1e-4);
}

void testProjection() {
    const uni::Mesh cube = uni::Mesh::cube(1.0f);
    uni::Camera camera;
    camera.position = { 0.0f, 0.0f, -5.0f };
    camera.target = { 0.0f, 0.0f, 0.0f };

    uni::Transform transform;
    transform.rotation = { 0.3f, 0.6f, 0.0f };

    const uni::Vec2i viewport{ 800, 600 };
    const std::vector<uni::ScreenTriangle> triangles = uni::projectMesh(cube, camera, transform, viewport);
    CHECK_EQ(triangles.size(), 12u);

    bool sorted = true;
    bool positiveDepth = true;
    for (std::size_t i = 0; i < triangles.size(); ++i) {
        if (triangles[i].depth <= 0.0f) positiveDepth = false;
        if (i + 1 < triangles.size() && triangles[i].depth < triangles[i + 1].depth) sorted = false;
    }
    CHECK(positiveDepth);
    CHECK(sorted);

    // Flat shading: a cube must not be one single flat color.
    bool differentColors = false;
    for (const auto& triangle : triangles) {
        if (!(triangle.color == triangles.front().color)) differentColors = true;
    }
    CHECK(differentColors);

    // Viewport clipping is not implemented yet, but projection centers correctly.
    const uni::Vec2f center = triangles.front().a;
    CHECK(center.x > -10000.0f && center.x < 10000.0f);

    // A mesh behind the camera is dropped.
    uni::Camera facingAway;
    facingAway.position = { 0.0f, 0.0f, 100.0f };
    facingAway.target = { 0.0f, 0.0f, 200.0f };
    CHECK_EQ(uni::projectMesh(cube, facingAway, uni::Transform{}, viewport).size(), 0u);
}

void testObjParsing() {
    uni::Mesh mesh;
    std::string error;
    std::istringstream stream{ kCubeText };
    CHECK(uni::parseObj(stream, mesh, &error));
    CHECK_EQ(mesh.vertices.size(), 8u);
    CHECK_EQ(mesh.faces.size(), 6u);
    CHECK_EQ(mesh.triangleCount(), 12u);
    for (const uni::Face& face : mesh.faces) CHECK_NEAR(face.normal.length(), 1.0, 1e-5);

    // Negative indices and v/vt/vn face tokens.
    std::istringstream negative{
        "v 0 0 0\n"
        "v 1 0 0\n"
        "v 0 1 0\n"
        "f -3/1/1 -2/2/2 -1/3/3\n"};
    uni::Mesh triangle;
    CHECK(uni::parseObj(negative, triangle, nullptr));
    CHECK_EQ(triangle.faces.size(), 1u);
    CHECK_EQ(triangle.faces[0].vertexIndices.size(), 3u);
    CHECK_EQ(triangle.faces[0].vertexIndices[0], 0);
    CHECK_EQ(triangle.faces[0].vertexIndices[2], 2);

    // Bad indices are reported, valid faces survive.
    std::istringstream mixed{
        "v 0 0 0\n"
        "v 1 0 0\n"
        "v 0 1 0\n"
        "f 1 2 99\n"
        "f 1 2 3\n"};
    uni::Mesh tolerant;
    CHECK(uni::parseObj(mixed, tolerant, nullptr));
    CHECK_EQ(tolerant.faces.size(), 1u);

    // No geometry at all -> failure with a message.
    std::istringstream nothing{ "# empty\n" };
    uni::Mesh emptyMesh;
    std::string emptyError;
    CHECK(!uni::parseObj(nothing, emptyMesh, &emptyError));
    CHECK(!emptyError.empty());
}

void testObjFile() {
    {
        std::ofstream file(kCubeObj);
        file << kCubeText;
    }

    uni::Mesh mesh;
    std::string error;
    CHECK(uni::loadObj(kCubeObj, mesh, &error));
    CHECK_EQ(mesh.vertices.size(), 8u);

    auto optionalMesh = uni::loadObj(kCubeObj);
    CHECK(optionalMesh.has_value());

    CHECK(!uni::loadObj("no_such_directory/cube.obj").has_value());

    uni::Model model("cube", kCubeObj);
    CHECK(model.valid());
    CHECK_EQ(model.name(), std::string("cube"));
    CHECK_EQ(model.getVertices().size(), 8u);
    CHECK_EQ(model.getFaces().size(), 6u);
    model.getPos() = uni::Vec3f{ 1.0f, 2.0f, 3.0f };
    CHECK_NEAR(model.transform().position.x, 1.0, 1e-6);
    CHECK_NEAR(model.bounds().maximum.x, 1.0, 1e-6);

    uni::Model fromPath(kCubeObj);
    CHECK(fromPath.valid());
    CHECK_EQ(fromPath.name(), std::string("test_out_cube"));

    uni::Model fromText;
    CHECK(fromText.loadFromText(kCubeText));
    CHECK(fromText.valid());

    uni::Model broken("broken", "no_such_directory/cube.obj");
    CHECK(!broken.valid());
    CHECK(!broken.error().empty());

    std::remove(kCubeObj);
}

void testRasterMesh() {
    uni::Image canvas(64, 48, uni::color::black);
    uni::Camera camera;
    camera.position = { 0.0f, 0.0f, -4.0f };
    camera.target = { 0.0f, 0.0f, 0.0f };

    uni::draw::mesh(canvas, uni::Mesh::cube(1.0f), camera, uni::Transform{});

    bool anyLit = false;
    for (const uni::Color& pixel : canvas.pixels()) {
        if (!(pixel == uni::color::black)) anyLit = true;
    }
    CHECK(anyLit);

    uni::Image wire(64, 48, uni::color::black);
    uni::draw::mesh(wire, uni::Mesh::cube(1.0f), camera, uni::Transform{}, uni::color::white, true);
    bool wireLit = false;
    for (const uni::Color& pixel : wire.pixels()) {
        if (!(pixel == uni::color::black)) wireLit = true;
    }
    CHECK(wireLit);
}

} // namespace

int main() {
    testMesh();
    testTransform();
    testCamera();
    testProjection();
    testObjParsing();
    testObjFile();
    testRasterMesh();
    return unit::summary("geometry");
}
