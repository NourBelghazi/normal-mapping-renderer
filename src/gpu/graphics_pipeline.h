#pragma once

#include <wrl/client.h>

struct ID3D12PipelineState;
struct ID3D12RootSignature;

namespace gpu {

class Device;
struct ShaderProgram;

// Shaders and fixed-function state, validated together once at creation.
class GraphicsPipeline {
public:
    GraphicsPipeline(const Device& device, const ShaderProgram& shaders);
    ~GraphicsPipeline();
    GraphicsPipeline(const GraphicsPipeline&) = delete;
    GraphicsPipeline& operator=(const GraphicsPipeline&) = delete;
    GraphicsPipeline(GraphicsPipeline&&) = delete;
    GraphicsPipeline& operator=(GraphicsPipeline&&) = delete;

    [[nodiscard]] ID3D12RootSignature& rootSignature() const { return *rootSignature_.Get(); }
    [[nodiscard]] ID3D12PipelineState& state() const { return *state_.Get(); }

private:
    void createRootSignature(const Device& device);
    void createState(const Device& device, const ShaderProgram& shaders);

    Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature_;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> state_;
};

} // namespace gpu
