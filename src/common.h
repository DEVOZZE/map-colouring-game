#pragma once
#include <string>
#include <vector>
const int COLOURS = 4;
const int PRICE[COLOURS] = {2, 3, 4, 6};
struct Map {
    int width, height, regions;
    std::vector<std::vector<int>> cell;  // region number at [row][col]
    std::vector<std::vector<int>> adj;   // neighbours of each region
    std::vector<int> area;               // cells in each region
    std::vector<int> fixed;              // given colour 0-3, or -1
};
struct Step { int region, colour; };     // colour -1 means undo
struct Result {
    bool solved = false;
    std::vector<int> colour;
    long long nodes = 0;                 // colour assignments tried
    int cost = 0;
    std::vector<Step> steps;             // for animation
};
Map loadMap(const std::string& file);                              // Member 1
bool isValid(const Map& m, const std::vector<int>& colour);         // Member 1
Result solveBacktracking(const Map& m);                            // Member 2
Result solveCheapest(const Map& m, bool useBound);                 // Member 3
