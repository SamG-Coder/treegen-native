#pragma once
#include "branches.hpp"
#include <algorithm>
#include <cmath>
namespace treegen::export_data {
struct capsule {float x,y,z,dx,dy,dz,radius,length;};
// A capsule's length excludes its hemispheres. Consecutive rings only.
inline bool collision(const branch_sample& a,const branch_sample& b,capsule& out,
                      float min_radius=.06f,int max_depth=1) noexcept {
    float x=b.x-a.x,y=b.y-a.y,z=b.z-a.z,r=std::min(a.radius,b.radius);
    float length=std::sqrt(x*x+y*y+z*z);
    if(a.limb!=b.limb || a.depth>max_depth || !(b.t>a.t && length>1e-5f && r>=min_radius && r>0)) return false;
    out={(a.x+b.x)*.5f,(a.y+b.y)*.5f,(a.z+b.z)*.5f,x/length,y/length,z/length,r,length};
    return true;
}
}
