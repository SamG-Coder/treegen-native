#include "plants/paint.hpp"

namespace treegen {

void padCutouts(Canvas& canvas, bool fine_stems) {
  auto& [n, albedo, orm, height] = canvas;
  const int cell = n / 2;
  const size_t row = size_t(n) * 4;
  const bool keeps_rim = fine_stems && n <= 128;
  std::vector<size_t> rim;
  for (int y = 0; y < n; y++)
    for (int x = 0; x < n; x++) {
      const size_t i = size_t(y) * row + size_t(x) * 4;
      if (albedo[i + 3]) continue;
      const int u = x % cell, v = y % cell;
      size_t source;
      if (u && albedo[i - 1]) source = i - 4;
      else if (u < cell - 1 && albedo[i + 7]) source = i + 4;
      else if (v && albedo[i - row + 3]) source = i - row;
      else if (v < cell - 1 && albedo[i + row + 3]) source = i + row;
      else continue;
      if (keeps_rim && u > 0 && v > 0 && u < cell - 1 && v < cell - 1) rim.push_back(i);
      for (size_t c = 0; c < 3; c++) {
        albedo[i + c] = albedo[source + c];
        orm[i + c] = orm[source + c];
      }
    }
  for (const size_t i : rim) albedo[i + 3] = orm[i + 3] = 160;
}

}  // namespace treegen
