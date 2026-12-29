# Native PBR maps

Run the standalone Windows exporter from the unpacked tools directory. Leave treegen.dll and treegen_pbr.dll beside the executable. No Unreal installation is needed for map generation.

```powershell
.\export_pbr.exe "English Oak" oak 1024 102
.\export_pbr.exe "European Beech" beech 1024 103
.\export_pbr.exe "Silver Birch" birch 1024 104
```

Use a new output directory each time. The last two arguments are optional. Resolution defaults to 1024 and accepts powers of two from 128 through 4096 subject to recipe limits. Without an explicit seed the recipe keeps its default. Each indexed plant part with textures gets its own directory. The completion file maps.csv records dimensions, generated mip count and reflectance. The TGA files contain the full-resolution level. The API exposes the entire mip chain.

| Map | Interpretation |
|---|---|
| base-colour.tga | sRGB RGB, linear opacity in alpha |
| alpha.tga | Linear coverage, cut at 0.5 for leaves |
| normal.tga | Tangent space, red along U, green along V, blue out |
| roughness.tga | Linear perceptual roughness |
| occlusion.tga | Linear ambient occlusion |
| metallic.tga | Linear metalness. Zero is expected for wood and leaves |
| height.tga | Linear relative height, no assumed displacement scale |
| ROMH.tga | Linear packed RGBA in roughness, occlusion, metalness, height order |
| scatter.tga | sRGB transmitted colour and linear strength in alpha for leaves. Unused for bark |

The raw TreeGen ORM input and the PBR ROMH output have different channel orders. Use the channels above for the finished materials. For the optional example archive, directories 102, 103 and 104 are the oak, beech and birch runs above.

## C++ integration

Enable TREEGEN_PBR and TREEGEN_EXPORT. Link treegen::export_pbr. For the CLI also enable TREEGEN_SAMPLES and build export_pbr. This adapter owns the returned material and releases it when the handle goes out of scope.

```cpp
#include <treegen/export/pbr.hpp>

tg_result finish(const tg_part& part) {
    namespace data = treegen::export_data;
    data::pbr_material material;
    const auto result = data::generate_pbr(part, material);
    if (result != TG_OK) return result;
    // Read material->base_colour, normal, mask and scatter before scope exit.
    return TG_OK;
}
```

The default surface is leaf or bark. For stone, pass a tg_pbr_options with surface TG_PBR_STONE. For soil and water use tg_pbr_soil and tg_pbr_water. For BC3 and BC5 output choose TG_PBR_BLOCKS. The companion pbr_maps sample accepts soil:sand or water and an existing directory. See the full native PBR library documentation in pbr/README.md.
