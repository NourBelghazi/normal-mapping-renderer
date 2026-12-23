#include "gpu/graphics_pipeline.h"

#include "gpu/device.h"
#include "gpu/error.h"
#include "gpu/formats.h"
#include "gpu/shader_program.h"

#include <d3d12.h>

using Microsoft::WRL::ComPtr;

namespace gpu {
namespace {

D3D12_SHADER_BYTECODE bytecodeOf(const std::vector<std::byte>& shader) {
    return {.pShaderBytecode = shader.data(), .BytecodeLength = shader.size()};
}

} // namespace

GraphicsPipeline::GraphicsPipeline(const Device& device, const ShaderProgram& shaders) {
    createRootSignature(device);
    createState(device, shaders);
}

GraphicsPipeline::~GraphicsPipeline() = default;

void GraphicsPipeline::createRootSignature(const Device& device) {
    // Empty: the triangle shader reads no buffer and no texture.
    const D3D12_ROOT_SIGNATURE_DESC description = {};
    ComPtr<ID3DBlob> serialized;
    throwIfFailed(D3D12SerializeRootSignature(&description, D3D_ROOT_SIGNATURE_VERSION_1_0,
                                              &serialized, nullptr),
                  "Serialize root signature");
    throwIfFailed(device.native().CreateRootSignature(0, serialized->GetBufferPointer(),
                                                      serialized->GetBufferSize(),
                                                      IID_PPV_ARGS(&rootSignature_)),
                  "Create root signature");
}

// Filling this structure is one task, however long it is.
// NOLINTNEXTLINE(readability-function-size)
void GraphicsPipeline::createState(const Device& device, const ShaderProgram& shaders) {
    D3D12_GRAPHICS_PIPELINE_STATE_DESC description = {};
    description.pRootSignature = rootSignature_.Get();
    description.VS = bytecodeOf(shaders.vertex);
    description.PS = bytecodeOf(shaders.pixel);
    description.BlendState.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
    description.SampleMask = UINT_MAX;
    description.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;
    description.RasterizerState.CullMode = D3D12_CULL_MODE_BACK;
    // Same convention as glTF. D3D12's default is clockwise.
    description.RasterizerState.FrontCounterClockwise = TRUE;
    description.RasterizerState.DepthClipEnable = TRUE;
    description.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    description.NumRenderTargets = 1;
    description.RTVFormats[0] = kRenderTargetViewFormat;
    description.SampleDesc.Count = 1;
    throwIfFailed(device.native().CreateGraphicsPipelineState(&description, IID_PPV_ARGS(&state_)),
                  "Create graphics pipeline state");
}

} // namespace gpu
