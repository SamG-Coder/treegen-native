// Example file consumer of the same borrowed groups as a renderer.
// File I/O stays out of treegen and out of the export headers.
#include <treegen/export/visit.hpp>
#include <treegen/export/unreal/nanite.hpp>
#include <treegen/export/textures.hpp>
#include <bit>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <memory>
#include <string_view>

namespace fs = std::filesystem;
namespace data = treegen::export_data;
static_assert(std::endian::native==std::endian::little);
static_assert(sizeof(float)==4 && std::numeric_limits<float>::is_iec559);

struct files {
  fs::path folder;
  std::ofstream& index;

  template<class T>
  bool channel(const std::string& name, std::span<const T> bytes, int components,
               uint32_t width=0, uint32_t height=0, uint32_t level=0) const {
    if(bytes.empty()) return true;
    const auto size = std::streamsize(bytes.size_bytes());
    std::ofstream file(folder/name, std::ios::binary);
    file.write(reinterpret_cast<const char*>(bytes.data()),size);
    file.close();
    if(!file) return false;
    index<<folder.filename().string()<<'/'<<name<<','<<size<<','<<components<<','
         <<width<<','<<height<<','<<level<<'\n';
    return bool(index);
  }

  bool image(const char* name, tg_image map) const {
    for(uint32_t level=0;level<data::mip_count(map);++level) {
      auto bytes=data::mip(map,level);
      if(bytes.empty() || !channel(std::string(name)+"-"+std::to_string(level)+".rgba8",
            bytes,4,std::max(1u,map.width>>level),std::max(1u,map.height>>level),level)) return false;
    }
    return true;
  }
};

int main(int argc,char** argv) try {
  if(argc!=4) {
    std::cerr<<"export_buffers <species> <new directory> geometry|shading|textures|nanite|all\n";
    return 1;
  }
  const std::string_view mode=argv[3];
  if(mode!="geometry" && mode!="shading" && mode!="textures" && mode!="nanite" && mode!="all") return 1;
  const fs::path out=argv[2];
  if(fs::exists(out)) {std::cerr<<"Choose a new directory\n";return 2;}
  tg_recipe* raw=nullptr;
  if(tg_recipe_create(argv[1],&raw)!=TG_OK) {std::cerr<<tg_last_error()<<'\n';return 3;}
  std::unique_ptr<tg_recipe,decltype(&tg_recipe_destroy)> recipe(raw,tg_recipe_destroy);
  tg_plant* plant=nullptr;
  if(tg_grow(recipe.get(),&plant)!=TG_OK) {std::cerr<<tg_last_error()<<'\n';return 4;}
  std::unique_ptr<tg_plant,decltype(&tg_plant_destroy)> owner(plant,tg_plant_destroy);
  if(!fs::create_directories(out)) return 5;
  std::ofstream index(out/"buffers.partial");
  index<<"path,bytes,components,width,height,mip\n";
  const auto write=[&](data::part_info info,const tg_part& p) {
    files writer{out/(std::to_string(info.index)+(info.leaf?"-leaf":"-solid")),index};
    if(!fs::create_directory(writer.folder)) return TG_ERROR_INTERNAL;
    if(mode=="geometry"||mode=="all"||mode=="nanite") {
      auto g=data::geometry(p);
      if(!writer.channel("position.f32",g.positions,3)||!writer.channel("index.u32",g.indices,3)) return TG_ERROR_INTERNAL;
    }
    if(mode=="shading"||mode=="all"||mode=="nanite") {
      auto s=data::shading(p);
      if(!writer.channel("normal.f32",s.normals,3)||!writer.channel("colour.f32",s.colours,3)||
         !writer.channel("uv.f32",s.uvs,2)) return TG_ERROR_INTERNAL;
    }
    if(mode=="textures"||mode=="all"||mode=="nanite") {
      auto t=data::textures(p);
      if(!writer.image("albedo",t.colour)) return TG_ERROR_INTERNAL;
      if(mode!="nanite"&&(!writer.image("normal",t.normal)||!writer.image("orm",t.orm))) return TG_ERROR_INTERNAL;
    }
    if(mode=="nanite" && p.index_count) {
      auto src=data::unreal::nanite_source(p);
      auto b=data::unreal::bounds(src);
      if(!b.valid) return TG_ERROR_ARGUMENT;
      std::ofstream meta(writer.folder/"source.csv");
      meta.precision(std::numeric_limits<float>::max_digits10);
      meta<<"min_x,min_y,min_z,max_x,max_y,max_z,alpha_mask,cutoff\n";
      for(auto v:b.low) meta<<v<<',';
      for(auto v:b.high) meta<<v<<',';
      meta<<src.alpha_mask<<','<<src.cutoff<<'\n';
      meta.close();
      if(!meta) return TG_ERROR_INTERNAL;
    }
    return TG_OK;
  };
  auto identity=[](const tg_part& part)->const tg_part& {return part;};
  if(data::visit(plant,write,identity)!=TG_OK) return 6;
  index.close();
  if(!index) return 7;
  fs::rename(out/"buffers.partial",out/"buffers.csv");
  std::cout<<"Wrote "<<tg_plant_part_count(plant)<<" parts to "<<out<<'\n';
  return 0;
} catch(const std::exception& e) {
  std::cerr<<e.what()<<'\n';
  return 8;
}
