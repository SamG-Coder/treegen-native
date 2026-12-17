// A tree without its triangles: where every limb runs, and how leaves are strewn along the shoots. A graphics card
// makes bark and leaves from that, and as it can find any random number of a stream at once, it makes the same ones.
#pragma once
#include <treegen/treegen.h>

#include <vector>

#include "../recipe.hpp"

namespace treegen {

struct Skeleton {
  std::vector<tg_point> points;
  std::vector<tg_limb> limbs;
  std::vector<tg_spray> sprays;
  std::vector<tg_leaf> leaves;  // those that do not stand in a spray
  tg_foliage foliage{};
  tg_bark bark{};

  void clear();
  // Works out how much light comes through to every limb, spray and leaf, and how large the tree is. `size` is the
  // square of the length of a leaf for a tree of ten metres.
  void finish(double height, double size, bool is_woody);

 private:
  std::vector<float> grid_;
};

// Grows a tree or shrub of the recipe into `skeleton`, whose memory is used again.
void growSkeleton(const Recipe& recipe, Skeleton& skeleton);

}  // namespace treegen
