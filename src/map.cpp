#include "common.h"
#include <algorithm>
#include <fstream>
#include <queue>
#include <stdexcept>
#include <utility>

// Adds b to a's neighbour list, unless it is already there.
static void addNeighbour(Map& m, int a, int b) {
    std::vector<int>& list = m.adj[a];
    if (std::find(list.begin(), list.end(), b) == list.end()) list.push_back(b);
}

// Fills m.adj using m.cell. Regions sharing a side are neighbours.
// Looking only right and down still visits every shared side once.
static void buildNeighbours(Map& m) {
    m.adj.assign(m.regions, {});  // one empty list per region
    for (int row = 0; row < m.height; row++) {
        for (int col = 0; col < m.width; col++) {
            int here = m.cell[row][col];
            if (col + 1 < m.width && m.cell[row][col + 1] != here) {
                addNeighbour(m, here, m.cell[row][col + 1]);
                addNeighbour(m, m.cell[row][col + 1], here);
            }
            if (row + 1 < m.height && m.cell[row + 1][col] != here) {
                addNeighbour(m, here, m.cell[row + 1][col]);
                addNeighbour(m, m.cell[row + 1][col], here);
            }
        }
    }
}

// BFS from one cell, moving only to touching cells of the same region.
// Marks the cells it reaches in "seen" and returns how many there were.
static int countConnectedCells(const Map& m, int startRow, int startCol,
                               std::vector<std::vector<bool>>& seen) {
    const int rowMove[] = {-1, 1, 0, 0};
    const int colMove[] = {0, 0, -1, 1};
    int region = m.cell[startRow][startCol];
    int reached = 0;

    std::queue<std::pair<int, int>> waiting;
    waiting.push({startRow, startCol});
    seen[startRow][startCol] = true;  // mark when added, so no cell is added twice
    while (!waiting.empty()) {
        std::pair<int, int> current = waiting.front();
        waiting.pop();
        reached++;
        for (int i = 0; i < 4; i++) {
            int row = current.first + rowMove[i];
            int col = current.second + colMove[i];
            if (row < 0 || row >= m.height || col < 0 || col >= m.width) continue;
            if (seen[row][col] || m.cell[row][col] != region) continue;
            seen[row][col] = true;
            waiting.push({row, col});
        }
    }
    return reached;
}

// Every region must exist and be a single connected piece.
static void checkRegions(const Map& m) {
    for (int region = 0; region < m.regions; region++)
        if (m.area[region] == 0)
            throw std::runtime_error("region " + std::to_string(region) + " has no cells");

    std::vector<std::vector<bool>> seen(m.height, std::vector<bool>(m.width, false));
    for (int row = 0; row < m.height; row++) {
        for (int col = 0; col < m.width; col++) {
            if (seen[row][col]) continue;
            // The first BFS in a region must reach all of its cells.
            int region = m.cell[row][col];
            if (countConnectedCells(m, row, col, seen) != m.area[region])
                throw std::runtime_error("region " + std::to_string(region) +
                                         " is in separate pieces");
        }
    }
}

Map loadMap(const std::string& file) {
    std::ifstream in(file);
    if (!in) throw std::runtime_error("cannot open " + file);

    Map m;
    if (!(in >> m.width >> m.height >> m.regions) ||
        m.width <= 0 || m.height <= 0 || m.regions <= 0)
        throw std::runtime_error("bad first line in " + file);

    m.cell.assign(m.height, std::vector<int>(m.width));
    m.area.assign(m.regions, 0);
    for (int row = 0; row < m.height; row++) {
        for (int col = 0; col < m.width; col++) {
            int region;
            if (!(in >> region) || region < 0 || region >= m.regions)
                throw std::runtime_error("bad region number in " + file);
            m.cell[row][col] = region;
            m.area[region]++;  // one more cell belongs to this region
        }
    }

    m.fixed.assign(m.regions, -1);  // -1 means not pre-coloured
    int count;
    if (!(in >> count) || count < 0)
        throw std::runtime_error("bad pre-coloured count in " + file);
    for (int i = 0; i < count; i++) {
        int region, colour;
        if (!(in >> region >> colour) || region < 0 || region >= m.regions ||
            colour < 0 || colour >= COLOURS)
            throw std::runtime_error("bad pre-coloured region in " + file);
        m.fixed[region] = colour;
    }

    checkRegions(m);
    buildNeighbours(m);
    return m;
}

// True if every region has a colour from 0 to 3 and no neighbours match.
// It does not look at m.fixed, because cheapest mode ignores it.
bool isValid(const Map& m, const std::vector<int>& colour) {
    if ((int)colour.size() != m.regions) return false;
    for (int region = 0; region < m.regions; region++) {
        if (colour[region] < 0 || colour[region] >= COLOURS) return false;
        for (int neighbour : m.adj[region])
            if (colour[region] == colour[neighbour]) return false;
    }
    return true;
}
