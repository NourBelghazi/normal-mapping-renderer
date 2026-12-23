#pragma once

#include "scene/camera.h"
#include "scene/model.h"

#include <DirectXMath.h>
#include <filesystem>
#include <vector>

namespace scene {

// A point light circling the vertical axis.
struct OrbitingLight {
    float azimuth = 0.0F;
    float height = 0.0F;
    float radius = 0.0F;
    float intensity = 0.0F;
    DirectX::XMFLOAT3 color = {1.0F, 1.0F, 1.0F};

    [[nodiscard]] DirectX::XMFLOAT3 position() const;
};

struct Object {
    Model model;
    DirectX::XMFLOAT3 position = {};
};

struct Scene {
    std::vector<Object> objects;
    OrbitCamera camera;
    OrbitingLight light;
};

// The helmet above a cobblestone ground, lit from the side to bring out the relief.
[[nodiscard]] Scene loadShowcaseScene(const std::filesystem::path& assetDirectory);

} // namespace scene
