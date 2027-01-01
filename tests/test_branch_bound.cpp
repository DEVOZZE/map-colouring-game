#include "../src/common.h"
#include <cassert>
#include <iostream>

int main() {
    // Conflicting clues must be ignored.
    Map m{10,1,3, {{0,0,0,0,0,1,1,1,2,2}},
          {{1},{0,2},{1}}, {5,3,2}, {3,3,-1}};
    Result plain = solveCheapest(m, false);
    Result bounded = solveCheapest(m, true);
    assert(plain.solved && bounded.solved);
    assert(plain.cost == 23 && bounded.cost == plain.cost);
    assert(plain.colour == std::vector<int>({0,1,0}));
    assert(bounded.colour == plain.colour);
    assert(plain.nodes == 52 && bounded.nodes < plain.nodes);
    std::cout << "Cost " << bounded.cost << ", assignments "
              << plain.nodes << " vs " << bounded.nodes << '\n';

    // The first valid solution costs 14. Saving red for region 1 costs 11.
    Map pair{5,1,2, {{0,1,1,1,1}}, {{1},{0}}, {1,4}, {-1,-1}};
    for (bool bound : {false, true}) {
        Result result = solveCheapest(pair, bound);
        assert(result.solved && result.cost == 11);
        assert(result.colour == std::vector<int>({1,0}));
    }
}
