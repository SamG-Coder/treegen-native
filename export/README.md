# TreeGenNative export data

Use this optional C++ module when another renderer or a file writer needs TreeGenNative output. Choose a group by including its header and passing its function to `visit`. The consumer receives one plant part at a time. It decides how to render, serialize or upload each part.

```cmake
add_subdirectory(vendor/treegen-native)
target_link_libraries(my_renderer PRIVATE treegen::export)
```

The generator builds with C++23. Consumers of the export headers need C++20. The CMake target supplies the existing TreeGen library and header paths. Set `TREEGEN_EXPORT=OFF` to omit this target, its tests, branch hook and samples. The public C ABI stays unchanged.

## Physically based textures

Use [the PBR guide](PBR.md) for the standalone export_pbr tool and the optional C++ material owner. The PBR generator finishes one part at a time, including leaf transmission and coverage-preserving mip levels. Its packed mask starts with roughness, unlike the original raw texture view.

## Data groups

| Group | Header under `treegen/export/` | Fields and units | Cost |
|---|---|---|---|
| Part identity | [visit.hpp](include/treegen/export/visit.hpp) | Zero-based part number, thin foliage flag | Once per part |
| Geometry | [geometry.hpp](include/treegen/export/geometry.hpp) | XYZ positions in metres, Y up, triangle indices as uint32 | Two borrowed spans |
| Shading | [shading.hpp](include/treegen/export/shading.hpp) | XYZ normals, linear RGB multipliers, unwrapped UV pairs | Three borrowed spans |
| Textures | [textures.hpp](include/treegen/export/textures.hpp) | sRGB colour and cutout alpha, normal, packed occlusion/roughness/metal/height | Three image descriptors. Mips are accessed on demand |
| Unreal source | [unreal/nanite.hpp](include/treegen/export/unreal/nanite.hpp) | Geometry, shading, foliage and alpha flags, cutout threshold | Views only. Optional indexed bounds scan |

### Request only the needed data

```cpp
#include <treegen/export/visit.hpp>
#include <treegen/export/geometry.hpp>

tg_result count_triangles(const tg_plant* plant, std::size_t& count) {
  namespace out = treegen::export_data;
  count = 0;
  return out::visit(plant, [&](out::part_info, out::geometry_view mesh) {
    count += mesh.triangles();
    return TG_OK;
  }, out::geometry);
}
```

The positions, attributes and image bytes belong to the plant. Finish using them before calling `tg_plant_destroy`. Copy only the arrays you need if an upload will outlive the plant. Keep the plant alive for the entire traversal. Treat projections as independent read-only functions. C++ determines their evaluation order. Callback arguments appear in the order specified. Returning a non-OK status stops traversal.

A soil part may contain just pictures. Turf can have geometry without images. A tree may include extra limb ends. Visit all parts and check for empty spans. The public C field `tg_image::levels` counts levels below the base. Use `mip_count` for the total and `mip(image, 0)` for the base image. The helper returns an empty span for an absent level.

### Extend in a consumer

A group is any callable taking `const tg_part&`. For example, a viewer that only needs a colour image can use the following projection beside geometry.

```cpp
auto albedo = [](const tg_part& p) noexcept { return p.colour; };
return out::visit(plant, [&](out::part_info part, out::geometry_view mesh, tg_image colour) {
  return upload(part, mesh, colour);
}, out::geometry, albedo);
```

For reusable groups add a header in the relevant folder, a focused test and a documentation row. The [independent group test](tests/extension.cpp) uses only the visitor. Adding a projection requires no central list, virtual dispatch or generator edit. New information that the generator does not produce requires a separate generator change. For instance, the branch sampler uses an opt-in hook while the wood is being constructed. Avoid embedding data in every part to serve one optional consumer.

## Unreal and Nanite source data

`unreal::nanite_source` exposes arrays and material flags for the source mesh. `unreal::bounds` scans referenced indices and ignores unused card corners. It returns an invalid result for empty geometry, out-of-range indices or nonfinite indexed positions. Call it only when needed. Preserve the original image if a material requires coverage at distance.

