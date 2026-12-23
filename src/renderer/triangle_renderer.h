#pragma once

#include "gpu/graphics_pipeline.h"

#include <filesystem>

namespace gpu {
class CommandList;
class Device;
struct RenderTarget;
} // namespace gpu

namespace renderer {

class TriangleRenderer {
public:
    TriangleRenderer(const gpu::Device& device, const std::filesystem::path& shaderDirectory);

    // Expects the target in ResourceState::Present, and leaves it in that state.
    void draw(gpu::CommandList& commandList, const gpu::RenderTarget& target) const;

private:
    gpu::GraphicsPipeline pipeline_;
};

} // namespace renderer
