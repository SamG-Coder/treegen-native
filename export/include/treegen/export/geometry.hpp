#pragma once
#include <treegen/treegen.h>
#include <cstdint>
#include <span>

namespace treegen::export_data {
struct geometry_view {
  std::span<const float> positions; // xyz, metres, Y up
  std::span<const std::uint32_t> indices;
  std::size_t vertices() const { return positions.size()/3; }
  std::size_t triangles() const { return indices.size()/3; }
};

inline geometry_view geometry(const tg_part& p) noexcept {
  geometry_view out{};
  if (p.positions) out.positions = {p.positions, std::size_t(p.vertex_count)*3};
  if (p.indices) out.indices = {p.indices, p.index_count};
  return out;
}
} // namespace treegen::export_data
