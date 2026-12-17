// Places the leaves of a spray as TreeGen does: `Foliage::spray`, `place` and `blade` in src/trees/foliage.cpp. Every
// leaf can be worked out on its own, because the n-th random number of a stream follows from its state and n.
//
// Include this after the structures `TgSpray` and `TgFoliage`, which are those of treegen.h (with `needle_length` and
// `leaf_length` for their `length`, a word that GLSL keeps for itself), and define
//   TG_POINT(i)     the position of point i, as a vec3
//   TG_LIGHT(s, t)  how much light leaves get at `t` along spray s. Where light is traced, 1.0
#ifndef TREEGEN_LEAVES
#define TREEGEN_LEAVES
#ifndef TG_LIGHT
#define TG_LIGHT(s, t) mix(s.open_foot, s.open_end, t)
#endif

const uint TG_ALTERNATE = 1u, TG_NATIVE = 2u, TG_BANK = 4u, TG_NEEDLES = 8u, TG_PINE = 16u, TG_GUM = 32u;
const uint TG_ORGANS = 64u, TG_BLOOM = 128u, TG_OUTER_BLOOM = 256u, TG_MAGNOLIA = 512u;
const uint TG_OWN_ORGANS = 1024u, TG_CONES = 2048u, TG_GUM_BLOSSOM = 4096u, TG_HANGING_ORGANS = 8192u;

struct TgPlacedLeaf {
  vec3 base;
  float size;       // its length
  vec3 direction;
  float halfWidth;  // as a share of the length
  vec3 side;
  uint tile;        // the quarter of the picture
  vec3 normal;
  float along;      // where on the shoot it stands
  vec3 colour;      // a factor for the picture
  float curl;
  bool isOrgan;     // a flower, cone or fruit in place of a leaf
};

// A stream of random numbers, entered anywhere.
uint tgStream;
float tgRandom() {
  tgStream += 0x6d2b79f5u;
  uint t = tgStream;
  t = (t ^ (t >> 15)) * (t | 1u);
  t ^= t + (t ^ (t >> 7)) * (t | 61u);
  return float(t ^ (t >> 14)) * (1.0 / 4294967296.0);
}
float tgEven() { return tgRandom() * 2.0 - 1.0; }  // from -1 to 1

vec3 tgTurn(vec3 v, vec3 axis, float angle) {
  const float c = cos(angle), s = sin(angle);
  return v * c + cross(axis, v) * s + axis * dot(axis, v) * (1.0 - c);
}

