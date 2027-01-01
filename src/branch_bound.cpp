#include "common.h"

namespace {
bool allowed(const Map& m, const std::vector<int>& colour, int r, int c) {
    for (int neighbour : m.adj[r])
        if (colour[neighbour] == c) return false;
    return true;
}
}

Result solveCheapest(const Map& m, bool useBound) {
    Result best;
    // Ignore puzzle clues in cheapest mode.
    std::vector<int> colour(m.regions, -1);

    auto search = [&](auto& self, int r, int cost) -> void {
        if (r == m.regions) {
            if (!best.solved || cost < best.cost) {
                best.solved = true;
                best.cost = cost;
                best.colour = colour;
            }
            return;
        }

        if (useBound && best.solved) {
            // Further assignments can only remove choices. Each current
            // minimum is therefore at most that region's final cost.
            int bound = cost;
            for (int i = r; i < m.regions; ++i) {
                int c = 0; // Prices increase with colour ID.
                while (c < COLOURS && !allowed(m, colour, i, c)) ++c;
                if (c == COLOURS) return;
                bound += PRICE[c] * m.area[i];
            }
            if (bound >= best.cost) return;
        }

        for (int c = 0; c < COLOURS; ++c) {
            if (!allowed(m, colour, r, c)) continue;
            ++best.nodes;
            colour[r] = c;
            self(self, r + 1, cost + PRICE[c] * m.area[r]);
            colour[r] = -1;
        }
    };
    search(search, 0, 0);
    return best;
}
