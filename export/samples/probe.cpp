#include <treegen/export/visit.hpp>
#include <treegen/export/geometry.hpp>
#include <treegen/export/shading.hpp>
#include <treegen/export/textures.hpp>
#include <chrono>
#include <iostream>

int main(int argc,char** argv) {
  using namespace treegen::export_data;
  tg_recipe* r=nullptr;
  tg_plant* plant=nullptr;
  if(tg_recipe_create(argc>1?argv[1]:"English Oak",&r)!=TG_OK) return 1;
  auto grown=tg_grow(r,&plant);
  tg_recipe_destroy(r);
  if(grown!=TG_OK) return 2;
  using clock=std::chrono::steady_clock;
  constexpr int loops=100000;
  std::uint64_t bytes=0;
  auto start=clock::now();
  for(int i=0;i<loops;++i) {
    auto status=visit(plant,[&](part_info,geometry_view g,shading_view s,texture_views t) {
      bytes+=g.positions.size_bytes()+g.indices.size_bytes()+s.normals.size_bytes()+s.colours.size_bytes()+s.uvs.size_bytes();
      for(auto image:{t.colour,t.normal,t.orm})
        for(uint32_t level=0;level<mip_count(image);++level) bytes+=mip(image,level).size();
      return TG_OK;
    },geometry,shading,textures);
    if(status!=TG_OK) {tg_plant_destroy(plant);return 3;}
  }
  double ns=std::chrono::duration<double,std::nano>(clock::now()-start).count()/loops;
  std::cout<<tg_plant_part_count(plant)<<" parts, "<<bytes/loops<<" referenced bytes, "
           <<sizeof(geometry_view)+sizeof(shading_view)+sizeof(texture_views)
           <<" bytes of view descriptors per part, "<<ns<<" ns per metadata visit, "<<loops<<" visits\n";
  tg_plant_destroy(plant);
}
