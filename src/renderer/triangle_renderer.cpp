#include "renderer/triangle_renderer.h"

#include "gpu/command_list.h"
#include "gpu/render_target.h"
#include "gpu/shader_program.h"

#include <cstdint>

namespace renderer {
namespace {

constexpr gpu::LinearColor kBackgroundColor = {0.01F, 0.01F, 0.02F, 1.0F};
constexpr std::uint32_t kTriangleVertexCount = 3;

} // namespace

TriangleRenderer::TriangleRenderer(const gpu::Device& device,
                                   const std::filesystem::path& shaderDirectory)
    : pipeline_(device, gpu::loadShaderProgram(shaderDirectory, "triangle")) {}

void TriangleRenderer::draw(gpu::CommandList& commandList, const gpu::RenderTarget& target) const {
    commandList.transition(target, gpu::ResourceState::Present, gpu::ResourceState::RenderTarget);

    commandList.bindRenderTarget(target);
    commandList.clear(target, kBackgroundColor);
    commandList.bindPipeline(pipeline_);
    commandList.drawTriangles(kTriangleVertexCount);

    commandList.transition(target, gpu::ResourceState::RenderTarget, gpu::ResourceState::Present);
}

} // namespace renderer