TgPlacedLeaf tgLeaf(TgFoliage f, TgSpray s, uint i) {
  const float PI_ = 3.14159265;
  const vec3 up = vec3(0, 1, 0);
  const bool bank = (f.flags & TG_BANK) != 0u, needles = (f.flags & TG_NEEDLES) != 0u, pine = (f.flags & TG_PINE) != 0u;
  tgStream = s.random + i * f.draws * 0x6d2b79f5u;
  const vec3 foot = TG_POINT(s.first_point), tip = TG_POINT(s.first_point + s.point_count - 1u);
  const vec3 chord = normalize(tip - foot + vec3(0, 1e-9, 0));
  const float count = float(s.leaf_count);
  const uint group = f.group;
  const float at = group == 1u ? float(i) + tgRandom() : (float(i / group) + 0.5) * count / ceil(count / float(group));
  const float t = bank && i == s.leaf_count - 1u ? 1.0 : s.start + (1.0 - s.start) * at / count;
  const float place = t * float(s.point_count - 1u);
  const uint k = min(s.point_count - 2u, uint(place));
  const vec3 a = TG_POINT(s.first_point + k), b = TG_POINT(s.first_point + k + 1u);
  TgPlacedLeaf leaf;
  leaf.base = mix(a, b, place - float(k));
  leaf.along = t;
  vec3 dir, side;
  float size;
  float tint = 1.0;
  if (bank) {
    // Needle shoots lie to both flanks of their bough.
    const vec3 flank = tgTurn(normalize(cross(chord, abs(chord.y) > 0.95 ? vec3(0, 0, 1) : up)), chord, 0.37 * sin(s.phase));
    const vec3 over = cross(flank, chord);
    const bool leader = t == 1.0;
    const float jitter = tgEven();
    const float turn = ((i & 1u) != 0u ? -1.0 : 1.0) * (cos(s.phase) < 0.0 ? -1.0 : 1.0);
    const vec3 tangent = normalize(mix(normalize(b - a), chord, 0.36));
    const float sweep = leader ? jitter * 0.07 : turn * (1.12 - 0.54 * t + 0.32 * jitter);
    const float lift = (pine ? 0.39 - 0.55 * f.droop : 0.31 * t - 0.53 * f.droop) + tgEven() * (pine ? 0.36 : 0.37);
    dir = normalize(tangent + flank * sweep + over * lift);
    side = tgTurn(normalize(cross(dir, over)), dir, (pine ? 0.84 : 0.64) * sin(s.phase + float(i) * 2.4) + (pine ? 0.19 : 0.24) * tgEven());
    size = s.needle_length * (leader ? 1.06 : 0.83 + 0.11 * t) * (1.0 + 0.21 * tgEven());
    tint = 0.91 + 0.16 * t;
  } else {
    float angle;
    if (group > 1u) angle = s.phase + float(i / group) * PI_ * 0.5 + float(i % group) * 2.0 * PI_ / float(group);
    else angle = ((f.flags & TG_ALTERNATE) != 0u ? float(i) * PI_ : float(i) * 2.39996) + s.phase + tgEven() * ((f.flags & TG_NATIVE) != 0u ? 0.45 : 0.072);
    if (needles) {
      const vec3 u = normalize(cross(chord, abs(chord.y) > 0.95 ? vec3(0, 0, 1) : up)), v = cross(chord, u);
      dir = chord * (0.6 + 0.23 * tgEven() + 0.45 * t) + u * (cos(angle) * 0.8) + v * (sin(angle) * 0.8);
      dir.y -= f.droop * (1.0 - t * 0.54);
      dir = normalize(dir);
      side = v * cos(angle) - u * sin(angle);
      side = tgTurn(normalize(side - dir * dot(side, dir)), dir, tgEven() * 0.79);
    } else {
      dir = normalize(vec3(cos(angle), tgEven() * 0.74 + 0.39 - f.droop, sin(angle)) + chord * f.forward);
      side = tgTurn(vec3(-sin(angle), 0, cos(angle)), dir, tgEven() * 0.97);
      if ((f.flags & TG_GUM) != 0u) {
        dir.y -= (0.64 + 0.24 * f.droop - 0.34 * t) * f.hang;
        dir = normalize(dir);
        side = tgTurn(normalize(cross(dir, up)), dir, tgEven() * 1.34);
      }
    }
    size = f.leaf_length * (1.0 + tgEven() * f.length_spread);
  }

  // The leaf itself, or what grows in its place.
  const uint number = s.first_leaf + i;
  leaf.halfWidth = f.half_width;
  leaf.isOrgan = false;
  if ((f.flags & TG_OWN_ORGANS) != 0u) {
    const uint leaves = tgStream;
    tgStream = f.organ_random + number * 0x6d2b79f5u;
    const bool gum = (f.flags & TG_GUM_BLOSSOM) != 0u;
    leaf.isOrgan = tgRandom() < f.organ_density * (gum ? (t > 0.58 ? 1.8 : 0.16) : 1.0);
    tgStream = leaves;
    if (leaf.isOrgan) {
      leaf.halfWidth = (f.flags & TG_CONES) != 0u ? 0.294 : 0.5;
      size *= f.organ_size;
      if (gum || (f.flags & TG_HANGING_ORGANS) != 0u) {
        dir = normalize(dir * (gum ? 0.84 : 0.31) + up * (gum ? 1.0 : -1.0));
        side = normalize(side - dir * dot(side, dir));
      }
    }
  }
  if (!leaf.isOrgan && f.youth > 0.0) {
    dir = normalize(dir - up * (f.youth * 1.38));
    size *= 1.0 + 1.18 * f.youth;
  }
  const bool twig = needles && !leaf.isOrgan;
  const vec3 cluster = vec3(s.cluster[0], s.cluster[1], s.cluster[2]);
  leaf.normal = twig ? normalize(cross(side, dir)) : normalize(normalize(leaf.base + dir * (size * 0.58) - cluster) + up * 0.65 + dir * 0.32);
  const float shade = (0.945 + tgEven() * (twig ? 0.074 : 0.22)) * tint;
  const float ratio = (twig ? 0.25 + tgRandom() * 0.23 : tgRandom() * 0.63 + 0.06) * f.variation;
  const vec3 green = vec3(f.leaf[0], f.leaf[1], f.leaf[2]), young = vec3(f.tip[0], f.tip[1], f.tip[2]);
  leaf.colour = (f.flags & TG_ORGANS) != 0u ? vec3(shade * (1.0 + (ratio - 0.3) * 0.45))
                                           : min(vec3(4.2), mix(green, young, ratio) / max(vec3(0.012), green * 0.7 + young * 0.3)) * shade;
  leaf.colour *= vec3(s.colour[0], s.colour[1], s.colour[2]) * TG_LIGHT(s, t);
  const float roll = tgRandom();
  leaf.curl = (roll * 2.0 - 1.0) * 0.12 + 0.085;
  leaf.tile = leaf.isOrgan ? 2u + number % 2u : number % f.tiles;
  if ((f.flags & TG_BLOOM) != 0u) {
    const bool flower = tgRandom() < f.bloom;
    leaf.tile = (flower ? 2u : 0u) + number % 2u;
    if (flower) leaf.halfWidth = 0.52;
  }
  if ((f.flags & TG_OUTER_BLOOM) != 0u) {
    const float light = s.colour[0];
    const bool magnolia = (f.flags & TG_MAGNOLIA) != 0u;
    const bool flower = tgRandom() < (magnolia ? (light > 1.03 ? 0.23 : 0.035) : light > 1.02 ? 0.67 : 0.16);
    leaf.tile = (flower ? 2u : 0u) + number % 2u;
    if (flower) size *= magnolia ? 1.23 : 0.83;
  }
  if (twig) leaf.tile = min(uint(roll * float(f.tiles)), f.tiles - 1u);
  leaf.size = size;
  leaf.direction = dir;
  leaf.side = side;
  return leaf;
}

