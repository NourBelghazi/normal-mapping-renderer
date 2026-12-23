#pragma once

#include "scene/image.h"
#include "scene/mesh.h"

#include <filesystem>

namespace scene {

struct Material {
    // sRGB colors.
    Image baseColor;
    // Tangent-space normals, linear values, green channel up.
    Image normal;
    // Exponent of the Blinn-Phong highlight: higher is smaller and sharper.
    float shininess = 0.0F;
    float specularStrength = 0.0F;
};

struct Model {
    Mesh mesh;
    Material material;
};

// Loads a glTF file holding one mesh with one textured material. Tangents are always recomputed,
// so that every model goes through the same code. The specular settings are left at zero: glTF
// describes metallic-roughness materials, which Blinn-Phong cannot represent.
[[nodiscard]] Model loadGltfModel(const std::filesystem::path& path);

} // namespace scene
