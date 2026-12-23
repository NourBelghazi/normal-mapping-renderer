#pragma once

#include <cstdint>
#include <wrl/client.h>

struct ID3D12RootSignature;

namespace gpu {

class Device;

// What the shaders receive, like the parameter list of a function.
struct ShaderInputs {
    // Registers b0, b1... visible to every stage.
    std::uint32_t constantBufferCount = 0;
    // Registers t0, t1... visible to the pixel shader, with a repeating sampler in s0.
    std::uint32_t textureCount = 0;
};

class RootSignature {
public:
    RootSignature(const Device& device, const ShaderInputs& inputs);
    ~RootSignature();
    RootSignature(const RootSignature&) = delete;
    RootSignature& operator=(const RootSignature&) = delete;
    RootSignature(RootSignature&&) = delete;
    RootSignature& operator=(RootSignature&&) = delete;

    [[nodiscard]] ID3D12RootSignature& native() const { return *signature_.Get(); }
    // Position of the texture table. Constant buffer N is at position N.
    [[nodiscard]] std::uint32_t textureTableIndex() const { return textureTableIndex_; }

private:
    std::uint32_t textureTableIndex_;
    Microsoft::WRL::ComPtr<ID3D12RootSignature> signature_;
};

} // namespace gpu
