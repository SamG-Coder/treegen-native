// The ways in which flowers and grasses are drawn. All but the last go into a model or a picture, whichever the sink
// is, and the same seed gives the same plant in both.
#pragma once
#include "mesh.hpp"
#include "pictures.hpp"
#include "recipe.hpp"

namespace treegen {

void drawFlowers(const Recipe& recipe, Sink& sink, Random& random);                // flowers.cpp
void drawHerb(const Recipe& recipe, Sink& sink, Random& random, bool is_picture);  // herb.cpp
void drawTussock(const Recipe& recipe, Sink& sink, Random& random);                // tussock.cpp: one unit high
void strokeFlowers(const Recipe& recipe, Canvas& canvas);  // flower_strokes.cpp: a picture made with a brush

}  // namespace treegen
