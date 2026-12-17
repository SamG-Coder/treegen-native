#include <stdexcept>

#include "pictures.hpp"

namespace treegen {

void paintTreeLeaves(Canvas& canvas, const Recipe& p) {
  const LeafProfile profile = leafProfile(p);
  const Colour tint = Colour(p.leaf).toSrgb(), tip = Colour(p.tips).toSrgb();
  const std::string_view organ = organShape(p);
  const bool is_mixed = isFruitShape(organ) || isFloweringShape(organ) || organ == "cone";
  if (profile.conifer()) {
    paintConifer(canvas, p, profile, tint, tip, is_mixed ? 2 : isTreeMesh(p) ? 3 : 4);
    if (!is_mixed) return;
  }
  throw std::logic_error("Not ported yet");
}

}  // namespace treegen