// A corner of a leaf: `x` from -1 to 1 across it, `y` from 0 to 1 along it.
vec3 tgCorner(TgFoliage f, TgPlacedLeaf leaf, float x, float y) {
  vec3 at = leaf.base + leaf.direction * (leaf.size * y) + leaf.side * (leaf.size * leaf.halfWidth * x);
  const float w = leaf.halfWidth, wide = abs(x);
  if ((f.flags & TG_NEEDLES) != 0u && !leaf.isOrgan) {
    const float lift = w * y * (wide * (0.32 + f.fold + f.cup * y) + f.twist * x);
    at += leaf.normal * (leaf.size * (lift - f.curl * y * y));
  } else {
    const float lift = leaf.isOrgan ? 0.0 : w * (f.fold * wide + f.cup * x * x * (0.5 + y) + f.twist * x * y) - f.curl * y * y;
    at += leaf.normal * (lift * leaf.size);
    at.y += leaf.size * (wide * w * (0.21 + 0.1 * y) - y * leaf.curl + sin(3.14159265 * y) * (0.087 + leaf.curl * 0.22));
  }
  return at;
}
// Where that corner lies in the picture.
vec2 tgPlaceInPicture(uint tile, float x, float y) {
  return vec2((float(tile & 1u) + 0.5 + x * 0.495) * 0.5, (float(tile >> 1u) + 0.005 + y * 0.99) * 0.5);
}

#endif
