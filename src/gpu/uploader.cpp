#include "gpu/uploader.h"

#include "gpu/command_queue.h"
#include "gpu/device.h"
#include "gpu/error.h"
#include "gpu/mapped_memory.h"
#include "gpu/resource_creation.h"

#include <cstring>
#include <d3d12.h>

using Microsoft::WRL::ComPtr;

namespace gpu {
namespace {

// Where D3D12 wants each mip level in a staging buffer. Rows are padded to 256 bytes.
struct TextureLayout {
    explicit TextureLayout(std::size_t levelCount)
        : footprints(levelCount), rowCounts(levelCount), rowByteCounts(levelCount) {}

    std::vector<D3D12_PLACED_SUBRESOURCE_FOOTPRINT> footprints;
    std::vector<UINT> rowCounts;
    std::vector<UINT64> rowByteCounts;
    UINT64 totalByteCount = 0;
};

ComPtr<ID3D12CommandAllocator> createAllocator(const Device& device) {
    ComPtr<ID3D12CommandAllocator> allocator;
    throwIfFailed(device.native().CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT,
                                                         IID_PPV_ARGS(&allocator)),
                  "Create upload command allocator");
    return allocator;
}

D3D12_RESOURCE_DESC describeMipChain(std::span<const MipLevel> levels, TextureEncoding encoding) {
    const DXGI_FORMAT format = encoding == TextureEncoding::Srgb ? DXGI_FORMAT_R8G8B8A8_UNORM_SRGB
                                                                 : DXGI_FORMAT_R8G8B8A8_UNORM;
    D3D12_RESOURCE_DESC description =
        describeTexture(format, levels.front().width, levels.front().height);
    description.MipLevels = static_cast<UINT16>(levels.size());
    return description;
}

TextureLayout computeLayout(const Device& device, const D3D12_RESOURCE_DESC& description) {
    TextureLayout layout(description.MipLevels);
    device.native().GetCopyableFootprints(&description, 0, description.MipLevels, 0,
                                          layout.footprints.data(), layout.rowCounts.data(),
                                          layout.rowByteCounts.data(), &layout.totalByteCount);
    return layout;
}

void writeLevels(ID3D12Resource& staging, const TextureLayout& layout,
                 std::span<const MipLevel> levels) {
    const MappedMemory memory(staging);
    for (std::size_t level = 0; level < levels.size(); ++level) {
        const D3D12_PLACED_SUBRESOURCE_FOOTPRINT& footprint = layout.footprints[level];
        const std::size_t rowByteCount = layout.rowByteCounts[level];
        for (std::size_t row = 0; row < layout.rowCounts[level]; ++row) {
            std::memcpy(memory.data() + footprint.Offset + row * footprint.Footprint.RowPitch,
                        levels[level].rgba.data() + row * rowByteCount, rowByteCount);
        }
    }
}

D3D12_TEXTURE_COPY_LOCATION inBuffer(ID3D12Resource& buffer,
                                     const D3D12_PLACED_SUBRESOURCE_FOOTPRINT& footprint) {
    return {.pResource = &buffer,
            .Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT,
            .PlacedFootprint = footprint};
}

D3D12_TEXTURE_COPY_LOCATION inTexture(ID3D12Resource& texture, UINT level) {
    return {.pResource = &texture,
            .Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX,
            .SubresourceIndex = level};
}

} // namespace

Uploader::Uploader(const Device& device, CommandQueue& queue)
    : device_(device), queue_(queue), allocator_(createAllocator(device)),
      commandList_(device, *allocator_.Get()) {
    commandList_.beginRecording(*allocator_.Get());
}

Uploader::~Uploader() = default;

ID3D12Resource& Uploader::createStagingBuffer(std::uint64_t byteCount) {
    const ResourceRequest request = {.heapType = D3D12_HEAP_TYPE_UPLOAD,
                                     .description = describeBuffer(byteCount),
                                     .initialState = D3D12_RESOURCE_STATE_GENERIC_READ};
    stagingBuffers_.emplace_back(createCommittedResource(device_, request, "staging buffer"));
    return stagingBuffers_.back().native();
}

Resource Uploader::createBuffer(std::span<const std::byte> content) {
    ID3D12Resource& staging = createStagingBuffer(content.size());
    {
        const MappedMemory memory(staging);
        std::memcpy(memory.data(), content.data(), content.size());
    }

    // No barrier here: a buffer in the common state is promoted to whatever its first use needs,
    // and returns to the common state once the command list has run.
    // https://learn.microsoft.com/windows/win32/direct3d12/using-resource-barriers-to-synchronize-resource-states-in-direct3d-12#implicit-state-transitions
    ComPtr<ID3D12Resource> buffer = createCommittedResource(
        device_, {.description = describeBuffer(content.size())}, "static buffer");
    commandList_.native().CopyBufferRegion(buffer.Get(), 0, &staging, 0, content.size());
    return Resource(std::move(buffer));
}

Resource Uploader::createTexture(std::span<const MipLevel> levels, TextureEncoding encoding) {
    const D3D12_RESOURCE_DESC description = describeMipChain(levels, encoding);
    const TextureLayout layout = computeLayout(device_, description);
    ID3D12Resource& staging = createStagingBuffer(layout.totalByteCount);
    writeLevels(staging, layout, levels);

    ComPtr<ID3D12Resource> texture = createCommittedResource(
        device_, {.description = description, .initialState = D3D12_RESOURCE_STATE_COPY_DEST},
        "texture");
    for (UINT level = 0; level < description.MipLevels; ++level) {
        const D3D12_TEXTURE_COPY_LOCATION source = inBuffer(staging, layout.footprints[level]);
        const D3D12_TEXTURE_COPY_LOCATION destination = inTexture(*texture.Get(), level);
        commandList_.native().CopyTextureRegion(&destination, 0, 0, 0, &source, nullptr);
    }
    commandList_.transition(*texture.Get(), ResourceState::CopyDestination,
                            ResourceState::PixelShaderResource);
    return Resource(std::move(texture));
}

void Uploader::finish() {
    commandList_.endRecording();
    queue_.waitFor(queue_.submit(commandList_));
    stagingBuffers_.clear();
}

} // namespace gpu
