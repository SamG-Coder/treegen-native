#include <treegen/export/visit.hpp>
#include <treegen/export/geometry.hpp>
#include <treegen/export/shading.hpp>
#include <treegen/export/textures.hpp>
#include <cstdlib>
#include <iostream>
using namespace treegen::export_data;
#define REQUIRE(x) do { if (!(x)) { std::cerr << "failed at " << __LINE__ << '\n'; std::exit(1); } } while(false)

int main() {
  tg_recipe* recipe = nullptr;
  tg_plant* plant = nullptr;
  REQUIRE(tg_recipe_create("Silver Birch",&recipe)==TG_OK);
  REQUIRE(tg_recipe_set_number(recipe,"resolution",128)==TG_OK);
  REQUIRE(tg_grow(recipe,&plant)==TG_OK);
  tg_recipe_destroy(recipe);
  unsigned parts=0, leaves=0;
  auto consume = [&](part_info info, geometry_view g, shading_view s, texture_views t) {
    tg_part original{};
    original.size=sizeof original;
    REQUIRE(tg_plant_part(plant,info.index,&original)==TG_OK);
    REQUIRE(info.index==parts++ && info.leaf==bool(original.is_leaf));
    leaves+=info.leaf;
    REQUIRE(g.positions.data()==original.positions && g.vertices()==original.vertex_count);
    REQUIRE(g.indices.data()==original.indices && g.triangles()*3==original.index_count);
    REQUIRE(s.normals.data()==original.normals && s.colours.data()==original.colours);
    REQUIRE(s.uvs.data()==original.uvs && s.uvs.size()==2*g.vertices());
    REQUIRE(t.colour.texels==original.colour.texels && t.colour.width);
    REQUIRE(mip(t.colour,0).size()==t.colour.width*t.colour.height*4);
    REQUIRE(mip(t.colour,mip_count(t.colour)).empty());
    if (info.leaf) {
      REQUIRE(mip_count(t.colour)>1);
      REQUIRE(mip(t.colour,1).data()==t.colour.texels+mip(t.colour,0).size());
    }
    return TG_OK;
  };
  REQUIRE(visit(plant,consume,geometry,shading,textures)==TG_OK);
  REQUIRE(parts==tg_plant_part_count(plant) && leaves==1);
  REQUIRE(visit(nullptr,consume,geometry,shading,textures)==TG_ERROR_ARGUMENT);
  unsigned calls=0;
  REQUIRE(visit(plant,[&](part_info){++calls;return TG_ERROR_INTERNAL;})==TG_ERROR_INTERNAL && calls==1);
  tg_plant_destroy(plant);
  tg_ground ground{};
  ground.size=sizeof ground;
  REQUIRE(tg_ground_preset("woodland",&ground)==TG_OK);
  REQUIRE(tg_paint_soil(&ground,128,&plant)==TG_OK);
  REQUIRE(visit(plant,[](part_info,geometry_view g,texture_views t){
    return g.indices.empty() && g.positions.empty() && !mip(t.colour,0).empty() ? TG_OK : TG_ERROR_INTERNAL;
  },geometry,textures)==TG_OK);
  tg_plant_destroy(plant);
  REQUIRE(tg_grow_turf(&ground,1,&plant)==TG_OK);
  REQUIRE(visit(plant,[](part_info,geometry_view g,texture_views t){
    return g.vertices()>0 && mip(t.colour,0).empty() ? TG_OK : TG_ERROR_INTERNAL;
  },geometry,textures)==TG_OK);
  tg_plant_destroy(plant);
}
