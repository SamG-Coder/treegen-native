// What can be drawn with the brush. Each function draws the whole plant. The species decides which one it is, by
// its form first, then by its collection, then by its kind: see `byForm`, `special` and `generators` in
// nature/geometry.js.
#pragma once
#include "nature/brush.hpp"

namespace treegen {

using Form = void (*)(Brush&);

// Every file of forms offers one of these: the function that draws a species, or null if it is none of its own.
Form aridForm(const Row& nature);         // arid.cpp: kinds cactus and succulent
Form canopyForm(const Row& nature);       // canopy.cpp: kinds bamboo, tropical and climber
Form forestFloorForm(const Row& nature);  // forest_floor.cpp: kinds fungus, moss and debris
Form gardenForm(const Row& nature);       // garden.cpp: kinds herb, ornamental, scrub, plantation and landscaping
Form waterForm(const Row& nature);        // water.cpp: kinds marine, aquatic and carnivorous
Form marshForm(const Row& nature);        // marsh.cpp: collection marshes
Form tidelineForm(const Row& nature);     // tideline.cpp: collection tideline
Form edibleForm(const Row& nature);       // edible.cpp: collections berries and kitchen

}  // namespace treegen
