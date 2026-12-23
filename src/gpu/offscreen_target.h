#pragma once

#include "gpu/command_list.h"
#include "gpu/render_target.h"
#include "gpu/resource.h"

#include <cstdint>
#include <vector>
#include <wrl/client.h>

struct ID3D12DescriptorHeap;

namespace gpu {

class Device;

// A texture to draw to without a window, whose pixels the CPU can read back.
class OffscreenTarget {
public:
    // `clearColor` is the only color the target may be cleared with at full speed.
    OffscreenTarget(const Device& device, const Extent& size, const LinearColor& clearColor);
    ~OffscreenTarget();
    OffscreenTarget(const OffscreenTarget&) = delete;
    OffscreenTarget& operator=(const OffscreenTarget&) = delete;
    OffscreenTarget(OffscreenTarget&&) = delete;
    OffscreenTarget& operator=(OffscreenTarget&&) = delete;

    // Always in ResourceState::RenderTarget between commands of this class.
    [[nodiscard]] RenderTarget renderTarget() const;

    void recordReadback(CommandList& commandList) const;
    // sRGB RGBA, rows without padding. The GPU must have finished the recorded readback.
    [[nodiscard]] std::vector<std::uint8_t> readPixels() const;

private:
    Extent size_;
    Resource texture_;
    Resource readbackBuffer_;
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> viewHeap_;
};

} // namespace gpu
