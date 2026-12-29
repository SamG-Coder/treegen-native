// Deliberately includes only the visitor. No registry changes or built-in groups.
#include <treegen/export/visit.hpp>
using namespace treegen::export_data;
struct count_triangles {
  uint32_t& calls;
  uint32_t operator()(const tg_part& part) const {
    ++calls;
    return part.index_count/3;
  }
};
int main() {
  tg_ground g{};
  g.size=sizeof g;
  if (tg_ground_preset("woodland",&g)!=TG_OK) return 1;
  tg_plant* p=nullptr;
  if (tg_grow_turf(&g,1,&p)!=TG_OK) return 2;
  uint32_t calls=0, total=0;
  const auto status=visit(p,[&](part_info, uint32_t n){total+=n;return TG_OK;},count_triangles{calls});
  const auto parts=tg_plant_part_count(p);
  tg_plant_destroy(p);
  return status==TG_OK && calls==parts && total>0 ? 0 : 3;
}
