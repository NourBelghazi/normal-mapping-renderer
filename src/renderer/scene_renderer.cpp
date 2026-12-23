#include "renderer/scene_renderer.h"

#include "gpu/device.h"
#include "gpu/shader.h"
#include "gpu/uploader.h"
#include "scene/mipmaps.h"

#include <DirectXMath.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <span>
#include <string>

using namespace DirectX;

namespace renderer {
namespace {

constexpr float kAmbientIntensity = 0.1F;

// Order of the constant buffers in the root signature.
constexpr std::uint32_t kFrameConstantsIndex = 0;
constexpr std::uint32_t kObjectConstantsIndex = 1;
constexpr std::uint32_t kConstantBufferCount = 2;
constexpr std::uint32_t kTexturesPerModel = 2;

// Keep in sync with shaders/surface.hlsl. HLSL never lets a vector cross a 16-byte boundary, which
// the order of the fields respects.
struct FrameConstants {
    XMFLOAT4X4 viewProjection;
    XMFLOAT3 cameraPosition;
    float reliefStrength;
    XMFLOAT3 lightPosition;
    float lightIntensity;
    XMFLOAT3 lightColor;
    float ambientIntensity;
};
static_assert(offsetof(FrameConstants, lightPosition) == sizeof(XMFLOAT4X4) + sizeof(XMFLOAT4));

struct ObjectConstants {
    XMFLOAT4X4 world;
    float shininess;
    float specularStrength;
};

constexpr std::array<gpu::VertexAttribute, 4> kVertexAttributes = {{
    {.semantic = "POSITION", .componentCount = 3, .byteOffset = offsetof(scene::Vertex, position)},
    {.semantic = "NORMAL", .componentCount = 3, .byteOffset = offsetof(scene::Vertex, normal)},
    {.semantic = "TEXCOORD", .componentCount = 2, .byteOffset = offsetof(scene::Vertex, uv)},
    {.semantic = "TANGENT", .componentCount = 4, .byteOffset = offsetof(scene::Vertex, tangent)},
}};

struct ViewShaders {
    const char* withoutNormalMapping;
    const char* withNormalMapping;
};

// Indexed by SurfaceView. The last three views do not depend on the normal map.
constexpr std::array<ViewShaders, 5> kViewShaders = {{
    {.withoutNormalMapping = "litGeometryNormal", .withNormalMapping = "litMappedNormal"},
    {.withoutNormalMapping = "showGeometryNormal", .withNormalMapping = "showMappedNormal"},
    {.withoutNormalMapping = "showTangent", .withNormalMapping = "showTangent"},
    {.withoutNormalMapping = "showBitangent", .withNormalMapping = "showBitangent"},
    {.withoutNormalMapping = "showUv", .withNormalMapping = "showUv"},
}};

gpu::Resource uploadTexture(gpu::Uploader& uploader, const std::vector<scene::Image>& mipChain,
                            gpu::TextureEncoding encoding) {
    std::vector<gpu::MipLevel> levels;
    levels.reserve(mipChain.size());
    for (const scene::Image& image : mipChain) {
        levels.push_back({.width = image.width, .height = image.height, .rgba = image.rgba});
    }
    return uploader.createTexture(levels, encoding);
}

std::uint32_t splitColumn(float splitPosition, std::uint32_t width) {
    const float column = std::clamp(splitPosition, 0.0F, 1.0F) * static_cast<float>(width);
    return static_cast<std::uint32_t>(std::lround(column));
}

} // namespace

SceneRenderer::SceneRenderer(const gpu::Device& device, gpu::CommandQueue& queue,
                             const SceneRendererSetup& setup)
    : device_(device), rootSignature_(device, {.constantBufferCount = kConstantBufferCount,
                                               .textureCount = kTexturesPerModel}),
      textures_(device, static_cast<std::uint32_t>(setup.scene.objects.size()) * kTexturesPerModel),
      constants_(device), depth_(device, setup.targetSize) {
    createPipelines(setup.shaderDirectory);
    gpu::Uploader uploader(device, queue);
    for (const scene::Object& object : setup.scene.objects) {
        models_.push_back(uploadModel(uploader, object.model));
    }
    uploader.finish();
}

void SceneRenderer::createPipelines(const std::filesystem::path& shaderDirectory) {
    const auto load = [&](const std::string& entryPoint) {
        return gpu::loadShader(shaderDirectory / ("surface." + entryPoint + ".cso"));
    };
    const gpu::ShaderBytecode vertexShader = load("vertexMain");
    const auto createPipeline = [&](const char* pixelEntryPoint) {
        const gpu::ShaderBytecode pixelShader = load(pixelEntryPoint);
        return gpu::GraphicsPipeline(device_, rootSignature_,
                                     {.vertexAttributes = kVertexAttributes,
                                      .vertexShader = vertexShader,
                                      .pixelShader = pixelShader});
    };
    for (const ViewShaders& shaders : kViewShaders) {
        pipelines_.push_back({.withoutNormalMapping = createPipeline(shaders.withoutNormalMapping),
                              .withNormalMapping = createPipeline(shaders.withNormalMapping)});
    }
}

SceneRenderer::GpuModel SceneRenderer::uploadModel(gpu::Uploader& uploader,
                                                   const scene::Model& model) {
    const scene::Mesh& mesh = model.mesh;
    GpuModel result = {
        .vertices = uploader.createBuffer(std::as_bytes(std::span(mesh.vertices))),
        .indices = uploader.createBuffer(std::as_bytes(std::span(mesh.indices))),
        .indexCount = static_cast<std::uint32_t>(mesh.indices.size()),
        .baseColor = uploadTexture(uploader, scene::buildColorMipChain(model.material.baseColor),
                                   gpu::TextureEncoding::Srgb),
        .normal = uploadTexture(uploader, scene::buildNormalMipChain(model.material.normal),
                                gpu::TextureEncoding::Linear),
        .textureTable = 0};
    // The shader finds the base color in t0 and the normal map in t1.
    result.textureTable = textures_.add(result.baseColor);
    textures_.add(result.normal);
    return result;
}

void SceneRenderer::resize(const gpu::Extent& targetSize) {
    depth_ = gpu::DepthBuffer(device_, targetSize);
}

void SceneRenderer::draw(const gpu::Frame& frame, const gpu::RenderTarget& target,
                         const DrawRequest& request) {
    gpu::CommandList& commandList = frame.commandList;
    commandList.bindRenderTarget(target, depth_);
    commandList.clear(target, kBackgroundColor);
    commandList.clear(depth_);

    constants_.beginFrame(frame.index);
    commandList.bindShaderInputs(rootSignature_, textures_);
    bindFrameConstants(commandList, target.size, request);
    drawBothSides(commandList, target, request);
}

void SceneRenderer::drawBothSides(gpu::CommandList& commandList, const gpu::RenderTarget& target,
                                  const DrawRequest& request) {
    const std::vector<std::uint64_t> objectConstants = pushObjectConstants(request.scene);
    const auto drawColumns = [&](const gpu::PixelColumns& columns,
                                 const gpu::GraphicsPipeline& pipeline) {
        if (columns.left == columns.right) {
            return;
        }
        commandList.restrictDrawingTo(columns, target);
        commandList.bindPipeline(pipeline);
        drawModels(commandList, objectConstants);
    };

    const ViewSettings& settings = request.settings;
    const ViewPipelines& pipelines = pipelines_[static_cast<std::size_t>(settings.surfaceView)];
    const std::uint32_t split = splitColumn(settings.splitPosition, target.size.width);
    drawColumns({.left = 0, .right = split}, pipelines.withoutNormalMapping);
    drawColumns({.left = split, .right = target.size.width}, pipelines.withNormalMapping);
}

void SceneRenderer::bindFrameConstants(gpu::CommandList& commandList, const gpu::Extent& targetSize,
                                       const DrawRequest& request) {
    const scene::OrbitCamera& camera = request.scene.camera;
    const scene::OrbitingLight& light = request.scene.light;
    const float aspectRatio =
        static_cast<float>(targetSize.width) / static_cast<float>(targetSize.height);

    FrameConstants constants = {.cameraPosition = camera.position(),
                                .reliefStrength = request.settings.reliefStrength,
                                .lightPosition = light.position(),
                                .lightIntensity = light.intensity,
                                .lightColor = light.color,
                                .ambientIntensity = kAmbientIntensity};
    XMStoreFloat4x4(&constants.viewProjection, camera.viewProjection(aspectRatio));
    commandList.bindConstants(kFrameConstantsIndex, constants_.push(constants));
}

std::vector<std::uint64_t> SceneRenderer::pushObjectConstants(const scene::Scene& scene) {
    std::vector<std::uint64_t> addresses;
    addresses.reserve(scene.objects.size());
    for (const scene::Object& object : scene.objects) {
        ObjectConstants constants = {.shininess = object.model.material.shininess,
                                     .specularStrength = object.model.material.specularStrength};
        XMStoreFloat4x4(&constants.world,
                        XMMatrixTranslationFromVector(XMLoadFloat3(&object.position)));
        addresses.push_back(constants_.push(constants));
    }
    return addresses;
}

void SceneRenderer::drawModels(gpu::CommandList& commandList,
                               const std::vector<std::uint64_t>& objectConstants) const {
    for (std::size_t index = 0; index < models_.size(); ++index) {
        const GpuModel& model = models_[index];
        commandList.bindConstants(kObjectConstantsIndex, objectConstants[index]);
        commandList.bindTextures(rootSignature_, model.textureTable);
        commandList.bindVertices(model.vertices, sizeof(scene::Vertex));
        commandList.bindIndices(model.indices);
        commandList.drawIndexedTriangles(model.indexCount);
    }
}

} // namespace renderer
