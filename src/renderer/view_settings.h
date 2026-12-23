#pragma once

#include <cstdint>

namespace renderer {

enum class SurfaceView : std::uint8_t { Lit, Normals, Tangents, Bitangents, Uvs };

struct ViewSettings {
    SurfaceView surfaceView = SurfaceView::Lit;
    // 0 flattens the normal map, 1 shows it as authored.
    float reliefStrength = 1.0F;
    // Where the screen is cut, from 0 (left edge) to 1 (right edge). The left part is drawn
    // without normal mapping, the right part with it.
    float splitPosition = 0.5F;
};

} // namespace renderer
