// Levels and bytes of a material. Normals and roughness are averaged so that a smaller level reflects as much light
// as the larger one did: the spread of normals that a level can no longer show becomes roughness (Toksvig 2005).
#include "material.hpp"

#include <array>
#include <cmath>

namespace treegen::pbr {

namespace {

// The share of texels that alpha keeps, cut at a half.
double coverage(const Layer& colour, float scale) {
  size_t kept = 0;
  const size_t count = size_t(colour.size) * colour.size;
  for (size_t i = 0; i < count; i++) kept += colour.values[i * 4 + 3] * scale >= 0.5f;
  return double(kept) / double(count);
}

// Scales alpha so that as much is kept as at the first level (Castaño 2010).
void keepCoverage(Layer& colour, double wanted) {
  float low = 0, high = 4;
  for (int step = 0; step < 18; step++) {
    const float middle = (low + high) / 2;
    (coverage(colour, middle) < wanted ? low : high) = middle;
  }
  const float scale = (low + high) / 2;
  for (size_t i = 3; i < colour.values.size(); i += 4) colour.values[i] = std::min(1.0f, colour.values[i] * scale);
}

Layer halve(const Layer& from, bool weigh_by_alpha) {
  Layer to(std::max(1, from.size / 2));
  const int step = from.size > 1 ? 2 : 1;
  for (int y = 0; y < to.size; y++)
    for (int x = 0; x < to.size; x++) {
      float sum[4] = {}, weight = 0;
      for (int k = 0; k < 4; k++) {
        const float* t = from.at(std::min(x * step + (k & 1), from.size - 1), std::min(y * step + (k >> 1), from.size - 1));
        const float w = weigh_by_alpha ? t[3] : 1.0f;
        for (int c = 0; c < 3; c++) sum[c] += t[c] * w;
        sum[3] += t[3];
        weight += w;
      }
      float* out = to.at(x, y);
      // Colour under cut-out alpha comes from the texels that are kept, so that edges do not darken.
      const float divide = weight > 1e-6f ? weight : 4.0f;
      for (int c = 0; c < 3; c++) out[c] = weight > 1e-6f ? sum[c] / divide : 0;
      if (weight <= 1e-6f && weigh_by_alpha) {
        float plain[3] = {};
        for (int k = 0; k < 4; k++) {
          const float* t = from.at(std::min(x * step + (k & 1), from.size - 1), std::min(y * step + (k >> 1), from.size - 1));
          for (int c = 0; c < 3; c++) plain[c] += t[c] / 4;
        }
        for (int c = 0; c < 3; c++) out[c] = plain[c];
      }
      out[3] = sum[3] / 4;
    }
  return to;
}

}  // namespace

void addLevels(Material& material, const std::vector<std::vector<uint8_t>>& alpha_levels) {
  const double first_coverage = material.has_alpha ? coverage(material.colour[0], 1) : 1;
  while (material.colour.back().size > 1) {
    const size_t level = material.colour.size();
    material.colour.push_back(halve(material.colour.back(), material.has_alpha));
    material.normal.push_back(halve(material.normal.back(), false));
    material.mask.push_back(halve(material.mask.back(), false));
    material.scatter.push_back(halve(material.scatter.back(), false));
    Layer& colour = material.colour.back();
    if (!material.has_alpha) continue;
    const size_t texels = size_t(colour.size) * colour.size;
    if (level - 1 < alpha_levels.size() && alpha_levels[level - 1].size() == texels * 4)
      for (size_t i = 0; i < texels; i++) colour.values[i * 4 + 3] = alpha_levels[level - 1][i * 4 + 3] / 255.0f;
    else
      keepCoverage(colour, first_coverage);
  }
}

float toLinear(uint8_t byte) {
  static const std::array<float, 256> table = [] {
    std::array<float, 256> t{};
    for (int i = 0; i < 256; i++) {
      const double v = i / 255.0;
      t[size_t(i)] = float(v <= 0.04045 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4));
    }
    return t;
  }();
  return table[byte];
}

uint8_t linearToByte(float value) {
  const double v = std::clamp(double(value), 0.0, 1.0);
  return uint8_t(std::lround(255 * (v <= 0.0031308 ? v * 12.92 : 1.055 * std::pow(v, 1 / 2.4) - 0.055)));
}

uint8_t unitToByte(float value) { return uint8_t(std::lround(255 * std::clamp(double(value), 0.0, 1.0))); }

Encoded encode(const Material& material, uint32_t resolution) {
  size_t first = 0;
  if (resolution)
    while (first + 1 < material.colour.size() && uint32_t(material.colour[first].size) > resolution) first++;
  Encoded out;
  out.size = uint32_t(material.colour[first].size);
  out.levels = uint32_t(material.colour.size() - first);
  size_t bytes = 0;
  for (size_t level = first; level < material.colour.size(); level++) bytes += material.colour[level].values.size();
  for (auto& map : out.maps) map.resize(bytes);
  const bool tinted = material.surface == TG_PBR_LEAF || material.surface == TG_PBR_SOIL || material.surface == TG_PBR_WATER;
  size_t offset = 0;
  for (size_t level = first; level < material.colour.size(); level++) {
    const Layer &colour = material.colour[level], &normal = material.normal[level], &mask = material.mask[level],
                &scatter = material.scatter[level];
    const int n = colour.size;
    inBands(n, [&](int from, int to) {
      for (size_t i = size_t(from) * n * 4; i < size_t(to) * n * 4; i += 4) {
        uint8_t* c = &out.maps[0][offset + i];
        for (int k = 0; k < 3; k++) c[k] = linearToByte(colour.values[i + k]);
        c[3] = unitToByte(colour.values[i + 3]);
        // The mean normal is shorter than one by as much as the normals under it disagree.
        const float* v = &normal.values[i];
        const float length = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
        const float unit = length > 1e-6f ? 1 / length : 0;
        const float nz = length > 1e-6f ? v[2] * unit : 1;
        uint8_t* nb = &out.maps[1][offset + i];
        nb[0] = unitToByte(v[0] * unit * 0.5f + 0.5f);
        nb[1] = unitToByte(v[1] * unit * 0.5f + 0.5f);
        nb[2] = unitToByte(nz * 0.5f + 0.5f);
        nb[3] = 255;
        const float spread = length > 1e-3f ? std::max(0.0f, (1 - length) / length) : 1;
        const float* m = &mask.values[i];
        uint8_t* mb = &out.maps[2][offset + i];
        mb[0] = unitToByte(std::pow(std::min(1.0f, m[0] + spread), 0.25f));
        mb[1] = unitToByte(m[1]);
        mb[2] = unitToByte(m[2]);
        mb[3] = unitToByte(m[3]);
        const float* s = &scatter.values[i];
        uint8_t* sb = &out.maps[3][offset + i];
        for (int k = 0; k < 3; k++) sb[k] = tinted ? linearToByte(s[k]) : 0;
        sb[3] = tinted ? unitToByte(s[3]) : 0;
      }
    });
    offset += colour.values.size();
  }
  return out;
}

}  // namespace treegen::pbr
