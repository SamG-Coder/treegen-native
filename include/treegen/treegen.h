/* treegen - grows trees, shrubs, flowers, ferns, crops, grasses, fungi, water plants and rocks from recipes.
 *
 * This header is the whole interface. It is plain C, so every language that can call a C library can
 * use it. The rules are the same everywhere:
 *
 *   - Functions return TG_OK or an error. tg_last_error() says in words what went wrong, for the
 *     calling thread.
 *   - Structures start with `size`. Set it to sizeof the structure, or use the TG_INIT macro.
 *   - Nothing that is passed in is kept.
 *   - Text is UTF-8 and ends with a zero. Names of species are English: "Silver Birch", "Common Poppy".
 *   - Lengths are metres. y points up, and a plant stands on the ground at zero.
 *   - The same recipe always grows the same plant, on every computer.
 *   - Any number of threads may grow plants at the same time, each from a recipe of its own.
 *
 *   tg_recipe* recipe;
 *   tg_recipe_create("Silver Birch", &recipe);
 *   tg_recipe_set_number(recipe, "height", 13);
 *   tg_plant* plant;
 *   tg_grow(recipe, &plant);
 *   tg_part leaves = TG_INIT(tg_part);
 *   tg_plant_part(plant, 1, &leaves);
 */
#ifndef TREEGEN_H
#define TREEGEN_H

#include <stdint.h>

#if defined(_WIN32)
#if defined(TG_BUILD)
#define TG_API __declspec(dllexport)
#else
#define TG_API __declspec(dllimport)
#endif
#else
#define TG_API __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define TG_VERSION_MAJOR 0
#define TG_VERSION_MINOR 1
#define TG_VERSION ((TG_VERSION_MAJOR << 16) | TG_VERSION_MINOR)

/* Sets a structure to zero and fills in its size: tg_part part = TG_INIT(tg_part); */
#ifdef __cplusplus
#define TG_INIT(type) type{sizeof(type)}
#else
#define TG_INIT(type) {sizeof(type)}
#endif

typedef enum tg_result {
  TG_OK = 0,
  TG_ERROR_ARGUMENT = 1,  /* something passed in makes no sense */
  TG_ERROR_NOT_FOUND = 2, /* no such species, setting or part */
  TG_ERROR_MEMORY = 3,
  TG_ERROR_INTERNAL = 4
} tg_result;

/* What went wrong last on this thread. Never NULL. */
TG_API const char* tg_last_error(void);

/* The version of the library that was loaded, to compare with TG_VERSION. */
TG_API uint32_t tg_version(void);

/* How many threads a single plant may use. Zero, the usual setting, stands for all cores. Programs that grow several
 * plants at the same time are better off with 1. It changes nothing but the time that plants take. */
TG_API void tg_set_threads_per_plant(uint32_t count);

/* --- Species ------------------------------------------------------------------------------------ */

/* More than 1,500 of them, numbered from zero. Both return NULL beyond the last one. */
TG_API uint32_t tg_species_count(void);
TG_API const char* tg_species_name(uint32_t number);
/* tree, shrub, flower, fern, crop, grass, nature (fungi, water plants, succulents, shells...) or rock */
TG_API const char* tg_species_kind(uint32_t number);

/* --- Recipes ------------------------------------------------------------------------------------ */

/* Everything that decides how one plant looks, starting from what is usual for its species. */
typedef struct tg_recipe tg_recipe;

TG_API tg_result tg_recipe_create(const char* species, tg_recipe** out);
TG_API tg_result tg_recipe_copy(const tg_recipe* recipe, tg_recipe** out);
TG_API void tg_recipe_destroy(tg_recipe* recipe);

/* Settings have the names that they have in TreeGen. Some that all plants know:
 *
 *   seed            another number, another plant of the same species
 *   height          metres
 *   detail          "balanced": leaves are cards. "closeup": the outer leaves are models
 *   resolution      texels along a side of the pictures, 128 to 4096. Trees also take 0: no pictures
 *
 * and some of trees: radius, spread, start, branches, forks, density, leafSize, droop, bend, leaf and tips
 * (colours such as "#4e752d"), autumn (0 to 1), and habit: "natural", "sapling", "old", "windswept", "winter",
 * "dead", "charred", "lightning", "storm", "snow", "moss", "pollarded", "pruned" or "uprooted".
 *
 * Numbers are held within sensible limits. */
TG_API tg_result tg_recipe_set_number(tg_recipe* recipe, const char* setting, double value);
TG_API tg_result tg_recipe_set_text(tg_recipe* recipe, const char* setting, const char* value);
/* TG_ERROR_NOT_FOUND if there is no such setting, or if it is left to the species. */
TG_API tg_result tg_recipe_get_number(const tg_recipe* recipe, const char* setting, double* value);
/* The text lives until the recipe is changed or destroyed. */
TG_API tg_result tg_recipe_get_text(const tg_recipe* recipe, const char* setting, const char** value);

