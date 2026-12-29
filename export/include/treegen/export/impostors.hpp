#pragma once
#include "visit.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <vector>
namespace treegen::export_data {
// Four azimuths in one horizontal RGBA8 strip. Orthographic square in metres.
struct impostor_strip {
    unsigned side{};
    float width{},center_y{};
    std::vector<uint8_t> rgba;
};
inline tg_result impostors(const tg_plant* plant,unsigned side,impostor_strip& strip) {
    if(side<8 || side>2048) return TG_ERROR_ARGUMENT;
    float radius=0,lo=std::numeric_limits<float>::max(),hi=-lo;
    auto part=[](const tg_part& p)->const tg_part&{return p;};
    auto result=visit(plant,[&](part_info,const tg_part& p){
        for(uint32_t i=0;i<p.index_count;++i){
            if(p.indices[i]>=p.vertex_count) return TG_ERROR_ARGUMENT;
            auto v=p.positions+p.indices[i]*3;
            radius=std::max({radius,std::abs(v[0]),std::abs(v[2])});
            lo=std::min(lo,v[1]);hi=std::max(hi,v[1]);
        }
        return TG_OK;
    },part);
    if(result!=TG_OK || !(hi>lo)) return TG_ERROR_ARGUMENT;
    strip={side,1.04f*std::max(2*radius,hi-lo),.5f*(hi+lo),{}};
    strip.rgba.resize(side*side*16);
    std::vector<float> depth(side*side*4,-std::numeric_limits<float>::max());
    const float scale=side/strip.width;
    return visit(plant,[&](part_info,const tg_part& p){
        for(int view=0;view<4;++view) for(uint32_t i=0;i+2<p.index_count;i+=3){
            const auto* ids=p.indices+i;
            float x[3],y[3],z[3];
            for(int k=0;k<3;++k){
                auto v=p.positions+3*ids[k];
                float dx=(view%2?v[2]:v[0])*(view<2?1.f:-1.f);
                x[k]=side*.5f+scale*dx;
                y[k]=side*.5f-scale*(v[1]-strip.center_y);
                z[k]=(view%2?-v[0]:v[2])*(view<2?1.f:-1.f);
            }
            float d=(x[1]-x[0])*(y[2]-y[0])-(x[2]-x[0])*(y[1]-y[0]);
            if(std::abs(d)<1e-8f) continue;
            int xmax=std::min(int(side)-1,int(std::max({x[0],x[1],x[2]})));
            int ymax=std::min(int(side)-1,int(std::max({y[0],y[1],y[2]})));
            for(int b=std::max(0,int(std::min({y[0],y[1],y[2]})));b<=ymax;++b)
            for(int a=std::max(0,int(std::min({x[0],x[1],x[2]})));a<=xmax;++a){
                float u=((a+.5f-x[0])*(y[2]-y[0])-(b+.5f-y[0])*(x[2]-x[0]))/d;
                float v=((b+.5f-y[0])*(x[1]-x[0])-(a+.5f-x[0])*(y[1]-y[0]))/d;
                if(u<0 || v<0 || u+v>1) continue;
                auto sample=[&](const float* f,int n,int c){
                    return (1-u-v)*f[n*ids[0]+c]+u*f[n*ids[1]+c]+v*f[n*ids[2]+c];
                };
                auto offset=b*4*side+view*side+a;
                float distance=(1-u-v)*z[0]+u*z[1]+v*z[2];
                if(distance<=depth[offset]) continue;
                const auto& img=p.colour;
                const uint8_t* tex=nullptr;
                if(img.texels && img.width && img.height && p.uvs){
                    auto coord=[](float f,unsigned size){return std::min(size-1,unsigned((f-std::floor(f))*size));};
                    tex=img.texels+4*(coord(sample(p.uvs,2,1),img.height)*img.width+coord(sample(p.uvs,2,0),img.width));
                }
                if(tex && tex[3]<128) continue;
                depth[offset]=distance;
                for(int c=0;c<3;++c){
                    float color=p.colours?std::max(0.f,sample(p.colours,3,c)):1.f;
                    strip.rgba[4*offset+c]=uint8_t(std::min(255.f,(tex?tex[c]:255)*std::pow(color,1.f/2.2f)));
                }
                strip.rgba[4*offset+3]=255;
            }
        }
        return TG_OK;
    },part);
}
}
