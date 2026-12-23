#include "scene/tangents.h"

#include <cmath>
#include <mikktspace.h>
#include <span>
#include <stdexcept>
#include <string_view>
#include <unordered_map>

using namespace DirectX;

namespace scene {
namespace {

constexpr int kTriangleCornerCount = 3;

// MikkTSpace works on corners: three vertices per triangle, none of them shared.
std::vector<Vertex> unshareVertices(const Mesh& mesh) {
    std::vector<Vertex> corners;
    corners.reserve(mesh.indices.size());
    for (const std::uint32_t index : mesh.indices) {
        corners.push_back(mesh.vertices[index]);
    }
    return corners;
}

Mesh shareIdenticalVertices(std::span<const Vertex> corners) {
    static_assert(sizeof(Vertex) == 2 * sizeof(XMFLOAT3) + sizeof(XMFLOAT2) + sizeof(XMFLOAT4),
                  "Padding would break the byte comparison");
    Mesh mesh;
    mesh.indices.reserve(corners.size());
    std::unordered_map<std::string_view, std::uint32_t> indexOfVertex;
    for (const Vertex& corner : corners) {
        const std::string_view bytes(reinterpret_cast<const char*>(&corner), sizeof(corner));
        const auto nextIndex = static_cast<std::uint32_t>(mesh.vertices.size());
        const auto [entry, isNew] = indexOfVertex.try_emplace(bytes, nextIndex);
        if (isNew) {
            mesh.vertices.push_back(corner);
        }
        mesh.indices.push_back(entry->second);
    }
    return mesh;
}

XMVECTOR anyPerpendicular(FXMVECTOR normal) {
    // Crossing with the axis least aligned with the normal cannot give a null vector.
    constexpr float mostlyAlignedCosine = 0.9F;
    const bool isAlongX = std::abs(XMVectorGetX(normal)) > mostlyAlignedCosine;
    const XMVECTOR axis = isAlongX ? XMVectorSet(0, 1, 0, 0) : XMVectorSet(1, 0, 0, 0);
    return XMVector3Normalize(XMVector3Cross(axis, normal));
}

// MikkTSpace returns an arbitrary tangent, possibly parallel to the normal, for degenerate
// triangles. The shader needs an orthonormal basis everywhere.
XMVECTOR orthonormalTangent(FXMVECTOR tangent, FXMVECTOR normal) {
    const XMVECTOR projected = tangent - normal * XMVector3Dot(tangent, normal);
    constexpr float smallestUsableLength = 1e-4F;
    const float length = XMVectorGetX(XMVector3Length(projected));
    // Written so that a NaN length also takes the fallback.
    return length > smallestUsableLength ? projected / length : anyPerpendicular(normal);
}

std::span<Vertex>& cornersOf(const SMikkTSpaceContext* context) {
    return *static_cast<std::span<Vertex>*>(context->m_pUserData);
}

Vertex& cornerAt(const SMikkTSpaceContext* context, int face, int corner) {
    return cornersOf(context)[static_cast<std::size_t>(face) * kTriangleCornerCount + corner];
}

int countFaces(const SMikkTSpaceContext* context) {
    return static_cast<int>(cornersOf(context).size()) / kTriangleCornerCount;
}

int countFaceCorners(const SMikkTSpaceContext* /*context*/, int /*face*/) {
    return kTriangleCornerCount;
}

// The parameters of the callbacks below are imposed by MikkTSpace.
void readPosition(const SMikkTSpaceContext* context, float* position, int face, // NOLINT
                  int corner) {
    XMStoreFloat3(reinterpret_cast<XMFLOAT3*>(position),
                  XMLoadFloat3(&cornerAt(context, face, corner).position));
}

void readNormal(const SMikkTSpaceContext* context, float* normal, int face, // NOLINT
                int corner) {
    XMStoreFloat3(reinterpret_cast<XMFLOAT3*>(normal),
                  XMLoadFloat3(&cornerAt(context, face, corner).normal));
}

void readUv(const SMikkTSpaceContext* context, float* uv, int face, int corner) { // NOLINT
    XMStoreFloat2(reinterpret_cast<XMFLOAT2*>(uv),
                  XMLoadFloat2(&cornerAt(context, face, corner).uv));
}

void writeTangent(const SMikkTSpaceContext* context, const float* tangent, float sign, // NOLINT
                  int face, int corner) {
    Vertex& vertex = cornerAt(context, face, corner);
    const XMVECTOR direction = orthonormalTangent(
        XMLoadFloat3(reinterpret_cast<const XMFLOAT3*>(tangent)), XMLoadFloat3(&vertex.normal));
    // MikkTSpace assumes that v grows upwards. In glTF and D3D12 it grows downwards, while the
    // green channel still points up, so the bitangent has to be reversed.
    XMStoreFloat4(&vertex.tangent, XMVectorSetW(direction, -sign));
}

} // namespace

void computeTangents(Mesh& mesh) {
    std::vector<Vertex> corners = unshareVertices(mesh);
    std::span<Vertex> cornerView(corners);

    SMikkTSpaceInterface callbacks = {.m_getNumFaces = countFaces,
                                      .m_getNumVerticesOfFace = countFaceCorners,
                                      .m_getPosition = readPosition,
                                      .m_getNormal = readNormal,
                                      .m_getTexCoord = readUv,
                                      .m_setTSpaceBasic = writeTangent};
    const SMikkTSpaceContext context = {.m_pInterface = &callbacks, .m_pUserData = &cornerView};
    if (genTangSpaceDefault(&context) == 0) {
        throw std::runtime_error("Generate tangents with MikkTSpace failed");
    }
    mesh = shareIdenticalVertices(corners);
}

} // namespace scene
