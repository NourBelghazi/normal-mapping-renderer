#include "scene/model.h"
#include "scene/tangents.h"

#include <cmath>
#include <doctest/doctest.h>

using namespace DirectX;

namespace {

constexpr float kTolerance = 1e-3F;

// A unit square facing +z. As in glTF, v = 0 is the top edge.
scene::Mesh makeUpFacingQuad() {
    constexpr XMFLOAT3 front = {0, 0, 1};
    return {.vertices = {{.position = {0, 1, 0}, .normal = front, .uv = {0, 0}},
                         {.position = {0, 0, 0}, .normal = front, .uv = {0, 1}},
                         {.position = {1, 0, 0}, .normal = front, .uv = {1, 1}},
                         {.position = {1, 1, 0}, .normal = front, .uv = {1, 0}}},
            .indices = {0, 1, 2, 0, 2, 3}};
}

XMVECTOR bitangentOf(const scene::Vertex& vertex) {
    return XMVector3Cross(XMLoadFloat3(&vertex.normal), XMLoadFloat4(&vertex.tangent)) *
           vertex.tangent.w;
}

void checkDirection(FXMVECTOR actual, const XMFLOAT3& expected) {
    CHECK(XMVectorGetX(XMVector3Length(actual - XMLoadFloat3(&expected))) < kTolerance);
}

void checkOrthonormalBasis(const scene::Vertex& vertex) {
    const XMVECTOR tangent = XMLoadFloat4(&vertex.tangent);
    const XMVECTOR normal = XMLoadFloat3(&vertex.normal);
    // A NaN fails every one of these comparisons.
    REQUIRE(std::abs(XMVectorGetX(XMVector3Length(tangent)) - 1.0F) < kTolerance);
    REQUIRE(std::abs(XMVectorGetX(XMVector3Dot(tangent, normal))) < kTolerance);
    REQUIRE(std::abs(vertex.tangent.w) == 1.0F);
}

// How the position changes across a triangle when u or v increases.
struct UvGradients {
    XMVECTOR alongU;
    XMVECTOR alongV;
};

// Solves edge = du * alongU + dv * alongV for two edges of the triangle.
UvGradients computeUvGradients(const scene::Vertex& a, const scene::Vertex& b,
                               const scene::Vertex& c) {
    const XMVECTOR edgeB = XMLoadFloat3(&b.position) - XMLoadFloat3(&a.position);
    const XMVECTOR edgeC = XMLoadFloat3(&c.position) - XMLoadFloat3(&a.position);
    const XMFLOAT2 uvB = {b.uv.x - a.uv.x, b.uv.y - a.uv.y};
    const XMFLOAT2 uvC = {c.uv.x - a.uv.x, c.uv.y - a.uv.y};
    const float determinant = uvB.x * uvC.y - uvC.x * uvB.y;
    return {.alongU = (edgeB * uvC.y - edgeC * uvB.y) / determinant,
            .alongV = (edgeC * uvB.x - edgeB * uvC.x) / determinant};
}

// The bitangent must point up in the image, where v decreases.
float expectedHandedness(const scene::Vertex& vertex, const UvGradients& gradients) {
    const XMVECTOR bitangent = XMVector3Cross(XMLoadFloat3(&vertex.normal), gradients.alongU);
    return XMVectorGetX(XMVector3Dot(bitangent, gradients.alongV)) < 0.0F ? 1.0F : -1.0F;
}

} // namespace

