#pragma once
#include "../include/treegen/export/branches.hpp"
namespace treegen::export_data::detail {
struct capture {branch_sink sink; void* context;};
inline thread_local capture active{};
}
