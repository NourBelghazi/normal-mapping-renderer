#include "gpu/graphics_pipeline.h"

#include "gpu/device.h"
#include "gpu/error.h"
#include "gpu/formats.h"
#include "gpu/root_signature.h"

#include <d3d12.h>
#include <stdexcept>
#include <vector>

namespace gpu {
namespace {

DXGI_FORMAT floatFormat(std::uint32_t componentCount) {
    switch (componentCount) {
    case 2:
        return DXGI_FORMAT_R32G32_FLOAT;
    case 3:
        return DXGI_FORMAT_R32G32B32_FLOAT;
    case 4:
        return DXGI_FORMAT_R32G32B32A32_FLOAT;
    default:
        throw std::invalid_argument("A vertex attribute must have 2 to 4 components");
    }
}

std::vector<D3D12_INPUT_ELEMENT_DESC>
describeInputLayout(std::span<const VertexAttribute> attributes) {
    std::vector<D3D12_INPUT_ELEMENT_DESC> elements;
    for (const VertexAttribute& attribute : attributes) {
        elements.push_back({.SemanticName = attribute.semantic,
                            .Format = floatFormat(attribute.componentCount),
                            .AlignedByteOffset = attribute.byteOffset,
                            .InputSlotClass = D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA});
    }
    return elements;
}

constexpr D3D12_RASTERIZER_DESC kOpaqueRasterizer = {.FillMode = D3D12_FILL_MODE_SOLID,
                                                     .CullMode = D3D12_CULL_MODE_BACK,
                                                     // As in glTF. D3D12 defaults to clockwise.
                                                     .FrontCounterClockwise = TRUE,
                                                     .DepthClipEnable = TRUE};

constexpr D3D12_DEPTH_STENCIL_DESC kKeepClosest = {.DepthEnable = TRUE,
                                                   .DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ALL,
                                                   .DepthFunc = D3D12_COMPARISON_FUNC_LESS};

D3D12_SHADER_BYTECODE toNativeBytecode(std::span<const std::byte> shader) {
    return {.pShaderBytecode = shader.data(), .BytecodeLength = shader.size()};
}

} // namespace

// Filling this structure is one task, however long it is.
// NOLINTNEXTLINE(readability-function-size)
GraphicsPipeline::GraphicsPipeline(const Device& device, const RootSignature& rootSignature,
                                   const PipelineDescription& description) {
    const std::vector<D3D12_INPUT_ELEMENT_DESC> inputLayout =
        describeInputLayout(description.vertexAttributes);

    D3D12_GRAPHICS_PIPELINE_STATE_DESC state = {};
    state.pRootSignature = &rootSignature.native();
    state.VS = toNativeBytecode(description.vertexShader);
    state.PS = toNativeBytecode(description.pixelShader);
    state.BlendState.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
    state.SampleMask = UINT_MAX;
    state.RasterizerState = kOpaqueRasterizer;
    state.DepthStencilState = kKeepClosest;
    state.InputLayout = {.pInputElementDescs = inputLayout.data(),
                         .NumElements = static_cast<UINT>(inputLayout.size())};
    state.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    state.NumRenderTargets = 1;
    state.RTVFormats[0] = kRenderTargetViewFormat;
    state.DSVFormat = kDepthFormat;
    state.SampleDesc.Count = 1;
    throwIfFailed(device.native().CreateGraphicsPipelineState(&state, IID_PPV_ARGS(&state_)),
                  "Create graphics pipeline state");
}

GraphicsPipeline::~GraphicsPipeline() = default;
GraphicsPipeline::GraphicsPipeline(GraphicsPipeline&&) noexcept = default;
GraphicsPipeline& GraphicsPipeline::operator=(GraphicsPipeline&&) noexcept = default;

} // namespace gpu
