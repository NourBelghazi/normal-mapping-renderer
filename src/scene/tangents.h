#pragma once

#include "scene/mesh.h"

namespace scene {

// Fills the tangents with MikkTSpace, the algorithm used by the tools that bake normal maps.
// Splits vertices shared by triangles whose tangent spaces differ, such as mirrored UVs.
void computeTangents(Mesh& mesh);

} // namespace scene
