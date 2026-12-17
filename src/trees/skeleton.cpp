#include "skeleton.hpp"

#include <algorithm>
#include <cfloat>
#include <cmath>

#include "../maths.hpp"

namespace treegen {

void Skeleton::clear() {
  points.clear();
  limbs.clear();
  sprays.clear();
  leaves.clear();
  foliage = {};
}

// The same idea as `Tree::shade`: leaves are counted in a coarse grid, and whatever lies below and inside of them
// gets darker. Here every spray counts as a whole, and the cells are twice as wide.
void Skeleton::finish(double height, double size, bool is_woody) {
  constexpr int N = 24, layer = N * N;
  const float scale = float(N / (1.7 * height));
  grid_.assign(size_t(N) * layer, 0);
  const auto cell = [](float v) { return std::clamp(int(v), 0, N - 1); };
  const auto index = [&](float x, float y, float z) {
    return size_t(cell(x * scale + N / 2.0f) + N * cell(z * scale + N / 2.0f) + layer * cell(y * scale + 0.08f / 1.7f * N));
  };
  // A cell holds eight of the small ones.
  const float share = float(size * 0.48 / 8);
  const auto lineOf = [&](const tg_spray& spray) {
    return std::pair(&points[spray.first_point], &points[spray.first_point + spray.point_count - 1]);
  };
  for (const tg_spray& spray : sprays) {
    const auto [a, b] = lineOf(spray);
    for (const float t : {0.35f, 0.8f})
      grid_[index(a->x + (b->x - a->x) * t, a->y + (b->y - a->y) * t, a->z + (b->z - a->z) * t)] += share * float(spray.leaf_count) / 2;
  }
  for (const tg_leaf& leaf : leaves) grid_[index(leaf.base[0], leaf.base[1], leaf.base[2])] += share;
  for (int y = N - 2; y >= 0; y--)
    for (int z = 1; z < N - 1; z++)
      for (int x = 1; x < N - 1; x++) {
        float* here = &grid_[size_t(x + z * N + y * layer)];
        const float* above = here + layer;
        *here = *here * 1.86f + 0.74f * (above[0] * 0.4f + 0.15f * (above[-1] + above[1] + above[-N] + above[N]));
      }
  const auto openAt = [&](float x, float y, float z) {
    const float open = 0.18f + 0.82f * std::exp(-grid_[index(x, y, z)] * 1.28f);
    return is_woody ? 0.48f + 0.52f * open : open;
  };
  const auto openOf = [&](const tg_point& p) { return openAt(p.x, p.y, p.z); };

  float low[3] = {FLT_MAX, FLT_MAX, FLT_MAX}, high[3] = {-FLT_MAX, -FLT_MAX, -FLT_MAX};
  const auto hold = [&](float x, float y, float z, float around) {
    const float at[3] = {x, y, z};
    for (int k = 0; k < 3; k++) {
      low[k] = std::min(low[k], at[k] - around);
      high[k] = std::max(high[k], at[k] + around);
    }
  };
  for (const tg_point& p : points) hold(p.x, p.y, p.z, p.radius);
  for (tg_limb& limb : limbs) {
    const tg_point *first = &points[limb.first_point], *last = first + limb.point_count - 1;
    limb.open_foot = openOf(*first);
    limb.open_end = openOf(*last);
  }
  for (tg_spray& spray : sprays) {
    const auto [a, b] = lineOf(spray);
    spray.open_foot = openOf(*a);
    spray.open_end = openOf(*b);
    hold(a->x, a->y, a->z, foliage.reach);
    hold(b->x, b->y, b->z, foliage.reach);
  }
  for (tg_leaf& leaf : leaves) {
    const float open = openAt(leaf.base[0], leaf.base[1], leaf.base[2]);
    for (float& c : leaf.colour) c *= open;
    hold(leaf.base[0], leaf.base[1], leaf.base[2], 0);
    hold(leaf.base[0] + leaf.direction[0] * leaf.length, leaf.base[1] + leaf.direction[1] * leaf.length, leaf.base[2] + leaf.direction[2] * leaf.length,
         leaf.half_width);
  }
  std::copy(low, low + 3, foliage.box_min);
  std::copy(high, high + 3, foliage.box_max);
}

}  // namespace treegen