Unreal owns centimetre conversion, material creation, mesh asset building, Nanite cluster generation, fallback geometry and cooking. This module has no Unreal dependency and emits no cooked Nanite payload. Future engine-specific projections belong under `unreal/`. Keep reusable data such as tangents, LOD correspondence or wind anchors in their own headers when the source supports them.

## Verify

```sh
cmake -S . -B build -DTREEGEN_EXPORT=ON -DTREEGEN_TESTS=ON -DTREEGEN_SAMPLES=ON
cmake --build build --config Release
ctest --test-dir build -C Release -R export_ --output-on-failure
```

Run these from the TreeGenNative repository root. On Windows run `build/Release/export_probe.exe "English Oak"` for a repeatable descriptor traversal benchmark. It grows one plant before starting the timer, then totals referenced bytes over 100,000 visits. The timer excludes generation, copying, GPU work, file I/O and rendering. Group selection avoids extra export work. Tree generation still follows the input recipe.

## Write selected buffers

Build with `TREEGEN_SAMPLES=ON` and `TREEGEN_EXPORT=ON`. Use a fresh destination for each invocation.

```powershell
cmake --build build --config Release --target export_buffers
.\build\Release\export_buffers.exe "Silver Birch" birch geometry
```

Choose `geometry`, `shading`, `textures`, `all` (all three groups), or `nanite` (geometry, shading, albedo with alpha and a separate source.csv per indexed part containing bounds and mask settings). The latter prepares inputs for an Unreal mesh build. The sample writes tightly packed little-endian float32 and uint32 channels and one RGBA8 file per texture mip. The final buffers.csv lists relative binary paths, byte counts, component counts, dimensions and mip levels. Treat a directory without this manifest as incomplete. File writing is confined to samples such as [the binary writer](samples/buffers.cpp). In-process consumers can use the views directly.

## Branches, collision, wind and distance exports

```powershell
cmake --build build --config Release --target export_structures
.\build\Release\export_structures.exe "Silver Birch" birch-structure
```

[The example](samples/structures.cpp) writes a new directory. Without arguments it runs a self-test. The library itself does no file I/O.

| Header | Data | Consumer |
|---|---|---|
| [branches.hpp](include/treegen/export/branches.hpp) | Synchronous samples along each woody limb in generation order. ID, parent ID or −1, attachment fraction, depth, fraction, XYZ and radius in metres | branches.csv |
| [wind.hpp](include/treegen/export/wind.hpp) | Heuristic flexibility in [0,1] and deterministic per-limb phase in radians | Last two branch columns |
| [collision.hpp](include/treegen/export/collision.hpp) | Capsule between two ordered samples of one limb. Centre, direction, radius and cylinder length in metres | collision.csv |
| [lod.hpp](include/treegen/export/lod.hpp) | Three recipe detail levels, reducing wood rings and curve sampling on fresh recipes | Position triples in .f32 and index triples in .u32 by LOD and part |
| [impostors.hpp](include/treegen/export/impostors.hpp) | CPU rasterized unlit albedo with alpha test, depth and vertex tint | impostors.rgba8 and impostors.csv |

The atlas has four horizontal 512-pixel square views seen from +Z, −X, −Z and +X, Y up. Use the world width and centre height from the CSV when placing it. The sampler uses nearest texels and approximate sRGB tint. These are geometry LOD exports and a standalone atlas. Unreal Nanite selects its own clusters.

Use tg_grow_branches instead of tg_grow only when structural samples are needed. The synchronous callback must be nonthrowing and should copy any needed values immediately. Each growth thread owns its callback and restores the previous one on return. Discard samples if growth fails. Only limbs produced by the wood builder emit samples. Radius excludes bark relief. Flexibility is an input for animation, with no simulation or leaf-to-bone binding implied. Ordinary growth allocates no skeleton. TREEGEN_EXPORT=OFF removes the hook.
