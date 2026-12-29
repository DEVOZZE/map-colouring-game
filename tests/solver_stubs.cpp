// Temporary stand-ins so the benchmark compiles before Members 2 and 3 finish.
// They solve nothing. Leave this file out once the real solvers exist.
#include "../src/common.h"

Result solveBacktracking(const Map&) { return Result(); }
Result solveCheapest(const Map&, bool) { return Result(); }
