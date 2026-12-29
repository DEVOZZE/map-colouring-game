// Run from the project folder, so that maps/ can be found.
#include "../src/common.h"
#include <algorithm>
#include <cstdio>
#include <exception>
#include <fstream>
#include <iostream>

static int failures = 0;

static void check(bool ok, const std::string& name) {
    std::cout << (ok ? "PASS  " : "FAIL  ") << name << "\n";
    if (!ok) failures++;
}

// The order of neighbours does not matter, so sort before comparing.
static std::vector<std::vector<int>> sorted(std::vector<std::vector<int>> adj) {
    for (auto& list : adj) std::sort(list.begin(), list.end());
    return adj;
}

// Loads a map from text by writing it to a temporary file first.
static Map loadText(const std::string& text) {
    const char* temp = "test_map.tmp";
    std::ofstream(temp) << text;
    try {
        Map m = loadMap(temp);
        std::remove(temp);
        return m;
    } catch (...) {
        std::remove(temp);
        throw;
    }
}

static bool isRejected(const std::string& text) {
    try {
        loadText(text);
    } catch (const std::exception&) {
        return true;
    }
    return false;
}

int main() {
    try {
        Map m = loadMap("maps/small.txt");
        check(m.area == std::vector<int>{8, 8, 7, 7, 8, 10}, "areas");
        check(m.fixed == std::vector<int>{0, -1, -1, -1, -1, 2}, "pre-coloured regions");
        std::vector<std::vector<int>> expected = {
            {1, 3, 4}, {0, 2, 3, 5}, {1, 5}, {0, 1, 4, 5}, {0, 3}, {1, 2, 3}};
        check(sorted(m.adj) == expected, "neighbours, with no duplicates");

        // 0 and 3 touch only at a corner, and so do 1 and 2.
        Map corner = loadText("2 2 4\n0 1\n2 3\n0\n");
        expected = {{1, 2}, {0, 3}, {0, 3}, {1, 2}};
        check(sorted(corner.adj) == expected, "corners do not count");

        check(isValid(m, {0, 1, 0, 3, 1, 2}), "isValid accepts a correct colouring");
        check(!isValid(m, {0, 0, 1, 3, 1, 2}), "isValid rejects matching neighbours");
        check(!isValid(m, {0, 1, 0, 3, 1, -1}), "isValid rejects an uncoloured region");
        check(!isValid(m, {0, 1, 0, 3, 1, 4}), "isValid rejects an unknown colour");
        check(!isValid(m, {0, 1, 0}), "isValid rejects a list that is too short");

        check(isRejected("3 1 2\n0 1 0\n0\n"), "region in two pieces is rejected");
        check(isRejected("2 2 2\n0 1\n1 0\n0\n"), "region joined only at a corner is rejected");
        check(isRejected("2 1 3\n0 1\n0\n"), "region with no cells is rejected");
        check(isRejected("2 1 2\n0 5\n0\n"), "unknown region number is rejected");
        check(isRejected("2 2 2\n0 1\n"), "file that ends early is rejected");
        check(isRejected("2 1 2\n0 1\n1\n0 4\n"), "unknown pre-coloured value is rejected");

        check(loadMap("maps/medium.txt").regions == 12, "medium map loads");
        check(loadMap("maps/large.txt").regions == 20, "large map loads");
    } catch (const std::exception& e) {
        std::cout << "ERROR " << e.what() << "\n";
        return 1;
    }
    std::cout << (failures ? "Some tests failed\n" : "All tests passed\n");
    return failures ? 1 : 0;
}
