// The small plants that are modelled leaf by leaf, one function for each kind.
#pragma once
#include "plant.hpp"

namespace treegen {

Plant growFern(const Recipe& recipe);
Plant growCrop(const Recipe& recipe);

}  // namespace treegen
