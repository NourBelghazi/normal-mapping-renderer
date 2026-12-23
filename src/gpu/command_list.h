#pragma once

#include <array>
#include <cstdint>
#include <wrl/client.h>

struct ID3D12CommandAllocator;
struct ID3D12GraphicsCommandList;
struct ID3D12Resource;

namespace gpu {

class DepthBuffer;
class Device;
class GraphicsPipeline;
class Resource;
class RootSignature;
class TextureHeap;
struct RenderTarget;

// What the GPU is allowed to do with a resource at a given moment.
enum class ResourceState : std::uint8_t {
    Present,
    RenderTarget,
    CopySource,
    CopyDestination,
    PixelShaderResource
};

using LinearColor = std::array<float, 4>;

// Vertical band of the target, from `left` included to `right` excluded.
struct PixelColumns {
    std::uint32_t left = 0;
    std::uint32_t right = 0;
};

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
    void transition(ID3D12Resource& resource, ResourceState before, ResourceState after);

    // Directs drawing to the whole target, which must be in ResourceState::RenderTarget.
    void bindRenderTarget(const RenderTarget& target);
    void bindRenderTarget(const RenderTarget& target, const DepthBuffer& depth);
    void restrictDrawingTo(const PixelColumns& columns, const RenderTarget& target);
    void clear(const RenderTarget& target, const LinearColor& color);
    void clear(const DepthBuffer& depth);

    void bindShaderInputs(const RootSignature& rootSignature, const TextureHeap& textures);
    // The index is that of the shader register, and the address comes from a ConstantBuffer.
    void bindConstants(std::uint32_t bufferIndex, std::uint64_t gpuAddress);
    // The address comes from the TextureHeap given to bindShaderInputs.
    void bindTextures(const RootSignature& rootSignature, std::uint64_t gpuAddress);

    void bindPipeline(const GraphicsPipeline& pipeline);
    void bindVertices(const Resource& buffer, std::uint32_t vertexByteCount);
    // The indices are 32-bit.
    void bindIndices(const Resource& buffer);
    void drawIndexedTriangles(std::uint32_t indexCount);

    [[nodiscard]] ID3D12GraphicsCommandList& native() const { return *list_.Get(); }

private:
    Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> list_;
};

} // namespace gpu
