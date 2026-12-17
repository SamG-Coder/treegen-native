// Five plants whose leaves are drawn after real ones: their pictures, and the folded blades that are seen from close
// by. Ported from plants/native-leaves.js.
#pragma once
#include "../pictures.hpp"
#include "../plants/surfaces.hpp"

namespace treegen {

struct NativeLeaf {
  enum class Veins { feathered, trinerved, loop, palmate };

  Veins veins = Veins::feathered;
  bool is_herb = false;  // fills one panel of the flowers instead of the quarters for leaves
  bool is_round = false;  // at its foot
  int pairs = 0, leaflets = 0, teeth = 0, lobes = 0;
  double petiole = 0;  // the share of the length that the stalk takes up
  double rough = 0.5, sinus = 0;
  double width = 0;  // half the width for the length, where a tree asks for it
};

// Nothing for all other plants, and from afar.
const NativeLeaf* nativeLeaf(const Recipe& recipe);

// Draws them over what is there already: `leafPanels`. `tint` is sRGB.
void paintLeafPanels(Canvas& canvas, const NativeLeaf& leaf, const Colour& tint);

// A blade that is folded along its midrib: `folded`. `tile` is the quarter of the picture.
void addFoldedLeaf(Sink& sink, const NativeLeaf& leaf, const V3& base, const V3& direction, const V3& side,
                   double length, double width, const Colour& colour, int tile = 0, double scale = 1);
// A leaf with separate leaflets on both sides of its axis: `compound`.
void addCompoundLeaf(Surfaces& brush, const NativeLeaf& leaf, const V3& base, const V3& direction, const V3& side,
                     double length, const Colour& green, const Colour& tint);

}  // namespace treegen
