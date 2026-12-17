// Grows flowers and grasses: the model and its picture. Ported from `growBase` in grow.js, growTussock in
// plants/tussock.js and paintCover in plants/paint.js.
#include "plants/atlas.hpp"
#include "plants/flower_parts.hpp"
#include "plants/flowers.hpp"
#include "plants/kinds.hpp"
#include "plants/leaf_veins.hpp"
#include "plants/paint.hpp"

namespace treegen {

namespace {

bool isHerb(const Row& cover) { return cover.has("tuft") || cover.has("arrangement"); }

// Grass that is swept to one side.
class WindsweptAtlas : public ProjectedAtlas {
 public:
  using ProjectedAtlas::ProjectedAtlas;
  void vertex(const V3& p, const V3& n, double u, double v, const Colour& c) override {
    ProjectedAtlas::vertex({p.x + p.y * 0.3, p.y, p.z}, n, u, v, c);
  }
};

// The whole plant from three sides.
void paintPlant(Canvas& canvas, const Recipe& recipe, const Row& cover, bool is_grass) {
  constexpr int views = 3;
  const double spread = cover.number("spread");
  Random random(recipe.seed);
  if (is_grass && !isHerb(cover)) {
    if (recipe.variant == "windswept") {
      WindsweptAtlas atlas(canvas, recipe, spread, views);
      return drawTussock(recipe, atlas, random);
    }
    ProjectedAtlas atlas(canvas, recipe, spread, views);
    return drawTussock(recipe, atlas, random);
  }
  Recipe upright = recipe;
  upright.height = 1;
  upright.spread = spread;
  upright.lean = 0;
  if (isHerb(cover)) {
    ProjectedAtlas atlas(canvas, upright, spread, views);
    drawHerb(upright, atlas, random, true);
  } else if (tables::country_flowers(recipe.species) || wildHabit(recipe.species)) {
    ProjectedAtlas atlas(canvas, upright, spread, views);
    drawFlowers(upright, atlas, random);
  } else strokeFlowers(recipe, canvas);
}

Maps paintCover(const Recipe& recipe, const Row& cover, bool is_grass) {
  Canvas canvas(int(recipe.resolution));
  if (recipe.density) {
    paintPlant(canvas, recipe, cover, is_grass);
    padCutouts(canvas, cover.has("arrangement") && cover.number("stems", cover.number("count")) <= 5);
    paintFlowerSurface(canvas, recipe, cover.text("form"), is_grass);
  }
  if (const LeafVeins* veins = leafVeins(recipe.species)) paintLeafVeins(canvas, *veins);
  return finishMaps(std::move(canvas), Surface::leaf, false);
}

Plant finished(Mesh mesh, Maps maps) {
  mesh.computeNormals();
  Plant plant;
  plant.push_back({std::move(mesh), std::move(maps), true});
  return plant;
}

}  // namespace

Plant growFlower(const Recipe& recipe) {
  const Row& cover = tables::cover(recipe.species);
  Batch batch;
  Random random(recipe.seed);
  if (isHerb(cover)) drawHerb(recipe, batch, random, false);
  else drawFlowers(recipe, batch, random);
  return finished(std::move(batch).geometry(), paintCover(recipe, cover, false));
}

Plant growGrass(const Recipe& recipe) {
  const Row& cover = tables::cover(recipe.species);
  Batch batch;
  Random random(recipe.seed);
  if (isHerb(cover)) drawHerb(recipe, batch, random, false);
  else drawTussock(recipe, batch, random);
  Mesh mesh = std::move(batch).geometry();
  if (!isHerb(cover)) {
    const double height = recipe.height * (recipe.variant == "short" ? 0.58 : 1);
    const double width = height * recipe.spread / cover.number("spread");
    const double lean = recipe.lean + (recipe.variant == "windswept" ? 0.3 : 0);
    for (size_t i = 0; i < mesh.corners(); i++) {
      const V3 p = mesh.position(i);
      const double y = p.y * height;
      mesh.setPosition(i, {p.x * width + y * lean, y, p.z * width});
    }
  }
  return finished(std::move(mesh), paintCover(recipe, cover, true));
}

}  // namespace treegen
