#include "pictures.hpp"

#include "../plants/atlas.hpp"
#include "condition.hpp"

namespace treegen {

TreeMaps paintTree(const Recipe& recipe) {
  const Recipe p = weathered(recipe);
  Canvas bark(int(p.bark_resolution ? p.bark_resolution : p.resolution));
  paintBark(bark, p);
  Canvas leaves{int(p.resolution)};
  paintTreeLeaves(leaves, p);
  if (isTreeMesh(p)) paintFlowerSurface(leaves, p, p.shape);
  return {finishMaps(std::move(bark), Surface::bark, false),
          finishMaps(std::move(leaves), Surface::leaf, plantKind(p.species).empty())};
}

}  // namespace treegen
