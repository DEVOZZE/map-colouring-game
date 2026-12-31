// Tests for Member 2. Maps are built by hand, so no other member's file is needed.
#include "../src/common.h"
#include <iostream>
#include <random>
#include <utility>

static int failures = 0;

static void check(const std::string& name, bool ok) {
    std::cout << (ok ? "PASS  " : "FAIL  ") << name << "\n";
    if (!ok) failures++;
}

// Build a graph directly. Every region has area 1.
static Map makeGraph(int regions, const std::vector<std::pair<int, int>>& edges) {
    Map m;
    m.width = regions;
    m.height = 1;
    m.regions = regions;
    m.cell.assign(1, std::vector<int>(regions));
    for (int r = 0; r < regions; r++) m.cell[0][r] = r;
    m.adj.assign(regions, {});
    for (auto e : edges) {
        m.adj[e.first].push_back(e.second);
        m.adj[e.second].push_back(e.first);
    }
    m.area.assign(regions, 1);
    m.fixed.assign(regions, -1);
    return m;
}

// Independent check: complete, no clashes, given colours unchanged.
static bool correct(const Map& m, const std::vector<int>& colour) {
    for (int r = 0; r < m.regions; r++) {
        if (colour[r] < 0 || colour[r] >= COLOURS) return false;
        if (m.fixed[r] != -1 && colour[r] != m.fixed[r]) return false;
        for (int n : m.adj[r]) if (colour[n] == colour[r]) return false;
    }
    return true;
}

// Replay the steps as the animation will. They must end at the final
// colours, never touch a given region, and agree with the node count.
static bool stepsMatch(const Map& m, const Result& res) {
    std::vector<int> colour = m.fixed;
    long long placed = 0;
    for (const Step& s : res.steps) {
        if (m.fixed[s.region] != -1) return false;
        if (s.colour != -1) placed++;
        colour[s.region] = s.colour;
    }
    return colour == res.colour && placed == res.nodes;
}

// Slow but simple: try every complete colouring.
static bool bruteForce(const Map& m) {
    long long total = 1;
    for (int r = 0; r < m.regions; r++) total *= COLOURS;
    for (long long code = 0; code < total; code++) {
        std::vector<int> colour(m.regions);
        long long x = code;
        for (int r = 0; r < m.regions; r++) { colour[r] = x % COLOURS; x /= COLOURS; }
        if (correct(m, colour)) return true;
    }
    return false;
}

int main() {
    {   // 0 1
        // 2 3
        Map m = makeGraph(4, {{0, 1}, {0, 2}, {1, 3}, {2, 3}});
        m.fixed[0] = 3;
        m.area = {5, 1, 1, 1};
        Result r = solveBacktracking(m);
        check("small map is solved and keeps the given colour", r.solved && correct(m, r.colour));
        check("steps replay to the answer", stepsMatch(m, r));
        int cost = 0;
        for (int i = 0; i < 4; i++) cost += PRICE[r.colour[i]] * m.area[i];
        check("cost is price x area", r.cost == cost);
    }
    {
        Map m = makeGraph(2, {{0, 1}});
        m.fixed = {1, 1};
        Result r = solveBacktracking(m);
        check("clashing given colours: unsolved, 0 nodes", !r.solved && r.nodes == 0);
    }
    {
        Map m = makeGraph(2, {{0, 1}});
        m.fixed = {1, 2};
        Result r = solveBacktracking(m);
        check("fully pre-coloured map: solved, 0 nodes", r.solved && r.nodes == 0);
    }
    {
        Map m = makeGraph(5, {{0, 1}, {0, 2}, {0, 3}, {0, 4}});
        m.fixed = {-1, 0, 1, 2, 3};
        Result r = solveBacktracking(m);
        check("region touching all 4 colours: unsolved", !r.solved && r.nodes == 0);
    }
    {   // Five regions all touching each other need 5 colours. This cannot be
        // drawn as a real map, but it forces a full search:
        // 4 + 4*3 + 4*3*2 + 4*3*2*1 = 64 nodes.
        std::vector<std::pair<int, int>> e;
        for (int a = 0; a < 5; a++) for (int b = a + 1; b < 5; b++) e.push_back({a, b});
        Map m = makeGraph(5, e);
        Result r = solveBacktracking(m);
        check("impossible graph: full search of 64 nodes", !r.solved && r.nodes == 64);
        check("every choice was undone", r.colour == m.fixed && stepsMatch(m, r)
                                         && r.steps.size() == 128);
    }
    {
        std::mt19937 rng(7);
        int solved = 0, unsolved = 0;
        bool ok = true;
        for (int t = 0; t < 300; t++) {
            int n = 3 + rng() % 5;
            std::vector<std::pair<int, int>> e;
            for (int a = 0; a < n; a++)
                for (int b = a + 1; b < n; b++)
                    if (rng() % 100 < 65) e.push_back({a, b});
            Map m = makeGraph(n, e);
            for (int r = 0; r < n; r++) if (rng() % 4 == 0) m.fixed[r] = rng() % COLOURS;
            Result r = solveBacktracking(m);
            (r.solved ? solved : unsolved)++;
            if (r.solved != bruteForce(m) || !stepsMatch(m, r)) ok = false;
            if (r.solved && !correct(m, r.colour)) ok = false;
        }
        std::cout << "      (" << solved << " solvable, " << unsolved << " impossible)\n";
        check("300 random graphs agree with brute force", ok && solved > 0 && unsolved > 0);
    }
    std::cout << (failures ? "SOME TESTS FAILED\n" : "ALL TESTS PASSED\n");
    return failures ? 1 : 0;
}
