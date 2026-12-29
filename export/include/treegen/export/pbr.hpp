#pragma once
#include <treegen/pbr.h>
#include <memory>

namespace treegen::export_data {
// Keep generated maps alive independently of the source part. One part per call.
struct release_pbr {
    void operator()(tg_pbr_material* p) const noexcept {tg_pbr_destroy(p);}
};
using pbr_material=std::unique_ptr<tg_pbr_material,release_pbr>;
inline tg_result generate_pbr(const tg_part& part,pbr_material& output,
                              const tg_pbr_options* options=nullptr) noexcept {
    tg_pbr_material* raw=nullptr;
    auto result=tg_pbr_from_part(&part,options,&raw);
    output.reset(raw);
    return result;
}
}
