#pragma once
#include <treegen/treegen.h>
namespace treegen::export_data {
// Apply to a fresh recipe. Keep seed, height and branch layout controls unchanged.
inline tg_result apply_lod(tg_recipe* recipe,unsigned level) {
    if(!recipe || level>2) return TG_ERROR_ARGUMENT;
    if(!level) return TG_OK;
    const double scale=level==1?.65:.35;
    auto result=tg_recipe_set_number(recipe,"curveRes",scale);
    if(result==TG_OK) result=tg_recipe_set_number(recipe,"ringRes",scale);
    if(result==TG_OK) result=tg_recipe_set_text(recipe,"detail","balanced");
    return result;
}
}
