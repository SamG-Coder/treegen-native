#include <treegen/export/unreal/nanite.hpp>
#include <limits>
using namespace treegen::export_data::unreal;
int main() {
  float positions[]={0,0,0,-2,1,0,0,3,4,999,999,999};
  uint32_t indices[]={0,1,2};
  tg_part raw{};
  raw.positions=positions; raw.indices=indices;
  raw.vertex_count=4; raw.index_count=3; raw.is_leaf=1;
  const auto source=nanite_source(raw);
  auto box=bounds(source);
  if(!box.valid || box.low[0]!=-2 || box.high[1]!=3 || box.high[2]!=4) return 1;
  if(!source.thin_foliage || source.alpha_mask) return 2;
  uint8_t pixel[4]{};
  raw.colour={pixel,1,1,1};
  if(!nanite_source(raw).alpha_mask || nanite_source(raw).cutoff!=.5f) return 3;
  indices[2]=4;
  if(bounds(source).valid) return 4;
  indices[2]=2;
  positions[0]=std::numeric_limits<float>::quiet_NaN();
  if(bounds(source).valid || bounds(nanite_source(tg_part{})).valid) return 5;
}
