#include <stdexcept>

#include "nature/forms.hpp"
#include "plant.hpp"

namespace treegen {

using std::abs, std::cos, std::exp, std::max, std::min, std::pow, std::sin;

namespace {

// Whoever knows a form better goes first.
constexpr Form (*families[])(const Row&) = {
    tidelineForm, marshForm, edibleForm, aridForm, canopyForm, forestFloorForm, gardenForm, waterForm,
};

bool isOneOf(std::string_view word, std::initializer_list<std::string_view> list) {
  return std::ranges::find(list, word) != list.end();
}

// Quarter circles that join into channels: nature/coral-pattern.js.
class CoralChannels {
 public:
  CoralChannels(double seed, int count) : columns_(count * 2), count_(count), phase_(seed * 0.013) {
    for (int i = 0; i < columns_ * count; i++) maze_.push_back(sin(i * 124.71 + seed) > 0);
  }
  double operator()(double u, double t) const {
    const double a = u * PI * 2 + phase_;
    const double x = u * columns_ + 0.17 * cos(29 * t + sin(6 * a));
    const double y = t * (count_ - 1) + 0.23 * cos(5 * a + sin(t * 16)) + 0.37;
    const double fx = std::floor(x), fy = std::floor(y);
    const double at = fy * columns_ + std::fmod(fx + columns_, columns_);
    const bool flip = at >= 0 && at < double(maze_.size()) && maze_[size_t(at)];
    const double dx = x - fx, dy = flip ? y - fy : 1 - y + fy;
    const double distance = min(std::hypot(dx, dy), std::hypot(1 - dx, 1 - dy));
    const double ridge = 0.5 + 0.5 * cos((distance - 0.5) * PI * 2.5);
    const double groove = 1 - 0.56 * max(0.0, 1 - abs(distance - 0.5) * 13);
    return ridge * groove * clamp(7 * t);
  }

