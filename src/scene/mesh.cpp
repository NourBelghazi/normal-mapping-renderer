#include "scene/mesh.h"

#include "scene/tangents.h"

namespace scene {

Mesh makeGroundPlane(float size, float tiling) {
    const float edge = size / 2.0F;
    constexpr DirectX::XMFLOAT3 up = {0.0F, 1.0F, 0.0F};
    Mesh plane = {
        .vertices = {{.position = {-edge, 0.0F, -edge}, .normal = up, .uv = {0, 0}},
                     {.position = {-edge, 0.0F, edge}, .normal = up, .uv = {0, tiling}},
                     {.position = {edge, 0.0F, edge}, .normal = up, .uv = {tiling, tiling}},
                     {.position = {edge, 0.0F, -edge}, .normal = up, .uv = {tiling, 0}}},
        .indices = {0, 1, 2, 0, 2, 3}};
    computeTangents(plane);
    return plane;
}

} // namespace scene