TEST_SUITE("tangents") {
    TEST_CASE("tangent follows u and bitangent follows the green channel, up in the image") {
        scene::Mesh quad = makeUpFacingQuad();
        scene::computeTangents(quad);
        CHECK(quad.vertices.size() == 4);
        for (const scene::Vertex& vertex : quad.vertices) {
            checkOrthonormalBasis(vertex);
            checkDirection(XMLoadFloat4(&vertex.tangent), {1, 0, 0});
            checkDirection(bitangentOf(vertex), {0, 1, 0});
        }
    }

    TEST_CASE("mirrored UVs flip the tangent but keep the bitangent up") {
        scene::Mesh quad = makeUpFacingQuad();
        for (scene::Vertex& vertex : quad.vertices) {
            vertex.uv.x = 1.0F - vertex.uv.x;
        }
        scene::computeTangents(quad);
        for (const scene::Vertex& vertex : quad.vertices) {
            checkOrthonormalBasis(vertex);
            checkDirection(XMLoadFloat4(&vertex.tangent), {-1, 0, 0});
            checkDirection(bitangentOf(vertex), {0, 1, 0});
        }
    }

    TEST_CASE("vertices on a mirror seam are split instead of averaged") {
        // Two quads share the edge x = 1, and u goes up to it then back down.
        scene::Mesh mesh = makeUpFacingQuad();
        constexpr XMFLOAT3 front = {0, 0, 1};
        mesh.vertices.push_back({.position = {2, 0, 0}, .normal = front, .uv = {0, 1}});
        mesh.vertices.push_back({.position = {2, 1, 0}, .normal = front, .uv = {0, 0}});
        mesh.indices.insert(mesh.indices.end(), {3, 2, 4, 3, 4, 5});
        scene::computeTangents(mesh);
        CHECK(mesh.vertices.size() == 8);
        for (const scene::Vertex& vertex : mesh.vertices) {
            checkOrthonormalBasis(vertex);
            CHECK(std::abs(vertex.tangent.x) == doctest::Approx(1.0F));
        }
    }

    TEST_CASE("degenerate triangles still get an orthonormal basis") {
        scene::Mesh mesh = makeUpFacingQuad();
        SUBCASE("no area in space") {
            for (scene::Vertex& vertex : mesh.vertices) {
                vertex.position = {0, 0, 0};
            }
        }
        SUBCASE("no area in UV") {
            for (scene::Vertex& vertex : mesh.vertices) {
                vertex.uv = {0.5F, 0.5F};
            }
        }
        SUBCASE("no area in UV, normal along x") {
            for (scene::Vertex& vertex : mesh.vertices) {
                vertex.uv = {0.5F, 0.5F};
                vertex.normal = {1, 0, 0};
            }
        }
        scene::computeTangents(mesh);
        for (const scene::Vertex& vertex : mesh.vertices) {
            checkOrthonormalBasis(vertex);
        }
    }

    // The tangents stored in the helmet file cannot serve as a reference: their w is always +1,
    // although 23% of the triangles have mirrored UVs. The UV gradients of each triangle can.
    TEST_CASE("the tangents of the helmet agree with the UV gradients of its triangles") {
        const scene::Mesh mesh =
            scene::loadGltfModel(ASSET_DIRECTORY "/sci_fi_helmet/SciFiHelmet.gltf").mesh;
        std::size_t mirroredCount = 0;
        std::size_t sameHandednessCount = 0;
        std::size_t sameDirectionCount = 0;
        for (std::size_t corner = 0; corner < mesh.indices.size(); corner += 3) {
            const scene::Vertex& vertex = mesh.vertices[mesh.indices[corner]];
            const UvGradients gradients =
                computeUvGradients(vertex, mesh.vertices[mesh.indices[corner + 1]],
                                   mesh.vertices[mesh.indices[corner + 2]]);
            const float handedness = expectedHandedness(vertex, gradients);
            mirroredCount += handedness < 0.0F ? 1 : 0;
            sameHandednessCount += handedness == vertex.tangent.w ? 1 : 0;
            // Tangents are averaged between neighbors, so only the general direction must match.
            const float alignment =
                XMVectorGetX(XMVector3Dot(XMLoadFloat4(&vertex.tangent), gradients.alongU));
            sameDirectionCount += alignment > 0.0F ? 1 : 0;
        }
        const auto fraction = [&](std::size_t count) {
            return static_cast<double>(3 * count) / static_cast<double>(mesh.indices.size());
        };
        MESSAGE("mirrored: ", fraction(mirroredCount),
                ", same handedness: ", fraction(sameHandednessCount),
                ", same direction: ", fraction(sameDirectionCount));
        // Otherwise the model would not exercise mirrored UVs at all.
        CHECK(fraction(mirroredCount) > 0.2);
        CHECK(fraction(sameHandednessCount) > 0.99);
        CHECK(fraction(sameDirectionCount) > 0.99);
    }
}