/* --- Plants ------------------------------------------------------------------------------------- */

typedef struct tg_plant tg_plant;

/* Takes from a few milliseconds for a small plant to a few tenths of a second for a large tree from close by. */
TG_API tg_result tg_grow(const tg_recipe* recipe, tg_plant** out);
TG_API void tg_plant_destroy(tg_plant* plant);

typedef struct tg_image {
  const uint8_t* texels;   /* red, green, blue, alpha, row by row */
  uint32_t width, height;  /* both the same, a power of two. Zero: there is no picture */
  uint32_t levels;         /* smaller copies that follow right after the texels, each half as wide as the one
                              before. Pictures of leaves have all of them, made so that thin needles and stalks
                              do not vanish from afar. Others have none: average them as usual */
} tg_image;

typedef struct tg_part {
  uint32_t size;
  uint32_t is_leaf;            /* thin enough for light to shine through */
  uint32_t vertex_count, index_count;
  const float* positions;      /* three for each vertex */
  const float* normals;        /* three */
  const float* colours;        /* three. Linear, to multiply with the picture. May be above 1 */
  const float* uvs;            /* two. v grows with the rows of the picture. Bark repeats */
  const uint32_t* indices;     /* three for each triangle. Vertices that no triangle uses are cards of leaves
                                  that were replaced by models */
  tg_image colour;             /* sRGB. Alpha cuts out leaves, at a half */
  tg_image normal;             /* along u, along v, and out of the surface */
  tg_image orm;                /* occlusion, roughness, metal, and height in alpha */
  uint32_t solid_from;         /* indices from here on are of leaves that are modelled from close by, not cards. Both are
                                  cut out by the picture's alpha. index_count if there are none */
} tg_part;

/* Wood or stone comes first, then leaves. Plants without wood have leaves only, bare trees wood only. */
TG_API uint32_t tg_plant_part_count(const tg_plant* plant);
/* The arrays live until the plant is destroyed. */
TG_API tg_result tg_plant_part(const tg_plant* plant, uint32_t number, tg_part* part);

/* --- Skeletons ---------------------------------------------------------------------------------- */

/* For programs that make bark and leaves themselves, on a graphics card: where every limb of a tree runs, and how
 * leaves are strewn along its shoots. That takes a fraction of the time that its triangles take. All structures are
 * made of 32-bit numbers without gaps and can be copied into a buffer as they are.
 *
 * shaders/leaves.glsl places the leaves of a spray exactly as TreeGen does. It can, because TreeGen's random numbers
 * need not be drawn in a row: the n-th one after a state follows from state + n * 0x6d2b79f5. */

typedef struct tg_point {
  float x, y, z, radius;
} tg_point;

typedef struct tg_limb {
  uint32_t first_point, point_count;
  uint32_t level;             /* 0 trunk, 1 branch, 2 fork, 3 shoot, 4 root */
  float young;                /* how much of its end is young bark, 0 to 1 */
  float phase, loops;         /* where the picture of bark begins, and how often it goes around the limb */
  float open_foot, open_end;  /* how much light gets through the leaves to both ends */
  float length;               /* along the limb */
  float tile_height;          /* how much of the length one picture of bark covers */
} tg_limb;

/* What the bark of a tree needs besides its picture. */
typedef struct tg_bark {
  float young[3];             /* the colour of young bark, as a factor for the picture */
  float transition;           /* from this share of the tree's height on all bark is young. 1 and more: none is */
} tg_bark;

/* Leaves along a shoot. */
typedef struct tg_spray {
  uint32_t first_point, point_count; /* of the shoot */
  uint32_t leaf_count, first_leaf;   /* how many, and the number of the first: `tile` follows from it */
  uint32_t random;                   /* the state of the stream before the first leaf */
  float start;                       /* leaves stand from this share of the shoot on */
  float phase;                       /* angle of the first leaf */
  float length;                      /* of a needle shoot, else 0 */
  float cluster[3];                  /* leaves turn away from here */
  float open_foot;
  float colour[3];                   /* a factor */
  float open_end;
} tg_spray;

/* A leaf that stands on its own, such as on a palm. */
typedef struct tg_leaf {
  float base[3], length;
  float direction[3], half_width;
  float side[3];
  uint32_t tile;     /* the quarter of the picture: 0 lower left, 1 lower right, 2 and 3 above */
  float normal[3], pad0;
  float colour[3], pad1;
} tg_leaf;

