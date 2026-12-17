// What the pictures of all small plants have in common. Ported from plants/paint.js.
#pragma once
#include "pictures.hpp"

namespace treegen {

// Lets colours run one texel over the rim of what was drawn, within each quarter, so that filtering does not darken
// the edges. With `fine_stems`, small pictures also show that rim, or else thin stalks would fall to pieces.
void padCutouts(Canvas& canvas, bool fine_stems);

}  // namespace treegen
