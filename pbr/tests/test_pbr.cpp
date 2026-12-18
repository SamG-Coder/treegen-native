// Checks the materials of the PBR module on plants of every kind, on soils and on water. There is no JavaScript
// version to compare with, so it checks what makes a material physically based instead:
//   test_pbr [name...]    the usual list when no names are given
// Each line says `ok` or what is wrong.
#include <treegen/pbr.h>

#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>
#include <string>
#include <vector>

namespace {

int failures = 0;

void check(bool holds, const std::string& what, const std::string& name) {
  if (holds) return;
  std::printf("  %s: %s\n", name.c_str(), what.c_str());
  failures++;
}

float toLinear(uint8_t byte) {
  const double v = byte / 255.0;
  return float(v <= 0.04045 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4));
}

size_t levelOffset(const tg_pbr_map& map, uint32_t level) {
  size_t offset = 0;
  for (uint32_t l = 0, w = map.width; l < level; l++, w = w > 1 ? w / 2 : 1) offset += size_t(w) * w * 4;
  return offset;
}

uint32_t levelSize(const tg_pbr_map& map, uint32_t level) { return std::max(1u, map.width >> level); }

uint64_t hashOf(const uint8_t* bytes, size_t count) {
  uint64_t h = 1469598103934665603ull;
  for (size_t i = 0; i < count; i++) h = (h ^ bytes[i]) * 1099511628211ull;
  return h;
}

size_t bytesOf(const tg_pbr_map& map) { return levelOffset(map, map.levels); }

// What every material has to hold, whatever its surface.
void checkMaterial(const tg_pbr_material& m, const std::string& name, float darkest, float brightest, float smoothest,
                   float roughest) {
  const tg_pbr_map* maps[] = {&m.base_colour, &m.normal, &m.mask, &m.scatter};
  for (const tg_pbr_map* map : maps) {
    check(map->texels && map->width == map->height, "a map is missing or not square", name);
    uint32_t expected = 1;
    for (uint32_t w = map->width; w > 1; w /= 2) expected++;
    check(map->levels == expected, "levels do not reach one texel", name);
  }
  // Normals are of unit length and face out of the surface, at every level.
  size_t bad_normals = 0, normals = 0;
  for (uint32_t level = 0; level < m.normal.levels; level++) {
    const uint8_t* t = m.normal.texels + levelOffset(m.normal, level);
    const size_t count = size_t(levelSize(m.normal, level)) * levelSize(m.normal, level);
    for (size_t i = 0; i < count; i++, normals++) {
      const float x = t[i * 4] / 127.5f - 1, y = t[i * 4 + 1] / 127.5f - 1, z = t[i * 4 + 2] / 127.5f - 1;
      const float length = std::sqrt(x * x + y * y + z * z);
      bad_normals += std::abs(length - 1) > 0.03f || z < 0;
    }
  }
  check(bad_normals * 1000 < normals, "normals are not of unit length or face inwards", name);

  // Colour that is kept lies within what real surfaces of the kind reflect.
  size_t out_of_range = 0, kept = 0;
  const size_t texels = size_t(m.base_colour.width) * m.base_colour.width;
  for (size_t i = 0; i < texels; i++) {
    const uint8_t* c = m.base_colour.texels + i * 4;
    if (c[3] < 128) continue;
    kept++;
    const float l = 0.2126f * toLinear(c[0]) + 0.7152f * toLinear(c[1]) + 0.0722f * toLinear(c[2]);
    out_of_range += l < darkest * 0.8f || l > brightest * 1.05f;
  }
  check(kept > 0, "nothing is kept", name);
  check(out_of_range * 200 < kept + 1, "colour is darker or brighter than such a surface can be", name);

  // Roughness lies in its range and does not fall from a level to the next one: bumps that a level cannot show
  // become roughness.
  double previous = 0;
  size_t rough_bad = 0;
  for (uint32_t level = 0; level < m.mask.levels; level++) {
    const uint8_t* t = m.mask.texels + levelOffset(m.mask, level);
    const size_t count = size_t(levelSize(m.mask, level)) * levelSize(m.mask, level);
    double sum = 0;
    for (size_t i = 0; i < count; i++) {
      sum += t[i * 4] / 255.0;
      if (level == 0) rough_bad += t[i * 4] / 255.0f < smoothest - 0.01f || t[i * 4] / 255.0f > roughest + 0.01f;
    }
    const double mean = sum / double(count);
    check(mean >= previous - 0.01, "roughness falls at level " + std::to_string(level), name);
    previous = mean;
  }
  check(rough_bad * 200 < texels, "roughness is out of range", name);
  check(m.specular > 0.015f && m.specular < 0.06f && m.ior > 1.2f && m.ior < 1.8f, "reflectance is not plausible", name);
}

