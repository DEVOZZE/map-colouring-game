// Member 2: puzzle mode solved by backtracking.
#include "common.h"

// Can this region take colour c without matching a neighbour?
// Uncoloured neighbours hold -1, which never equals a colour 0-3.
static bool canUse(const Map& m, const std::vector<int>& colour, int region, int c) {
    for (int n : m.adj[region]) {
        if (colour[n] == c) return false;
    }
    return true;
}

// Choose the uncoloured region with the fewest allowed colours.
// Ties go to the region with the most neighbours.
// Returns -1 when every region is coloured.
static int pickRegion(const Map& m, const std::vector<int>& colour) {
    int best = -1;
    int bestOptions = COLOURS + 1;
    for (int r = 0; r < m.regions; r++) {
        if (colour[r] != -1) continue;

        int options = 0;
        for (int c = 0; c < COLOURS; c++) {
            if (canUse(m, colour, r, c)) options++;
        }

        bool fewer = options < bestOptions;
        bool tieButBusier = options == bestOptions && m.adj[r].size() > m.adj[best].size();
        if (fewer || tieButBusier) {
            best = r;
            bestOptions = options;
        }
    }
    return best;
}

// Colour one region, then let recursion colour the rest.
// Returns false if no choice works, leaving colours as they were on entry.
static bool solve(const Map& m, Result& res) {
    int region = pickRegion(m, res.colour);
    if (region == -1) return true;               // everything is coloured

    for (int c = 0; c < COLOURS; c++) {
        if (!canUse(m, res.colour, region, c)) continue;

        res.colour[region] = c;                  // choose
        res.nodes++;
        res.steps.push_back({region, c});

        if (solve(m, res)) return true;          // explore

        res.colour[region] = -1;                 // undo
        res.steps.push_back({region, -1});
    }
    return false;                                // dead end: caller must change
}

Result solveBacktracking(const Map& m) {
    Result res;
    res.colour = m.fixed;                        // start from the given colours

    // If two given colours already clash, no solution can exist.
    for (int r = 0; r < m.regions; r++) {
        if (m.fixed[r] != -1 && !canUse(m, res.colour, r, m.fixed[r])) return res;
    }

    res.solved = solve(m, res);
    if (res.solved) {
        for (int r = 0; r < m.regions; r++) {
            res.cost += PRICE[res.colour[r]] * m.area[r];
        }
    }
    return res;
}
