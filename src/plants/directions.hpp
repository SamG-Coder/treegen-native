// How leaves and flowers are spread around their stems.
#pragma once
#include "maths.hpp"

namespace treegen {

// The golden angle, from one leaf to the next.
inline const double turn = PI * (3 - std::sqrt(5.0));

// A level direction, as long as `length`.
inline V3 ray(double angle, double length = 1) { return {std::cos(angle) * length, 0, std::sin(angle) * length}; }

}  // namespace treegen