// Cut-out leaves keep about as much coverage at every level.
void checkCoverage(const tg_pbr_material& m, const std::string& name) {
  const auto coverage = [&](uint32_t level) {
    const uint8_t* t = m.base_colour.texels + levelOffset(m.base_colour, level);
    const size_t count = size_t(levelSize(m.base_colour, level)) * levelSize(m.base_colour, level);
    size_t kept = 0;
    for (size_t i = 0; i < count; i++) kept += t[i * 4 + 3] >= 128;
    return double(kept) / double(count);
  };
  const double first = coverage(0);
  for (uint32_t level = 1; level + 3 < m.base_colour.levels; level++)
    check(std::abs(coverage(level) - first) < 0.12, "leaves lose coverage at level " + std::to_string(level), name);
  // Light shines through leaves.
  size_t through = 0;
  const size_t texels = size_t(m.scatter.width) * m.scatter.width;
  for (size_t i = 0; i < texels; i++) through += m.scatter.texels[i * 4 + 3] > 20;
  check(through * 2 > texels, "no light shines through the leaves", name);
}

// The last column meets the first as smoothly as neighbours meet: the map tiles.
void checkTiles(const tg_pbr_map& map, const std::string& name, const char* which) {
  const uint32_t n = map.width;
  double inside = 0, across = 0;
  for (uint32_t y = 0; y < n; y++)
    for (int c = 0; c < 3; c++) {
      const auto at = [&](uint32_t x) { return double(map.texels[(size_t(y) * n + x) * 4 + c]); };
      inside += std::abs(at(n / 2) - at(n / 2 + 1));
      across += std::abs(at(n - 1) - at(0));
    }
  check(across <= inside * 2.5 + n, std::string(which) + " does not tile", name);
}

void testPart(const char* species, const char* detail, tg_pbr_surface surface) {
  const std::string name = std::string(species) + " (" + detail + ")";
  tg_recipe* recipe = nullptr;
  if (tg_recipe_create(species, &recipe) != TG_OK) {
    check(false, tg_last_error(), name);
    return;
  }
  tg_recipe_set_text(recipe, "detail", detail);
  tg_recipe_set_number(recipe, "resolution", 512);
  tg_plant* plant = nullptr;
  tg_grow(recipe, &plant);
  tg_recipe_destroy(recipe);
  for (uint32_t k = 0; plant && k < tg_plant_part_count(plant); k++) {
    tg_part part = TG_INIT(tg_part);
    tg_plant_part(plant, k, &part);
    if (!part.colour.width) continue;
    const std::string part_name = name + (part.is_leaf ? " leaves" : " wood");
    const uint64_t before = hashOf(part.colour.texels, size_t(part.colour.width) * part.colour.width * 4);
    tg_pbr_options options = TG_INIT(tg_pbr_options);
    options.surface = part.is_leaf ? TG_PBR_LEAF : surface;
    tg_pbr_material *a = nullptr, *b = nullptr;
    if (tg_pbr_from_part(&part, &options, &a) != TG_OK || tg_pbr_from_part(&part, &options, &b) != TG_OK) {
      check(false, tg_pbr_last_error(), part_name);
      continue;
    }
    check(hashOf(part.colour.texels, size_t(part.colour.width) * part.colour.width * 4) == before,
          "the part was changed", part_name);
    check(hashOf(a->base_colour.texels, bytesOf(a->base_colour)) == hashOf(b->base_colour.texels, bytesOf(b->base_colour)) &&
              hashOf(a->mask.texels, bytesOf(a->mask)) == hashOf(b->mask.texels, bytesOf(b->mask)),
          "two runs differ", part_name);
    if (part.is_leaf) {
      checkMaterial(*a, part_name, 0.025f, 0.45f, 0.28f, 0.8f);
      checkCoverage(*a, part_name);
    } else if (surface == TG_PBR_STONE) {
      checkMaterial(*a, part_name, 0.03f, 0.6f, 0.45f, 0.95f);
    } else {
      checkMaterial(*a, part_name, 0.03f, 0.5f, 0.6f, 0.98f);
    }
    // A smaller resolution gives the same levels from where it starts.
    options.resolution = part.colour.width / 4;
    tg_pbr_material* small = nullptr;
    tg_pbr_from_part(&part, &options, &small);
    check(small && small->base_colour.width == part.colour.width / 4 &&
              std::memcmp(small->mask.texels, a->mask.texels + levelOffset(a->mask, 2), bytesOf(small->mask)) == 0,
          "a smaller resolution differs from the levels", part_name);
    tg_pbr_destroy(small);
    tg_pbr_destroy(a);
    tg_pbr_destroy(b);
  }
  tg_plant_destroy(plant);
}

