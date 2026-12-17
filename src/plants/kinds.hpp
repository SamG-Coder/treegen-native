// The four kinds of small plants. `growPatch` picks the right one.
#pragma once
#include "plant.hpp"

namespace treegen {

Plant growFlower(const Recipe& recipe);  // cover.cpp
Plant growGrass(const Recipe& recipe);   // cover.cpp
Plant growCrop(const Recipe& recipe);    // crop.cpp
Plant growFern(const Recipe& recipe);    // fern.cpp

}  // namespace treegen
