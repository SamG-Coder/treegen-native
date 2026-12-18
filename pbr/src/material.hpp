// A material while it is made: four maps of four floats a texel, level by level, and how they become bytes.
// Not ported from the JavaScript version; this module has no counterpart there.
#pragma once
#include <cstdint>
#include <vector>

#include "treegen/pbr.h"

namespace treegen::pbr {

struct Layer {
  int size = 0;
  std::vector<float> values;  // four a texel, row by row

  explicit Layer(int n = 0) : size(n), values(size_t(n) * n * 4) {}
  float* at(int x, int y) { return &values[(size_t(y) * size + x) * 4]; }
  const float* at(int x, int y) const { return &values[(size_t(y) * size + x) * 4]; }
};

// While levels are made, the maps hold sums that average well:
//   colour   linear red, green, blue, and alpha
//   normal   the mean of unit normals, which grows shorter where they disagree
//   mask     roughness squared twice (the variance of slopes it stands for), occlusion, metal, height
//   scatter  linear red, green, blue, and amount
struct Material {
  tg_pbr_surface surface = TG_PBR_BARK;
  std::vector<Layer> colour, normal, mask, scatter;
  bool has_alpha = false;  // leaves: alpha cuts, so its coverage is kept from level to level
  float specular = 0.04f, ior = 1.5f;
};

// Adds the smaller levels to the first one of each map. `alpha_levels` may hold alpha that was made for the levels
// already (TreeGen keeps thin needles in its own way): those are used as they are, the others keep the coverage.
void addLevels(Material& material, const std::vector<std::vector<uint8_t>>& alpha_levels);

// The bytes of every map, from the level whose size is `resolution` (0: the first) down to one texel.
struct Encoded {
  std::vector<uint8_t> maps[4];
  uint32_t size = 0, levels = 0;
};
Encoded encode(const Material& material, uint32_t resolution);

// Calls work(from, to) for bands of rows on all cores.
void inBands(int rows, const auto& work);

float toLinear(uint8_t byte);
uint8_t linearToByte(float value);  // sRGB
uint8_t unitToByte(float value);    // 0 to 1
inline float luminance(const float* c) { return 0.2126f * c[0] + 0.7152f * c[1] + 0.0722f * c[2]; }

}  // namespace treegen::pbr

#include <algorithm>
#include <future>
#include <thread>

namespace treegen::pbr {

void inBands(int rows, const auto& work) {
  const int bands = std::clamp(rows / 32, 1, int(std::max(1u, std::thread::hardware_concurrency())));
  const auto start = [&](int band) { return int(int64_t(rows) * band / bands); };
  std::vector<std::future<void>> others;
  for (int band = 1; band < bands; band++)
    others.push_back(std::async(std::launch::async, [&, band] { work(start(band), start(band + 1)); }));
  work(0, start(1));
  for (auto& other : others) other.get();
}

}  // namespace treegen::pbr
