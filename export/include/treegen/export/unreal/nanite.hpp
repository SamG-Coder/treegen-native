#pragma once
#include "../geometry.hpp"
#include "../shading.hpp"
#include <array>
#include <algorithm>
#include <cmath>

namespace treegen::export_data::unreal {
// Source attributes for an Unreal static mesh builder. Unreal owns cluster
// generation, streaming, fallback geometry and material compilation.
struct nanite_source_view {
  geometry_view mesh;
  shading_view surface;
  bool thin_foliage;
  bool alpha_mask;
  float cutoff;
};

inline nanite_source_view nanite_source(const tg_part& p) noexcept {
  return {geometry(p), shading(p), p.is_leaf != 0, p.is_leaf != 0 && p.colour.texels, .5f};
}

struct indexed_bounds {
  std::array<float, 3> low{}, high{};
  bool valid = false;
};

// Opt-in scan. Close-up plants may retain unused card vertices. Bounds and
// validity refer to indexed geometry only, and empty parts are never meshes.
inline indexed_bounds bounds(const nanite_source_view& source) noexcept {
  const auto& m = source.mesh;
  if (m.indices.empty() || m.indices.size()%3 || m.positions.size()%3) return {};
  indexed_bounds box;
  for (auto index : m.indices) {
    if (index >= m.vertices()) return {};
    for (int k = 0; k < 3; ++k) {
      const float f = m.positions[std::size_t(index)*3+k];
      if (!std::isfinite(f)) return {};
      if (!box.valid || f < box.low[k]) box.low[k] = f;
      if (!box.valid || f > box.high[k]) box.high[k] = f;
    }
    box.valid = true;
  }
  return box;
}
} // namespace treegen::export_data::unreal
