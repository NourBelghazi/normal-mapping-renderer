#include "scene/scene.h"

#include <cmath>

using namespace DirectX;

namespace scene {
namespace {

constexpr float kGroundSize = 12.0F;
constexpr float kGroundTiling = 4.0F;
constexpr float kGroundShininess = 24.0F;
constexpr float kGroundSpecularStrength = 0.15F;

// Half the height of the helmet, plus a small gap above the ground.
constexpr float kHelmetElevation = 1.6F;
constexpr float kHelmetShininess = 48.0F;
constexpr float kHelmetSpecularStrength = 0.5F;

constexpr float kCameraDistance = 5.0F;
constexpr float kCameraYaw = XMConvertToRadians(35.0F);
constexpr float kCameraPitch = XMConvertToRadians(20.0F);

constexpr OrbitingLight kSideLight = {.azimuth = XMConvertToRadians(95.0F),
                                      .height = 2.4F,
                                      .radius = 4.5F,
                                      .intensity = 24.0F,
                                      .color = {1.0F, 0.95F, 0.88F}};

Object loadHelmet(const std::filesystem::path& directory) {
    Object helmet = {.model = loadGltfModel(directory / "SciFiHelmet.gltf"),
                     .position = {0.0F, kHelmetElevation, 0.0F}};
    helmet.model.material.shininess = kHelmetShininess;
    helmet.model.material.specularStrength = kHelmetSpecularStrength;
    return helmet;
}

Object loadGround(const std::filesystem::path& directory) {
    return {.model = {.mesh = makeGroundPlane(kGroundSize, kGroundTiling),
                      .material = {.baseColor = loadImage(directory / "base_color.jpg"),
                                   .normal = loadImage(directory / "normal.png"),
                                   .shininess = kGroundShininess,
                                   .specularStrength = kGroundSpecularStrength}}};
}

} // namespace

XMFLOAT3 OrbitingLight::position() const {
    return {radius * std::sin(azimuth), height, radius * std::cos(azimuth)};
}

Scene loadShowcaseScene(const std::filesystem::path& assetDirectory) {
    Scene scene = {.camera = OrbitCamera({0.0F, kHelmetElevation, 0.0F}, kCameraDistance),
                   .light = kSideLight};
    scene.camera.rotate(kCameraYaw, kCameraPitch);
    scene.objects.push_back(loadHelmet(assetDirectory / "sci_fi_helmet"));
    scene.objects.push_back(loadGround(assetDirectory / "cobblestone"));
    return scene;
}

} // namespace scene