 private:
  int columns_, count_;
  double phase_;
  std::vector<bool> maze_;
};

// Colours are in the mesh, so that stems, margins and flowers share one picture of four reliefs: stem, leaf, petal
// and fruit. From nature/texture.js.
Canvas paintNature(const Recipe& p, const Row& m, int n) {
  const Noise field(p.seed + 13);
  const std::string_view kind = m.text("kind"), form = m.text("form"), collection = m.text("collection");
  const bool is_timber = kind == "debris" || form == "drift", is_fungus = kind == "fungus";
  const bool is_shell = kind == "shore" && !is_timber && form != "wrackline";
  const bool is_coral = kind == "reef" && form != "bubble";
  const bool is_parallel = isOneOf(kind, {"bamboo", "marine", "succulent", "epiphyte", "marsh"}) ||
                           isOneOf(form, {"banana", "ti", "cane", "tulip", "cattail", "espeletia"});
  std::optional<CoralChannels> channels;
  if (form == "brain") channels.emplace(p.seed, int(m.number("count")));
  const double ribs = 6 + std::fmod(p.seed, 8);
  Canvas canvas(n);
  for (int y = 0, k = 0; y < n; y++)
    for (int x = 0; x < n; x++, k++) {
      const int tile = (x >= n / 2) + (y >= n / 2) * 2;
      const double u = std::fmod((x + 0.5) * 2 / n, 1), v = std::fmod((y + 0.5) * 2 / n, 1);
      const double q = abs(u - 0.5) * 2, grain = field.noise(u, v, 89, 101) - 0.5;
      const double warp = field.noise(u, v, 6, 9) - 0.5, cloud = field.noise(u, v, 12, 19) - 0.5;
      double elevation = 0.49 + 0.083 * grain + 0.15 * cloud + 0.23 * warp;
      double shade = 0.943 + 0.087 * cloud + 0.072 * grain + 0.096 * warp;
      if (tile == 0) {
        const double fibre = field.noise(u + 0.017 * warp, v, 43, 5);
        const double crack = max(0.0, 0.35 - fibre);
        elevation += 0.24 * fibre - (is_timber ? 1.16 : 0.36) * crack;
        shade += (is_timber ? 0.21 : 0.11) * (fibre - 0.55) - crack * (is_timber ? 1.18 : 0.3);
      } else if (tile == 1) {
        const double coordinate = is_parallel ? u * 18 + 0.13 * sin(7 * v) : v * ribs - q * 0.98 - q * q * 0.42;
        const double rib = exp(-q * 58) + pow(max(0.0, cos(2 * PI * coordinate)), 12) * 0.54;
        const double network = exp(-field.cells(u, v, 27, 33) * 16);
        elevation += 0.74 * (0.26 * rib + 0.108 * network);
        shade += p.veins * (0.124 * rib + 0.047 * network - 0.032);
      } else if (tile == 2) {
        const double pleat = sin(u * 95 + 5 * v + warp);
        elevation += pleat * 0.097 + grain * 0.07;
        shade += 0.045 * pleat - 0.048 * pow(1 - v, 3);
      } else if (is_coral) {
        const double pores = exp(-field.cells(u, v, 21, 29) * 17);
        elevation += 0.12 * cloud - 0.27 * pores;
        shade += 0.063 * cloud - 0.26 * pores;
        if (channels) {
          const double channel = (*channels)((u - 0.024) / 0.952, (v - 0.024) / 0.952);
          elevation += 0.54 * (channel - 0.45);
          shade *= 0.59 + 0.7 * channel;
        }
      } else if (is_shell) {
        const double lines = sin(201 * v + 2 * warp + 0.61 * sin(u * 19));
        elevation += 0.082 * lines;
        shade += 0.06 * lines + 0.063 * sin(47 * v + warp);
      } else if (kind == "lichen") {
        const double ridges = exp(-field.cells(u, v, 11, 15) * 9);
        elevation += 0.24 * ridges;
        shade += 0.22 * ridges - 0.094;
      } else if (is_fungus) {
        const double pit = form == "morel" ? min(1.0, field.cells(u, v, 17, 14) * 4) : 0.29 * max(0.0, cloud);
        elevation -= 0.41 * pit;
        shade -= 0.46 * pit;
      } else if (is_timber) {
        const double ring = sin(112 * v + 1.6 * warp + sin(u * PI * 6));
        elevation += ring * 0.17;
        shade += ring * 0.093;
      } else {
        elevation += 0.22 * grain;
        shade += 0.11 * grain;
      }
      if (tile == 2 && collection == "epiphytes") shade -= max(0.0, field.noise(u, v, 34, 31) - 0.61) * square(1 - v) * 1.27;
      const auto at = size_t(k);
      canvas.height[at] = float(clamp(0.5 + (elevation - 0.5) * (p.veins / 0.74)));
      const double height = canvas.height[at];
      canvas.albedo[at * 4] = toByte(shade * 255);
      canvas.albedo[at * 4 + 1] = toByte((shade + 0.015 * cloud) * 255);
      canvas.albedo[at * 4 + 2] = toByte((shade - 0.02 * warp) * 255);
      canvas.albedo[at * 4 + 3] = 255;
      canvas.orm[at * 4] = toByte(205 + height * 55);
      canvas.orm[at * 4 + 1] = toByte(255 * (p.roughness + 0.082 * grain + 0.11 * cloud));
      canvas.orm[at * 4 + 3] = toByte(255 * height);
    }
  return canvas;
}

}  // namespace

Plant growNature(const Recipe& recipe) {
  const Row& nature = tables::nature(recipe.species);
  Form draw = nullptr;
  for (const auto& family : families)
    if (!draw) draw = family(nature);
  if (!draw) throw std::logic_error(recipe.species + " is not ported yet");
  Brush brush(recipe, nature);
  draw(brush);
  Part part;
  part.mesh = brush.finish();
  // Nothing here is cut out by alpha or lets light through like a leaf.
  part.maps = finishMaps(paintNature(recipe, nature, int(recipe.resolution)), Surface::leaf, false);
  Plant plant;
  plant.push_back(std::move(part));
  return plant;
}

}  // namespace treegen
