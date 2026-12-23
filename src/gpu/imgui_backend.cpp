#include "gpu/imgui_backend.h"

#include "gpu/command_list.h"
#include "gpu/command_queue.h"
#include "gpu/device.h"
#include "gpu/formats.h"
#include "gpu/frame_scheduler.h"
#include "gpu/resource_creation.h"

#include <d3d12.h>
#include <imgui.h>
#include <imgui_impl_dx12.h>
#include <stdexcept>

namespace gpu {
namespace {

// ImGui uses one texture for its font, and briefly a second one while the font grows.
constexpr UINT kDescriptorCount = 16;

void allocateForImGui(ImGui_ImplDX12_InitInfo* info, D3D12_CPU_DESCRIPTOR_HANDLE* cpuHandle,
                      D3D12_GPU_DESCRIPTOR_HANDLE* gpuHandle) {
    auto& backend = *static_cast<ImGuiBackend*>(info->UserData);
    const std::size_t offset = backend.allocateDescriptor();
    cpuHandle->ptr = backend.heap().GetCPUDescriptorHandleForHeapStart().ptr + offset;
    gpuHandle->ptr = backend.heap().GetGPUDescriptorHandleForHeapStart().ptr + offset;
}

void freeForImGui(ImGui_ImplDX12_InitInfo* info, D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle,
                  D3D12_GPU_DESCRIPTOR_HANDLE /*gpuHandle*/) {
    auto& backend = *static_cast<ImGuiBackend*>(info->UserData);
    backend.freeDescriptor(cpuHandle.ptr - backend.heap().GetCPUDescriptorHandleForHeapStart().ptr);
}

} // namespace

ImGuiBackend::ImGuiBackend(const Device& device, const CommandQueue& queue)
    : heap_(createDescriptorHeap(device, {.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV,
                                          .NumDescriptors = kDescriptorCount,
                                          .Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE})) {
    const std::size_t descriptorByteCount =
        device.native().GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
    for (std::size_t index = 0; index < kDescriptorCount; ++index) {
        freeOffsets_.push_back(index * descriptorByteCount);
    }

    ImGui_ImplDX12_InitInfo info;
    info.Device = &device.native();
    info.CommandQueue = &queue.native();
    info.NumFramesInFlight = static_cast<int>(kFramesInFlight);
    info.RTVFormat = kRenderTargetViewFormat;
    info.UserData = this;
    info.SrvDescriptorHeap = heap_.Get();
    info.SrvDescriptorAllocFn = allocateForImGui;
    info.SrvDescriptorFreeFn = freeForImGui;
    if (!ImGui_ImplDX12_Init(&info)) {
        throw std::runtime_error("Initialize the D3D12 backend of ImGui failed");
    }
}

ImGuiBackend::~ImGuiBackend() {
    ImGui_ImplDX12_Shutdown();
}

void ImGuiBackend::beginFrame() {
    ImGui_ImplDX12_NewFrame();
}

void ImGuiBackend::draw(CommandList& commandList) {
    ID3D12DescriptorHeap* const heap = heap_.Get();
    commandList.native().SetDescriptorHeaps(1, &heap);
    ImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(), &commandList.native());
}

std::size_t ImGuiBackend::allocateDescriptor() {
    if (freeOffsets_.empty()) {
        throw std::runtime_error("ImGui needs more texture descriptors than expected");
    }
    const std::size_t offset = freeOffsets_.back();
    freeOffsets_.pop_back();
    return offset;
}

void ImGuiBackend::freeDescriptor(std::size_t offset) {
    freeOffsets_.push_back(offset);
}

} // namespace gpu
