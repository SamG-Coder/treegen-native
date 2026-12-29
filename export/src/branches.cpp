#include "capture.hpp"
namespace treegen::export_data {
tg_result tg_grow_branches(const tg_recipe* recipe,tg_plant** out,branch_sink sink,void* context){
    const auto saved=detail::active;
    detail::active={sink,context};
    auto result=tg_grow(recipe,out);
    detail::active=saved;
    return result;
}
}
