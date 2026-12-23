#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <wrl/client.h>

struct ID3D12PipelineState;

namespace gpu {

class Device;
class RootSignature;

// One field of a vertex, made of 32-bit floats.
struct VertexAttribute {
    const char* semantic = nullptr;
    // From 2 to 4.
    std::uint32_t componentCount = 0;
    std::uint32_t byteOffset = 0;
};

struct PipelineDescription {
    std::span<const VertexAttribute> vertexAttributes;
    std::span<const std::byte> vertexShader;
    std::span<const std::byte> pixelShader;
};

// Shaders and fixed-function state, validated together once at creation.
class GraphicsPipeline {
public:
    GraphicsPipeline(const Device& device, const RootSignature& rootSignature,
                     const PipelineDescription& description);
    ~GraphicsPipeline();
    GraphicsPipeline(const GraphicsPipeline&) = delete;
    GraphicsPipeline& operator=(const GraphicsPipeline&) = delete;
    GraphicsPipeline(GraphicsPipeline&&) noexcept;
    GraphicsPipeline& operator=(GraphicsPipeline&&) noexcept;

    [[nodiscard]] ID3D12PipelineState& native() const { return *state_.Get(); }

private:
    Microsoft::WRL::ComPtr<ID3D12PipelineState> state_;
};

} // namespace gpu
