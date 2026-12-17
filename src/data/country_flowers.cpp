// From `countryFlowers` in plants/countries/index.js. Written by tools/tables.mjs.
#include "table.hpp"

namespace treegen::tables {

static const char* const rows[] = {
    "Western Trillium\tvalue=1",
    "Twinflower\tvalue=1",
    "Showy Fleabane\tvalue=1",
    "New England Aster\tvalue=1",
    "Lanceleaf Coreopsis\tvalue=1",
    "Prairie Smoke\tvalue=1",
    "Desert Marigold\tvalue=1",
    "Boreal Bunchberry\tvalue=1",
    "Canada Mayflower\tvalue=1",
    "Prairie Crocus\tvalue=1",
    "Tree Dahlia\tvalue=1",
    "Mexican Sunflower\tvalue=1",
    "Pink Everlasting\tvalue=1",
    "Swan River Daisy\tvalue=1",
    "Japanese Gentian\tvalue=1",
    "Japanese Primrose\tvalue=1",
    "Chinese Meadow Rue\tvalue=1",
    "Chinese Pink\tvalue=1",
    "Scarlet Sage\tvalue=1",
    "Cape Daisy\tvalue=1",
    "Blue Felicia\tvalue=1",
    "Ramsons\tvalue=1",
    "Primrose\tvalue=1",
    "Meadow Buttercup\tvalue=1",
    "White Petunia\tvalue=1",
    "Violet Petunia\tvalue=1",
    "Red Petunia\tvalue=1",
    "Purpletop Vervain\tvalue=1",
    "Pink Wood Sorrel\tvalue=1",
    "White Rain Lily\tvalue=1",
    "Madagascar Periwinkle\tvalue=1",
    "Gentiana sedifolia\tvalue=1",
    "Werneria nubigena\tvalue=1",
    "Gentianella hirculus\tvalue=1",
};

const Row& country_flowers(std::string_view name) {
  static const Table table(rows);
  return table[name];
}

}  // namespace treegen::tables
