/* treegen pbr - physically based materials for what TreeGen grows.
 *
 * TreeGen paints a colour, a normal map, and occlusion, roughness and height for each part of a plant. This module
 * turns them into materials that a physically based renderer can use as they are:
 *
 *   - colour without the shade that was painted into it, within the range that real surfaces reflect,
 *   - normals and roughness whose smaller levels keep the same amount of light: where bumps grow too small to be
 *     seen, the surface becomes rougher instead (Toksvig 2005), so that distant bark and sand do not sparkle,
 *   - leaves cut out by alpha that keep their coverage at every level,
 *   - for leaves, the colour and amount of light that shines through them,
 *   - for soils, the colour they take when wet and how much water they hold,
 *   - and tileable maps of the open sea: its normals, height, foam and the glow of thin crests.
 *
 * It is a module apart from the port of TreeGen: it reads only what treegen.h gives and changes nothing that
 * tg_grow makes. The rules of treegen.h hold here too.
 *
 *   tg_part part = TG_INIT(tg_part);
 *   tg_plant_part(plant, 1, &part);
 *   tg_pbr_options options = TG_INIT(tg_pbr_options);
 *   tg_pbr_material* leaves;
 *   tg_pbr_from_part(&part, &options, &leaves);
 *   ... leaves->base_colour.texels, leaves->normal.texels ...
 *   tg_pbr_destroy(leaves);
 */
#ifndef TREEGEN_PBR_H
#define TREEGEN_PBR_H

#include "treegen/treegen.h"

#if defined(_WIN32)
#if defined(TG_PBR_BUILD)
#define TG_PBR_API __declspec(dllexport)
#else
#define TG_PBR_API __declspec(dllimport)
#endif
#else
#define TG_PBR_API __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* What went wrong last on this thread in this module. Never NULL. */
TG_PBR_API const char* tg_pbr_last_error(void);

typedef enum tg_pbr_surface {
  TG_PBR_AUTO = 0,  /* leaves for parts that are leaves, bark for the others */
  TG_PBR_BARK = 1,
  TG_PBR_LEAF = 2,
  TG_PBR_STONE = 3,
  TG_PBR_SOIL = 4,
  TG_PBR_WATER = 5
} tg_pbr_surface;

typedef struct tg_pbr_options {
  uint32_t size;
  uint32_t surface;     /* TG_PBR_... */
  uint32_t resolution;  /* texels along a side of the result: a power of two no larger than painted. 0: as painted */
  float roughness;      /* times the painted roughness, within what the surface allows. 0 counts as 1 */
  float delight;        /* 0 to 1, how much of the shade painted into the colour to take out again. 0 counts as 1;
                           a negative value keeps the colour as painted */
} tg_pbr_options;

/* A picture with all its levels: red, green, blue, alpha, row by row, the widest level first and then each one half
 * as wide, down to one texel. */
typedef struct tg_pbr_map {
  const uint8_t* texels;
  uint32_t width, height; /* of the widest level */
  uint32_t levels;        /* all of them, the widest included */
} tg_pbr_map;

/* Each map means this, by surface:
 *
 *   base_colour  sRGB albedo. Alpha: coverage, cut at a half. Water: the colour of foam, alpha how much foam
 *   normal       linear. Red along u, green along v, blue out of the surface, each from -1 at 0 to 1 at 255
 *   mask         red: perceptual roughness, green: ambient occlusion, blue: metal, alpha: height
 *   scatter      leaves: sRGB colour of light that shines through, alpha how much of it does
 *                soils: sRGB colour when wet, alpha how much water the soil holds
 *                water: sRGB colour of light scattered under the surface, alpha how thin the crest is there
 *                bark and stone: all zero */
typedef struct tg_pbr_material {
  uint32_t size;
  uint32_t surface;     /* what it was made as, never TG_PBR_AUTO */
  tg_pbr_map base_colour;
  tg_pbr_map normal;
  tg_pbr_map mask;
  tg_pbr_map scatter;
  float specular;       /* reflectance straight on, linear: 0.04 for most surfaces, 0.02 for water */
  float ior;            /* index of refraction that gives it */
} tg_pbr_material;

/* A material from a part of a grown plant. The part stays as it was. */
TG_PBR_API tg_result tg_pbr_from_part(const tg_part* part, const tg_pbr_options* options, tg_pbr_material** out);

/* A soil as tg_paint_soil paints it, `texels` along a side, finished as a material. It tiles. */
TG_PBR_API tg_result tg_pbr_soil(const tg_ground* ground, uint32_t texels, const tg_pbr_options* options,
                                 tg_pbr_material** out);

typedef struct tg_pbr_water_desc {
  uint32_t size;
  uint32_t texels;      /* along a side, a power of two from 64 to 2048 */
  double metres;        /* along a side of the tile */
  double wind;          /* speed in metres a second, 1 to 30. Stronger wind makes longer, steeper waves */
  double direction;     /* of the wind, radians from +u towards +v */
  double choppiness;    /* 0 to 2: how far crests lean and how soon they break into foam */
  double seed;
} tg_pbr_water_desc;

/* What is usual for a moderate breeze over a 32 metre tile. */
TG_PBR_API tg_result tg_pbr_water_preset(tg_pbr_water_desc* desc);

/* A tile of the open sea from a spectrum of waves (Phillips 1957, as in Tessendorf 2001). It tiles. */
TG_PBR_API tg_result tg_pbr_water(const tg_pbr_water_desc* desc, tg_pbr_material** out);

TG_PBR_API void tg_pbr_destroy(tg_pbr_material* material);

#ifdef __cplusplus
}
#endif

#endif
