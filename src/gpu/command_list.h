#pragma once

#include <array>
#include <cstdint>
#include <wrl/client.h>

struct ID3D12CommandAllocator;
struct ID3D12GraphicsCommandList;

namespace gpu {

class Device;
class GraphicsPipeline;
struct RenderTarget;

// What the GPU is allowed to do with a resource at a given moment.
enum class ResourceState : std::uint8_t { Present, RenderTarget };

using LinearColor = std::array<float, 4>;

// Records GPU commands. Nothing runs until the list is submitted to a CommandQueue.
class CommandList {
public:
    CommandList(const Device& device, ID3D12CommandAllocator& allocator);
    ~CommandList();
    CommandList(const CommandList&) = delete;
    CommandList& operator=(const CommandList&) = delete;
    CommandList(CommandList&&) = delete;
    CommandList& operator=(CommandList&&) = delete;

    void beginRecording(ID3D12CommandAllocator& allocator);
    void endRecording();

    // Records a barrier: work before it sees the resource in `before`, work after it in `after`.
    void transition(const RenderTarget& target, ResourceState before, ResourceState after);

    // Directs drawing to the whole target. The target must be in ResourceState::RenderTarget.
    void bindRenderTarget(const RenderTarget& target);
    void clear(const RenderTarget& target, const LinearColor& color);
    void bindPipeline(const GraphicsPipeline& pipeline);
    void drawTriangles(std::uint32_t vertexCount);

    [[nodiscard]] ID3D12GraphicsCommandList& native() const { return *list_.Get(); }

private:
    Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> list_;
};

} // namespace gpu
