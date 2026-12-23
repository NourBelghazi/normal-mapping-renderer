#pragma once

#include "gpu/command_list.h"
#include "gpu/constant_buffer.h"
#include "gpu/depth_buffer.h"
#include "gpu/frame_scheduler.h"
#include "gpu/graphics_pipeline.h"
#include "gpu/render_target.h"
#include "gpu/resource.h"
#include "gpu/root_signature.h"
#include "gpu/texture_heap.h"
#include "renderer/view_settings.h"
#include "scene/scene.h"

#include <cstdint>
#include <filesystem>
#include <vector>

namespace gpu {
class CommandQueue;
class Device;
class Uploader;
} // namespace gpu

namespace renderer {

inline constexpr gpu::LinearColor kBackgroundColor = {0.012F, 0.014F, 0.02F, 1.0F};

struct SceneRendererSetup {
    // Its models are copied to the GPU. The camera, light and positions are read at each draw.
    const scene::Scene& scene;
    std::filesystem::path shaderDirectory;
    gpu::Extent targetSize;
};

struct DrawRequest {
    const scene::Scene& scene;
    ViewSettings settings;
};

class SceneRenderer {
public:
    // The device must outlive the renderer.
    SceneRenderer(const gpu::Device& device, gpu::CommandQueue& queue,
                  const SceneRendererSetup& setup);

    // Must match the size of the targets given to draw(). The GPU must be idle.
    void resize(const gpu::Extent& targetSize);

    // Expects the target in ResourceState::RenderTarget, and leaves it bound in that state.
    void draw(const gpu::Frame& frame, const gpu::RenderTarget& target, const DrawRequest& request);

private:
    struct GpuModel {
        gpu::Resource vertices;
        gpu::Resource indices;
        std::uint32_t indexCount;
        gpu::Resource baseColor;
        gpu::Resource normal;
        std::uint64_t textureTable;
    };

    // One pipeline for each side of the split screen.
    struct ViewPipelines {
        gpu::GraphicsPipeline withoutNormalMapping;
        gpu::GraphicsPipeline withNormalMapping;
    };

    void createPipelines(const std::filesystem::path& shaderDirectory);
    [[nodiscard]] GpuModel uploadModel(gpu::Uploader& uploader, const scene::Model& model);
    void bindFrameConstants(gpu::CommandList& commandList, const gpu::Extent& targetSize,
                            const DrawRequest& request);
    void drawBothSides(gpu::CommandList& commandList, const gpu::RenderTarget& target,
                       const DrawRequest& request);
    [[nodiscard]] std::vector<std::uint64_t> pushObjectConstants(const scene::Scene& scene);
    void drawModels(gpu::CommandList& commandList,
                    const std::vector<std::uint64_t>& objectConstants) const;

    const gpu::Device& device_;
    gpu::RootSignature rootSignature_;
    gpu::TextureHeap textures_;
    gpu::ConstantBuffer constants_;
    gpu::DepthBuffer depth_;
    // Indexed by SurfaceView.
    std::vector<ViewPipelines> pipelines_;
    // In the same order as the objects of the scene.
    std::vector<GpuModel> models_;
};

} // namespace renderer