void testSoil(const char* soil) {
  const std::string name = std::string("soil ") + soil;
  tg_ground ground = TG_INIT(tg_ground);
  tg_ground_preset("dirt", &ground);
  std::snprintf(ground.soil, sizeof ground.soil, "%s", soil);
  tg_pbr_material* m = nullptr;
  if (tg_pbr_soil(&ground, 256, nullptr, &m) != TG_OK) {
    check(false, tg_pbr_last_error(), name);
    return;
  }
  checkMaterial(*m, name, 0.03f, 0.7f, 0.7f, 1.0f);
  checkTiles(m->base_colour, name, "colour");
  checkTiles(m->normal, name, "normals");
  // Wet soil is darker than dry soil.
  double dry = 0, wet = 0;
  const size_t texels = size_t(m->base_colour.width) * m->base_colour.width;
  for (size_t i = 0; i < texels; i++) {
    dry += toLinear(m->base_colour.texels[i * 4 + 1]);
    wet += toLinear(m->scatter.texels[i * 4 + 1]);
  }
  check(wet < dry * 0.9, "wet soil is not darker", name);
  tg_pbr_destroy(m);
}

void testWater() {
  tg_pbr_water_desc desc = TG_INIT(tg_pbr_water_desc);
  tg_pbr_water_preset(&desc);
  desc.texels = 256;
  tg_pbr_material *m = nullptr, *again = nullptr;
  if (tg_pbr_water(&desc, &m) != TG_OK || tg_pbr_water(&desc, &again) != TG_OK) {
    check(false, tg_pbr_last_error(), "water");
    return;
  }
  check(m->specular > 0.019f && m->specular < 0.021f, "water does not reflect as water does", "water");
  checkTiles(m->normal, "water", "normals");
  checkTiles(m->mask, "water", "height");
  check(hashOf(m->normal.texels, bytesOf(m->normal)) == hashOf(again->normal.texels, bytesOf(again->normal)),
        "two runs differ", "water");
  // Foam is there, but only on a small part of a moderate sea.
  size_t foam = 0;
  const size_t texels = size_t(m->base_colour.width) * m->base_colour.width;
  for (size_t i = 0; i < texels; i++) foam += m->base_colour.texels[i * 4 + 3] > 128;
  check(foam > 0 && foam * 5 < texels, "foam covers " + std::to_string(foam * 100 / texels) + "%", "water");
  // Mean slope of a moderate sea, as Cox and Munk measured it: a few tenths.
  double slope = 0;
  for (size_t i = 0; i < texels; i++) {
    const double x = m->normal.texels[i * 4] / 127.5 - 1, z = m->normal.texels[i * 4 + 2] / 127.5 - 1;
    slope += std::abs(x) / std::max(z, 0.1);
  }
  slope /= double(texels);
  check(slope > 0.03 && slope < 0.4, "mean slope " + std::to_string(slope), "water");
  // The distant sea is rougher where its waves grow too small to see.
  check(m->mask.texels[levelOffset(m->mask, m->mask.levels - 1)] > m->mask.texels[0], "distant water is not rougher",
        "water");
  tg_pbr_destroy(m);
  tg_pbr_destroy(again);
}

}  // namespace

int main(int count, char** names) {
  struct Case {
    const char* species;
    tg_pbr_surface surface;
  };
  std::vector<Case> cases = {{"Coconut Palm", TG_PBR_BARK},    {"Cuban Royal Palm", TG_PBR_BARK},
                             {"Bismarck Palm", TG_PBR_BARK},   {"Breadfruit", TG_PBR_BARK},
                             {"English Oak", TG_PBR_BARK},     {"Banana", TG_PBR_BARK},
                             {"Boston Fern", TG_PBR_BARK},     {"Columnar Basalt", TG_PBR_STONE},
                             {"Conglomerate Boulder", TG_PBR_STONE}};
  if (count > 1) {
    cases.clear();
    for (int i = 1; i < count; i++) cases.push_back({names[i], TG_PBR_BARK});
  }
  for (const Case& c : cases)
    for (const char* detail : {"balanced", "closeup"}) {
      const int before = failures;
      testPart(c.species, detail, c.surface);
      std::printf("%s (%s): %s\n", c.species, detail, failures == before ? "ok" : "FAILED");
    }
  if (count <= 1) {
    for (const char* soil : {"sand", "loam", "gravel", "litter", "clay", "mud"}) {
      const int before = failures;
      testSoil(soil);
      std::printf("soil %s: %s\n", soil, failures == before ? "ok" : "FAILED");
    }
    const int before = failures;
    testWater();
    std::printf("water: %s\n", failures == before ? "ok" : "FAILED");
  }
  std::printf(failures ? "%d problems\n" : "all ok\n", failures);
  return failures ? 1 : 0;
}
