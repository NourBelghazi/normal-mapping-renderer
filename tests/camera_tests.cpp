#include "scene/camera.h"

#include <doctest/doctest.h>

using namespace DirectX;

TEST_SUITE("camera") {
    TEST_CASE("the target is projected to the center of the screen") {
        constexpr XMFLOAT3 target = {1, 2, 3};
        scene::OrbitCamera camera(target, 5.0F);
        camera.rotate(0.7F, 0.4F);
        XMFLOAT3 projected = {};
        XMStoreFloat3(&projected,
                      XMVector3TransformCoord(XMLoadFloat3(&target), camera.viewProjection(1.5F)));
        CHECK(projected.x == doctest::Approx(0.0F).epsilon(1e-4));
        CHECK(projected.y == doctest::Approx(0.0F).epsilon(1e-4));
        CHECK(projected.z > 0.0F);
        CHECK(projected.z < 1.0F);
    }

    TEST_CASE("the camera never passes over the vertical nor under the ground") {
        scene::OrbitCamera camera({0, 0, 0}, 5.0F);
        camera.rotate(0.0F, 10.0F);
        CHECK(camera.position().y < 5.0F);
        CHECK(camera.position().y > 4.9F);
        camera.rotate(0.0F, -10.0F);
        CHECK(camera.position().y > 0.0F);
    }
}
