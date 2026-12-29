#include <treegen/export/branches.hpp>
#include <treegen/export/collision.hpp>
#include <treegen/export/wind.hpp>
#include <treegen/export/impostors.hpp>
#include <treegen/export/lod.hpp>
#include <treegen/export/geometry.hpp>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
using namespace treegen::export_data;
namespace fs=std::filesystem;
int main(int argc,char** argv) try {
    bool test=argc==1;
    if(!test && argc!=3){std::cerr<<"export_structures <species> <new directory>\n";return 1;}
    fs::path out=test?fs::path{}:fs::path(argv[2]);
    if(!test && !fs::create_directories(out)) return 2;
    std::vector<branch_sample> samples;
    size_t triangles[3]{};
    for(unsigned level=0;level<3;++level){
        tg_recipe* raw=nullptr;
        if(tg_recipe_create(test?"English Oak":argv[1],&raw)!=TG_OK) return 3;
        std::unique_ptr<tg_recipe,decltype(&tg_recipe_destroy)> recipe(raw,tg_recipe_destroy);
        if(apply_lod(raw,level)!=TG_OK) return 4;
        tg_plant* plant=nullptr;
        auto sink=[](void* ptr,const branch_sample& s) noexcept {
            static_cast<std::vector<branch_sample>*>(ptr)->push_back(s);
        };
        if((level?tg_grow(raw,&plant):tg_grow_branches(raw,&plant,sink,&samples))!=TG_OK) return 5;
        std::unique_ptr<tg_plant,decltype(&tg_plant_destroy)> owner(plant,tg_plant_destroy);
        if(visit(plant,[&](part_info info,geometry_view g){
            triangles[level]+=g.triangles();
            if(!test){
                auto base=out/("lod"+std::to_string(level)+"-part"+std::to_string(info.index));
                std::ofstream pos(base.string()+".f32",std::ios::binary),idx(base.string()+".u32",std::ios::binary);
                pos.write(reinterpret_cast<const char*>(g.positions.data()),g.positions.size_bytes());
                idx.write(reinterpret_cast<const char*>(g.indices.data()),g.indices.size_bytes());
                pos.close();idx.close();
                if(!pos || !idx) return TG_ERROR_INTERNAL;
            }
            return TG_OK;
        },geometry)!=TG_OK) return 6;
        if(!level){
            impostor_strip atlas;
            if(impostors(plant,test?64:512,atlas)!=TG_OK) return 7;
            for(unsigned view=0;view<4;++view){
                unsigned filled=0;
                for(unsigned y=0;y<atlas.side;++y) for(unsigned x=0;x<atlas.side;++x)
                    filled+=atlas.rgba[4*((y*4+view)*atlas.side+x)+3]>0;
                if(!filled || filled==atlas.side*atlas.side) return 8;
            }
            if(!test){
                std::ofstream image(out/"impostors.rgba8",std::ios::binary),meta(out/"impostors.csv");
                image.write(reinterpret_cast<const char*>(atlas.rgba.data()),atlas.rgba.size());
                meta<<"side,views,width_m,center_y_m\n"<<atlas.side<<",4,"<<atlas.width<<','<<atlas.center_y<<'\n';
                image.close();meta.close();
                if(!image||!meta) return 9;
            }
        }
    }
    std::ofstream rings,caps;
    if(!test){
        rings.open(out/"branches.csv"); caps.open(out/"collision.csv");
        rings<<"id,parent,depth,parent_t,t,x,y,z,radius,flexibility,phase\n";
        caps<<"x,y,z,dx,dy,dz,radius,length\n";
    }
    size_t count=0,children=0;
    for(size_t i=0;i<samples.size();++i){
        auto s=samples[i]; auto w=wind(s);
        if(s.parent>=s.limb || !(w.flexibility>=0 && w.flexibility<=1)) return 10;
        children+=s.parent>=0;
        if(!test) rings<<s.limb<<','<<s.parent<<','<<s.depth<<','<<s.parent_t<<','<<s.t<<','<<s.x<<','<<s.y<<','<<s.z<<','<<s.radius<<','<<w.flexibility<<','<<w.phase<<'\n';
        capsule c{};
        if(i && collision(samples[i-1],s,c)){
            ++count;
            if(!test) caps<<c.x<<','<<c.y<<','<<c.z<<','<<c.dx<<','<<c.dy<<','<<c.dz<<','<<c.radius<<','<<c.length<<'\n';
        }
    }
    if(!test){rings.close();caps.close();if(!rings||!caps) return 11;}
    std::cout<<"rings="<<samples.size()<<" attached="<<children<<" capsules="<<count<<" triangles="<<triangles[0]<<","<<triangles[1]<<","<<triangles[2]<<'\n';
    return test && !(count && children && triangles[2]<triangles[1] && triangles[1]<triangles[0])?12:0;
} catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 13;}
