// A grown plant, and the one function that grows any of them.
#pragma once
#include "mesh.hpp"
#include "pictures.hpp"
#include "recipe.hpp"

namespace treegen {

struct Part {
  Mesh mesh;
  Maps maps;
  bool is_leaf = false;  // thin enough for light to shine through
};

// Bark or stone first, then leaves. Parts without triangles are left out.
using Plant = std::vector<Part>;
Plant grow(const Recipe& recipe);

// --- What the families of plants provide. Each lives in a folder of its own. ---

Plant growRock(const Recipe& recipe);    // rocks/
Plant growNature(const Recipe& recipe);  // nature/: water plants, fungi, logs, shells
Plant growPatch(const Recipe& recipe);   // plants/: flowers, ferns, crops and tall grasses, modelled leaf by leaf
Plant growTree(const Recipe& recipe);    // trees/: trees and shrubs

// --- Ground -------------------------------------------------------------------

// Turf to walk on: `createGrassTile` in grass.js.
struct GrassSettings {
  std::string preset = "meadow";
  double seed = -1;  // these are as usual for the preset unless they are set
  double height = -1, width = -1, density = -1, bend = -1, patchiness = -1, dryness = -1;
  std::string green, tips;
  double size = 3;       // metres along a side of the tile
  bool is_round = true;  // thins the blades toward the rim, so that tiles may overlap without square edges
};
Mesh growGrass(const GrassSettings& settings);

// Earth, sand, litter: `generateGroundMaps` in ground.js.
struct GroundSettings {
  std::string preset = "meadow";
  std::string soil, green, tips;
  double seed = -1;
};
Maps paintGround(const GroundSettings& settings, int size);

}  // namespace treegen
