# Porting TreeGen

TreeGen exists twice: in JavaScript at `D:/TreeGen/src` (never change it) and here in C++ 23. Ported code grows the
same plant: every corner and every texel. `src/rocks/rocks.cpp` and `src/plants/surfaces.cpp` show how it looks
when it is done, next to `rocks/*.js` and `plants/surfaces.js`.

## How to check

```
cmake -S native/treegen -B native/build-treegen -G "Visual Studio 18 2026"
cmake --build native/build-treegen --config Release -- -v:m -nologo
native/build-treegen/Release/test_treegen.exe D:/RPG/native/cache/golden daisy "Common Poppy"
```

The folder holds what the JavaScript version grows, seen from close by with pictures of 256 texels. More of it comes
from `node native/treegen/tools/golden.mjs "Some Species"`, run in `D:/RPG` (only there are the JavaScript modules
installed). Names in lower case are the plants of the game. A plant is done when the test says `ok`.

## What to watch for

- **Random numbers.** Their order decides the whole plant. C++ does not say in which order the arguments of a call are
  worked out, so draw each number into a variable of its own, in the order in which JavaScript does: left to right,
  also within object literals, default values and `||`.
- **three.js changes its objects in place.** `a.add(b)`, `multiplyScalar`, `lerp`, `normalize`, `sub` and
  `convertLinearToSRGB` change `a`, and everybody else who holds `a` sees it. Only `clone()` makes a copy. `V3` and
  `Colour` are values here, so look for code that relies on the change, such as a point that is scaled and used again.
- **Float32Array.** Numbers that were stored in one and are read again have lost digits. Keep those in `float`.
  Everything else is `double`.
- **Bytes.** Pictures are `Uint8ClampedArray`: write with `toByte`, and read back what was really stored.
- `x % y` keeps the sign of x: `std::fmod`. `Math.round` is `rounded`. `x ** n` of a negative x needs a whole n.
  `a ?? b` falls back on null and undefined only, `a || b` also on zero.
- `Math.max(...[])` and reading beyond the end of an array give values in JavaScript, not crashes.
- Tables of data are never typed by hand: `tools/tables.mjs` turns them into `src/data/*.cpp`, read as `Row`
  (`src/table.hpp`). Run it in `D:/RPG` and copy the file if you work elsewhere.

## Style

Clean, short and fast, as if it had been written in C++ from the start. Not a transcript: closures become functions or
small classes, options objects become structs with defaults, strings that pick one of many cases may stay strings.
Two spaces, lines up to 120 letters, `snake_case` for variables and members, `camelCase` for functions, `PascalCase` for
types, `_` behind private members. Comments say why, in plain words, and keep what the JavaScript comments explain. No
warnings at /W4. Nothing that is not used. Every file starts with what it holds and where it was ported from.
