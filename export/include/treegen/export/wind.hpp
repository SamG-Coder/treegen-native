#pragma once
#include "branches.hpp"
#include <algorithm>
#include <cmath>
namespace treegen::export_data {
struct wind_anchor {float flexibility, phase;};
// Normalized cantilever approximation, fixed roots and per-limb phase in radians.
inline wind_anchor wind(const branch_sample& p) noexcept {
    const float t=std::clamp(p.t,0.f,1.f);
    return {t*t/(1.f+20.f*std::max(0.f,p.radius)),float(uint32_t(p.limb)*2654435761u)*1.46291808e-9f};
}
}
