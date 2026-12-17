#include <stdexcept>

#include "plants/kinds.hpp"

namespace treegen {

Plant growPatch(const Recipe& recipe) {
  const std::string_view kind = plantKind(recipe.species);
  if (kind == "fern") return growFern(recipe);
  throw std::logic_error("Not ported yet");
}

}  // namespace treegen
