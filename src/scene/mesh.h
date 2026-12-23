#pragma once

#include <DirectXMath.h>
#include <cstdint>
#include <vector>

namespace scene {

struct Vertex {
    DirectX::XMFLOAT3 position = {};
    DirectX::XMFLOAT3 normal = {};
    DirectX::XMFLOAT2 uv = {};
    // xyz: direction of increasing u. w: +1 or -1, so that bitangent = w * cross(normal, tangent).
    // https://registry.khronos.org/glTF/specs/2.0/glTF-2.0.html#meshes-overview
    DirectX::XMFLOAT4 tangent = {};
};

// Triangle list. Triangles are counter-clockwise when seen from the front.
struct Mesh {
    std::vector<Vertex> vertices;
    std::vector<std::uint32_t> indices;
};

// A horizontal square facing up, centered on the origin. The texture repeats `tiling` times.
[[nodiscard]] Mesh makeGroundPlane(float size, float tiling);

} // namespace scene
