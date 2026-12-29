#pragma once
#include <treegen/treegen.h>
#include <cstdint>

namespace treegen::export_data {
struct part_info {
  std::uint32_t index;
  bool leaf;
};

// A group is any callable accepting const tg_part&. The visitor consumes a
// part_info followed by the group results in the order requested. The plant
// owns all referenced storage. No registration, buffering or virtual dispatch.
template<class Consumer, class... Groups>
[[nodiscard]] tg_result visit(const tg_plant* plant, Consumer&& consume, Groups&&... groups) {
  if (!plant) return TG_ERROR_ARGUMENT;
  const auto count = tg_plant_part_count(plant);
  for (std::uint32_t i = 0; i < count; ++i) {
    tg_part raw{};
    raw.size = sizeof(raw);
    const auto status = tg_plant_part(plant, i, &raw);
    if (status != TG_OK) return status;
    const tg_part& part = raw;
    const tg_result result = consume(part_info{i, part.is_leaf != 0}, groups(part)...);
    if (result != TG_OK) return result;
  }
  return TG_OK;
}
} // namespace treegen::export_data
