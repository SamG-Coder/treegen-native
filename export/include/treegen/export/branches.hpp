#pragma once
#include <treegen/treegen.h>
namespace treegen::export_data {
// Ring centres and nominal radii in metres. A parent of -1 means unattached.
struct branch_sample {
    int32_t limb, parent, depth;
    float parent_t, t, x, y, z, radius;
};
using branch_sink = void (*)(void*,const branch_sample&) noexcept;
// Called synchronously during growth. Only commit samples after TG_OK.
extern "C" TG_API tg_result tg_grow_branches(const tg_recipe*,tg_plant**,branch_sink,void*);
}
