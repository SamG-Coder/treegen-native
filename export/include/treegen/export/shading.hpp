#pragma once
#include <treegen/treegen.h>
#include <span>

namespace treegen::export_data {
struct shading_view {
  std::span<const float> normals; // xyz
  std::span<const float> colours; // linear rgb, values may exceed one
  std::span<const float> uvs;     // unwrapped cycles
};

inline shading_view shading(const tg_part& p) noexcept {
  const std::size_t n = p.vertex_count;
  shading_view out{};
  if (p.normals) out.normals = {p.normals, n*3};
  if (p.colours) out.colours = {p.colours, n*3};
  if (p.uvs) out.uvs = {p.uvs, n*2};
  return out;
}
} // namespace treegen::export_data
