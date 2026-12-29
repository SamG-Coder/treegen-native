#pragma once
#include <treegen/treegen.h>
#include <cstdint>
#include <span>

namespace treegen::export_data {
// A plant can have no pictures or no geometry (painted soil).
struct texture_views {
  tg_image colour, normal, orm;
};
inline texture_views textures(const tg_part& p) noexcept {
  return {p.colour, p.normal, p.orm};
}
// tg_image::levels counts the *smaller* pictures, excluding level zero.
inline std::uint32_t mip_count(const tg_image& image) noexcept {
  return image.texels && image.width && image.height ? image.levels+1 : 0;
}
inline std::span<const std::uint8_t> mip(const tg_image& image, std::uint32_t level) noexcept {
  if (!image.texels || !image.width || !image.height || level >= mip_count(image) ||
      image.width > 8192 || image.height > 8192) return {};
  auto w = image.width, h = image.height;
  std::size_t offset = 0;
  for (std::uint32_t i = 0; i < level; ++i) {
    if (w == 1 && h == 1) return {};
    offset += std::size_t(w)*h*4;
    if (w > 1) w /= 2;
    if (h > 1) h /= 2;
  }
  return {image.texels + offset, std::size_t(w)*h*4};
}
} // namespace treegen::export_data
