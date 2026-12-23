#include "scene/model.h"
#include "scene/tangents.h"

#include <cgltf.h>
#include <format>
#include <memory>
#include <stdexcept>
#include <string_view>

namespace scene {
namespace {

using GltfData = std::unique_ptr<cgltf_data, decltype(&cgltf_free)>;

void require(bool condition, std::string_view problem) {
    if (!condition) {
        throw std::runtime_error(std::format("Unsupported or invalid glTF file: {}", problem));
    }
}

GltfData parseFile(const std::filesystem::path& path) {
    const std::string pathText = path.string();
    const cgltf_options options = {};
    cgltf_data* rawData = nullptr;
    const cgltf_result parseResult = cgltf_parse_file(&options, pathText.c_str(), &rawData);
    GltfData data(rawData, &cgltf_free);
    require(parseResult == cgltf_result_success, pathText + " cannot be read");
    require(cgltf_load_buffers(&options, data.get(), pathText.c_str()) == cgltf_result_success,
            "its binary buffer cannot be read");
    require(cgltf_validate(data.get()) == cgltf_result_success, "validation failed");
    return data;
}

const cgltf_primitive& onlyPrimitive(const cgltf_data& data) {
    require(data.meshes_count == 1 && data.meshes[0].primitives_count == 1,
            "expected one mesh with one primitive");
    const cgltf_primitive& primitive = data.meshes[0].primitives[0];
    require(primitive.type == cgltf_primitive_type_triangles, "expected triangles");
    require(primitive.indices != nullptr, "expected indices");
    require(primitive.material != nullptr, "expected a material");
    return primitive;
}

const cgltf_accessor& findAttribute(const cgltf_primitive& primitive, cgltf_attribute_type type) {
    const cgltf_accessor* const accessor = cgltf_find_accessor(&primitive, type, 0);
    require(accessor != nullptr, "expected positions, normals and texture coordinates");
    return *accessor;
}

std::vector<Vertex> readVertices(const cgltf_primitive& primitive) {
    const cgltf_accessor& positions = findAttribute(primitive, cgltf_attribute_type_position);
    const cgltf_accessor& normals = findAttribute(primitive, cgltf_attribute_type_normal);
    const cgltf_accessor& uvs = findAttribute(primitive, cgltf_attribute_type_texcoord);

    std::vector<Vertex> vertices(positions.count);
    for (std::size_t index = 0; index < vertices.size(); ++index) {
        Vertex& vertex = vertices[index];
        const bool isRead = cgltf_accessor_read_float(&positions, index, &vertex.position.x, 3) &&
                            cgltf_accessor_read_float(&normals, index, &vertex.normal.x, 3) &&
                            cgltf_accessor_read_float(&uvs, index, &vertex.uv.x, 2);
        require(isRead, "a vertex attribute cannot be read");
    }
    return vertices;
}

std::vector<std::uint32_t> readIndices(const cgltf_accessor& accessor) {
    std::vector<std::uint32_t> indices(accessor.count);
    for (std::size_t position = 0; position < indices.size(); ++position) {
        indices[position] =
            static_cast<std::uint32_t>(cgltf_accessor_read_index(&accessor, position));
    }
    return indices;
}

Image readTexture(const cgltf_texture_view& view, const std::filesystem::path& directory) {
    require(view.texture != nullptr && view.texture->image != nullptr &&
                view.texture->image->uri != nullptr,
            "expected base color and normal textures stored as separate files");
    return loadImage(directory / view.texture->image->uri);
}

} // namespace

Model loadGltfModel(const std::filesystem::path& path) {
    const GltfData data = parseFile(path);
    const cgltf_primitive& primitive = onlyPrimitive(*data);
    const cgltf_material& material = *primitive.material;
    const std::filesystem::path directory = path.parent_path();

    Model model = {
        .mesh = {.vertices = readVertices(primitive), .indices = readIndices(*primitive.indices)},
        .material = {.baseColor =
                         readTexture(material.pbr_metallic_roughness.base_color_texture, directory),
                     .normal = readTexture(material.normal_texture, directory)}};
    computeTangents(model.mesh);
    return model;
}

} // namespace scene
