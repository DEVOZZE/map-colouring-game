# Map Colouring Game

A C++17 map-colouring game for a Design and Analysis of Algorithms course.
Review 1 covers graph-based backtracking and branch & bound.

Regions are graph nodes. Two regions are neighbours if they share a side;
touching only at a corner does not count.

- **Puzzle mode:** use 4 colours so that no neighbours match. Some regions are pre-coloured.
- **Cheapest mode:** ignore the pre-coloured regions and find the valid colouring
  with the lowest total of colour price x region area. Prices are 2, 3, 4 and 6.

## Who does what

| Member | Part | Files |
|---|---|---|
| 1 | Graph and testing | `src/map.cpp`, `src/benchmark.cpp`, `maps/` |
| 2 | Backtracking | `src/backtracking.cpp` |
| 3 | Branch & bound | `src/branch_bound.cpp` |
| 4 | Game window | `src/gui.cpp` |

`src/common.h` is shared by everyone and should not be changed.
The parts are being built separately, so files appear here as they are finished.

## Map file format

```
width height regions
<height lines of region numbers separated by spaces>
<number of pre-coloured regions>
<one "region colour" pair per line>
```

Regions are numbered from 0 and colours are 0 to 3. See `maps/small.txt`.
