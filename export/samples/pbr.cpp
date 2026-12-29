#include <treegen/export/pbr.hpp>
#include <treegen/export/visit.hpp>
#include <charconv>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string_view>
#include <vector>
namespace fs=std::filesystem;
namespace ex=treegen::export_data;

static bool tga(const fs::path& path,const tg_pbr_map& map,int channel=-1){
    if(!map.texels || map.format!=TG_PBR_FORMAT_RGBA8 || !map.width || !map.height ||
       map.width>65535 || map.height>65535 || map.bytes<uint64_t(map.width)*map.height*4) return false;
    std::ofstream out(path,std::ios::binary);
    const unsigned n=channel<0?4:1;
    uint8_t head[18]={};
    head[2]=n==4?2:3;
    head[12]=uint8_t(map.width); head[13]=uint8_t(map.width>>8);
    head[14]=uint8_t(map.height); head[15]=uint8_t(map.height>>8);
    head[16]=uint8_t(n*8);head[17]=n==4?0x28:0x20;
    out.write(reinterpret_cast<char*>(head),18);
    std::vector<uint8_t> row(map.width*n);
    for(unsigned y=0;y<map.height;++y){
        auto* src=map.texels+size_t(y)*map.width*4;
        for(unsigned x=0;x<map.width;++x,src+=4){
            if(n==1) row[x]=src[channel];
            else {auto* b=row.data()+4*x;b[0]=src[2];b[1]=src[1];b[2]=src[0];b[3]=src[3];}
        }
        out.write(reinterpret_cast<char*>(row.data()),row.size());
    }
    out.close(); return bool(out);
}
static bool write(const fs::path& dest,const tg_pbr_material& m){
    if(!fs::create_directory(dest)) return false;
    return tga(dest/"base-colour.tga",m.base_colour) && tga(dest/"alpha.tga",m.base_colour,3)
        && tga(dest/"normal.tga",m.normal) && tga(dest/"roughness.tga",m.mask,0)
        && tga(dest/"occlusion.tga",m.mask,1) && tga(dest/"metallic.tga",m.mask,2)
        && tga(dest/"height.tga",m.mask,3) && tga(dest/"ROMH.tga",m.mask)
        && tga(dest/"scatter.tga",m.scatter);
}
int main(int argc,char** argv) try {
    if(argc<3 || argc>5){
        std::cerr<<"export_pbr <species> <new directory> [resolution] [seed]\n";return 1;
    }
    auto number=[](const char* text,int& n){
        auto end=text+std::char_traits<char>::length(text);
        auto [p,e]=std::from_chars(text,end,n);return e==std::errc{} && p==end;
    };
    int size=1024,seed=0;
    if((argc>3 && !number(argv[3],size)) || size<128 || size>4096 || (size&(size-1)) ||
        (argc>4 && !number(argv[4],seed))) return 2;
    fs::path dest(argv[2]);
    if(fs::exists(dest)){std::cerr<<"Choose a new directory\n";return 3;}
    tg_recipe* raw=nullptr;
    if(tg_recipe_create(argv[1],&raw)!=TG_OK){std::cerr<<tg_last_error()<<'\n';return 4;}
    std::unique_ptr<tg_recipe,decltype(&tg_recipe_destroy)> recipe(raw,tg_recipe_destroy);
    if(tg_recipe_set_number(raw,"resolution",size)!=TG_OK ||
       tg_recipe_set_number(raw,"barkResolution",size)!=TG_OK ||
       (argc>4 && tg_recipe_set_number(raw,"seed",seed)!=TG_OK)) return 5;
    tg_plant* plant=nullptr;
    if(tg_grow(raw,&plant)!=TG_OK){std::cerr<<tg_last_error()<<'\n';return 6;}
    std::unique_ptr<tg_plant,decltype(&tg_plant_destroy)> owner(plant,tg_plant_destroy);
    if(!fs::create_directories(dest)) return 7;
    std::ofstream manifest(dest/"maps.partial");
    manifest<<"folder,width,height,levels_generated,specular,ior\n";
    int written=0;
    auto status=ex::visit(plant,[&](ex::part_info info,const tg_part& p){
        if(!p.colour.texels) return TG_OK;
        ex::pbr_material m;
        auto result=ex::generate_pbr(p,m);
        if(result!=TG_OK){std::cerr<<tg_pbr_last_error()<<'\n';return result;}
        auto name=std::to_string(info.index)+(info.leaf?"-leaves":"-solid");
        if(!write(dest/name,*m)) return TG_ERROR_INTERNAL;
        manifest<<name<<','<<m->base_colour.width<<','<<m->base_colour.height<<','<<m->base_colour.levels<<','<<m->specular<<','<<m->ior<<'\n';
        ++written;
        return TG_OK;
    },[](const tg_part& part)->const tg_part&{return part;});
    manifest.close();
    if(!manifest || status!=TG_OK || !written) return 8;
    fs::rename(dest/"maps.partial",dest/"maps.csv");
    std::cout<<written<<" PBR materials exported\n";return 0;
} catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 9;}
