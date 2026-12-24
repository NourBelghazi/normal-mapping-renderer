# Normal mapping renderer

A small real-time renderer written with DirectX 12 and HLSL, focused on tangent-space normal
mapping.

**[Run it in your browser](https://nourbelghazi.github.io/games/renderer/index.html)** (WebAssembly version, ported to WebGL 2)

| Before: without normal mapping | After: with normal mapping |
|---|---|
| ![The helmet looks smooth, with blurry highlights](docs/images/before.png) | ![Grooves, screws and seams appear on the helmet](docs/images/after.png) |

Both images use the same triangles, colors, camera and light. Only the normal used for lighting
changes: the grooves, screws, seams and engraved text on the right are not in the geometry.

In the application, a split screen shows both versions at once, with a line to drag between them:

![Left: without normal mapping. Right: with normal mapping.](docs/images/split.png)

## Features

- Tangent-space normal mapping with per-pixel Blinn-Phong lighting
- glTF model with MikkTSpace tangents, including mirrored UVs
- Draggable split screen, orbit camera, moving light
- Debug views: normals, tangents, bitangents, UVs
- ImGui panel: relief strength, light, view, GPU time
- Windowless rendering for automated image tests

| Normals (left: geometry, right: mapped) | Tangents |
|---|---|
| ![Normals](docs/images/normals.png) | ![Tangents](docs/images/tangents.png) |
| **Bitangents** | **UVs** |
| ![Bitangents](docs/images/bitangents.png) | ![UVs](docs/images/uvs.png) |

## Performance

GPU time of the scene at 1920 x 1080, measured with timestamp queries (`renderer --measure`):
3000 consecutive frames per case, repeated three times with the same median. The user interface is
not included.

| GPU | Without normal mapping | With normal mapping |
|---|---|---|
| NVIDIA GeForce RTX 4070 Laptop, driver 595.97, plugged in | 0.030 ms | 0.046 ms |

## Build and run

Requires Windows 11, Visual Studio 2022 with the C++ workload and vcpkg, and the "Graphics Tools"
Windows feature for debug builds. From PowerShell, at the root of the repository:

```powershell
. scripts/build-env.ps1
cmake --preset release
cmake --build --preset release
build/release/bin/renderer.exe
```

Drag to orbit, scroll to zoom, and drag the white line to move the split.

`scripts/check.ps1` runs every check: build with warnings as errors, clang-format, unit tests,
rendered images compared with references, D3D12 debug layer, and clang-tidy.

## Design

```
app -> renderer -> gpu
             \---> scene
```

| Module | Role |
|---|---|
| `gpu` | Thin layer over D3D12, and the only one that includes its headers |
| `scene` | Meshes, tangents, mipmaps, camera, light. No GPU code, so it can be unit tested |
| `renderer` | Draws the scene for a given view |
| `app` | Window, inputs, panel, main loop |

Some choices worth explaining:

- **Tangents are always recomputed.** The helmet file declares every tangent space as right-handed,
  although 23% of its triangles have mirrored UVs. Its tangents would invert the relief there.
- **Normal mipmaps are renormalized**, and color mipmaps are averaged in linear light.
- **Two frames in flight.** Each has its own command allocator and constants, protected by a fence.
- **Reference images come from WARP**, Microsoft's software renderer, so the tests do not depend on
  the GPU. One test inverts the green channel of the normal maps and checks that it is detected.

## Limitations

One light, no shadows, no antialiasing. Metallic-roughness textures are ignored: Blinn-Phong cannot
represent them.

## Credits

- [SciFi Helmet](https://github.com/KhronosGroup/glTF-Sample-Assets/tree/main/Models/SciFiHelmet) by
  Michael Pavlovic, converted to glTF by Norbert Nopper, CC0
- [Cobblestone Floor 08](https://polyhaven.com/a/cobblestone_floor_08) by Rob Tuytel, CC0
- Dear ImGui, MikkTSpace, cgltf, stb, doctest
