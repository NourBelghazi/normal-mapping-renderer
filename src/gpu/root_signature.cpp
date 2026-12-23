#include "gpu/root_signature.h"

#include "gpu/device.h"
#include "gpu/error.h"

#include <d3d12.h>
#include <vector>

using Microsoft::WRL::ComPtr;

namespace gpu {
namespace {

// Keeps textures sharp on surfaces seen at a grazing angle, such as the ground.
constexpr UINT kMaxAnisotropy = 8;

constexpr D3D12_STATIC_SAMPLER_DESC kRepeatingSampler = {
    .Filter = D3D12_FILTER_ANISOTROPIC,
    .AddressU = D3D12_TEXTURE_ADDRESS_MODE_WRAP,
    .AddressV = D3D12_TEXTURE_ADDRESS_MODE_WRAP,
    .AddressW = D3D12_TEXTURE_ADDRESS_MODE_WRAP,
    .MaxAnisotropy = kMaxAnisotropy,
    .ComparisonFunc = D3D12_COMPARISON_FUNC_NEVER,
    .MaxLOD = D3D12_FLOAT32_MAX,
    .ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL};

std::vector<D3D12_ROOT_PARAMETER> describeParameters(const ShaderInputs& inputs,
                                                     const D3D12_DESCRIPTOR_RANGE& textures) {
    std::vector<D3D12_ROOT_PARAMETER> parameters;
    parameters.reserve(inputs.constantBufferCount + 1);
    for (UINT index = 0; index < inputs.constantBufferCount; ++index) {
        parameters.push_back({.ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV,
                              .Descriptor = {.ShaderRegister = index},
                              .ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL});
    }
    parameters.push_back(
        {.ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE,
         .DescriptorTable = {.NumDescriptorRanges = 1, .pDescriptorRanges = &textures},
         .ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL});
    return parameters;
}

} // namespace

RootSignature::RootSignature(const Device& device, const ShaderInputs& inputs)
    : textureTableIndex_(inputs.constantBufferCount) {
    const D3D12_DESCRIPTOR_RANGE textures = {.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV,
                                             .NumDescriptors = inputs.textureCount};
    const std::vector<D3D12_ROOT_PARAMETER> parameters = describeParameters(inputs, textures);
    const D3D12_ROOT_SIGNATURE_DESC description = {
        .NumParameters = static_cast<UINT>(parameters.size()),
        .pParameters = parameters.data(),
        .NumStaticSamplers = 1,
        .pStaticSamplers = &kRepeatingSampler,
        .Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT};

    ComPtr<ID3DBlob> serialized;
    throwIfFailed(D3D12SerializeRootSignature(&description, D3D_ROOT_SIGNATURE_VERSION_1_0,
                                              &serialized, nullptr),
                  "Serialize root signature");
    throwIfFailed(device.native().CreateRootSignature(0, serialized->GetBufferPointer(),
                                                      serialized->GetBufferSize(),
                                                      IID_PPV_ARGS(&signature_)),
                  "Create root signature");
}

RootSignature::~RootSignature() = default;

} // namespace gpu
