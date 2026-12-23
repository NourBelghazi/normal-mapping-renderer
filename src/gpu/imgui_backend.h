#pragma once

#include <cstddef>
#include <vector>
#include <wrl/client.h>

struct ID3D12DescriptorHeap;

namespace gpu {

class CommandList;
class CommandQueue;
class Device;

// Draws Dear ImGui with D3D12. An ImGui context must exist for the lifetime of this object.
class ImGuiBackend {
public:
    ImGuiBackend(const Device& device, const CommandQueue& queue);
    ~ImGuiBackend();
    ImGuiBackend(const ImGuiBackend&) = delete;
    ImGuiBackend& operator=(const ImGuiBackend&) = delete;
    ImGuiBackend(ImGuiBackend&&) = delete;
    ImGuiBackend& operator=(ImGuiBackend&&) = delete;

    void beginFrame();
    // Draws the result of ImGui::Render() to the bound render target. Replaces the texture heap.
    void draw(CommandList& commandList);

    // Called by ImGui each time it creates or destroys a texture.
    [[nodiscard]] std::size_t allocateDescriptor();
    void freeDescriptor(std::size_t offset);
    [[nodiscard]] ID3D12DescriptorHeap& heap() const { return *heap_.Get(); }

private:
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> heap_;
    // Byte offsets of the unused descriptors, from the start of the heap.
    std::vector<std::size_t> freeOffsets_;
};

} // namespace gpu