enum {
  TG_FOLIAGE_ALTERNATE = 1,   /* leaves take turns to both sides */
  TG_FOLIAGE_NATIVE = 2,      /* a little disorder, as in nature */
  TG_FOLIAGE_BANK = 4,        /* needle shoots to both flanks */
  TG_FOLIAGE_NEEDLES = 8,     /* a conifer */
  TG_FOLIAGE_PINE = 16,
  TG_FOLIAGE_GUM = 32,        /* leaves hang */
  TG_FOLIAGE_ORGANS = 64,     /* the colours of the picture are used as they are */
  TG_FOLIAGE_BLOOM = 128,     /* some of the leaves are flowers */
  TG_FOLIAGE_OUTER_BLOOM = 256, /* flowers sit on the outer shoots */
  TG_FOLIAGE_MAGNOLIA = 512,
  TG_FOLIAGE_OWN_ORGANS = 1024, /* flowers, cones or fruit take the place of some leaves */
  TG_FOLIAGE_CONES = 2048,
  TG_FOLIAGE_GUM_BLOSSOM = 4096, /* they gather at the ends of shoots and face up */
  TG_FOLIAGE_HANGING_ORGANS = 8192
};

/* What all sprays of a tree have in common. */
typedef struct tg_foliage {
  uint32_t flags;
  uint32_t group;             /* leaves at one node */
  uint32_t draws;             /* random numbers that a leaf takes */
  uint32_t tiles;             /* quarters of the picture that hold leaves */
  float forward, droop;       /* how far leaves lean along the shoot, and down */
  float length, half_width;   /* the latter as a share of the length */
  float length_spread, variation;
  float fold, cup, curl, twist;
  float hang, bloom;
  float leaf[3], reach;       /* linear colour, and how far a leaf gets away from its shoot */
  float tip[3], height;
  uint32_t organ_random;      /* the state of a second stream, which gives one number to each leaf of the tree */
  float organ_density, organ_size;
  float youth;                /* young leaves hang and are larger */
  float box_min[3], pad0;
  float box_max[3], pad1;
} tg_foliage;

typedef struct tg_skeleton tg_skeleton;

typedef struct tg_skeleton_data {
  uint32_t size;
  uint32_t point_count, limb_count, spray_count, leaf_count;
  const tg_point* points;
  const tg_limb* limbs;
  const tg_spray* sprays;
  const tg_leaf* leaves;
  tg_foliage foliage;
  tg_bark bark;
} tg_skeleton_data;

TG_API tg_result tg_skeleton_create(tg_skeleton** out);
TG_API void tg_skeleton_destroy(tg_skeleton* skeleton);
/* Grows a tree or shrub. The same skeleton can be used for one tree after the other, so that no memory has to be asked
 * for. What `data` points to lives until then. */
TG_API tg_result tg_skeleton_grow(tg_skeleton* skeleton, const tg_recipe* recipe, tg_skeleton_data* data);
/* Only the pictures of a tree or shrub, as a plant with two parts without vertices: bark, then leaves. Trees of one
 * species can share them. */
TG_API tg_result tg_paint_tree(const tg_recipe* recipe, tg_plant** out);

/* --- Ground ------------------------------------------------------------------------------------- */

enum { TG_TURF_LIGHT = 0, TG_TURF_BALANCED = 1, TG_TURF_FINE = 2 };

/* A square piece of land that can be laid side by side: its soil, and the turf on it. */
typedef struct tg_ground {
  uint32_t size;
  uint32_t quality;           /* how many blades there are and how round: TG_TURF_... */
  double seed;
  double metres;              /* along a side */
  double density;             /* tufts per square metre */
  double height, width, bend; /* of the blades */
  double patchiness, dryness, variation; /* 0 to 1 */
  char soil[16];              /* "loam", "sand", "clay", "gravel", "litter" or "mud" */
  char green[8], tips[8];     /* colours such as "#4e752d" */
} tg_ground;

/* What is usual for a "meadow", "lawn", "pasture", "tussock", "prairie", "sedge", "woodland", "alpine" or "dirt". */
TG_API tg_result tg_ground_preset(const char* name, tg_ground* ground);
/* Turf as a plant with one part and no pictures. A round piece gets thinner toward its rim, so that pieces can
 * overlap without straight edges. */
TG_API tg_result tg_grow_turf(const tg_ground* ground, uint32_t is_round, tg_plant** out);
/* Soil as a plant with one part that has pictures but no vertices. `texels` is a power of two. */
TG_API tg_result tg_paint_soil(const tg_ground* ground, uint32_t texels, tg_plant** out);

#ifdef __cplusplus
}
#endif

#endif
