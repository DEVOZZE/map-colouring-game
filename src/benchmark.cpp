// Prints nodes and time for every solver on every map.
// Run from the project folder, so that maps/ can be found.
#include "common.h"
#include <chrono>
#include <exception>
#include <functional>
#include <iomanip>
#include <iostream>

struct Timing {
    Result result;
    double microseconds;  // average for one run
};

// One run can be too short to measure, so repeat for at least 50 ms and average.
static Timing timeSolver(const std::function<Result()>& solve) {
    using Clock = std::chrono::steady_clock;
    Timing t;
    int runs = 0;
    double total = 0;
    Clock::time_point start = Clock::now();
    do {
        t.result = solve();
        runs++;
        total = std::chrono::duration<double, std::micro>(Clock::now() - start).count();
    } while (total < 50000);
    t.microseconds = total / runs;
    return t;
}

static int costOf(const Map& m, const std::vector<int>& colour) {
    int cost = 0;
    for (int region = 0; region < m.regions; region++)
        cost += PRICE[colour[region]] * m.area[region];
    return cost;
}

static bool keepsFixed(const Map& m, const std::vector<int>& colour) {
    for (int region = 0; region < m.regions; region++)
        if (m.fixed[region] != -1 && colour[region] != m.fixed[region]) return false;
    return true;
}

// Checks the solver's answer instead of trusting it.
static std::string judge(const Map& m, const Result& r, bool puzzle) {
    if (!r.solved) return "NOT SOLVED";
    if (!isValid(m, r.colour)) return "INVALID";
    if (puzzle && !keepsFixed(m, r.colour)) return "CHANGED GIVEN";
    if (!puzzle && r.cost != costOf(m, r.colour)) return "WRONG COST";
    return "OK";
}

static void printRow(const std::string& name, const Timing& t, bool puzzle,
                     const std::string& status) {
    std::cout << "  " << std::left << std::setw(26) << name << std::right
              << std::setw(12) << t.result.nodes << std::setw(14) << std::fixed
              << std::setprecision(2) << t.microseconds << std::setw(8);
    if (puzzle || !t.result.solved) std::cout << "-";
    else std::cout << t.result.cost;
    std::cout << "  " << status << "\n";
}

int main() {
    bool allOk = true;
    try {
        for (const char* file : {"maps/small.txt", "maps/medium.txt", "maps/large.txt"}) {
            Map m = loadMap(file);
            std::cout << file << " (" << m.regions << " regions)\n"
                      << "  " << std::left << std::setw(26) << "solver" << std::right
                      << std::setw(12) << "nodes" << std::setw(14) << "time (us)"
                      << std::setw(8) << "cost" << "  result\n";

            Timing puzzle = timeSolver([&] { return solveBacktracking(m); });
            Timing plain = timeSolver([&] { return solveCheapest(m, false); });
            Timing bound = timeSolver([&] { return solveCheapest(m, true); });

            std::string a = judge(m, puzzle.result, true);
            std::string b = judge(m, plain.result, false);
            std::string c = judge(m, bound.result, false);
            printRow("backtracking (puzzle)", puzzle, true, a);
            printRow("cheapest, no bound", plain, false, b);
            printRow("cheapest, with bound", bound, false, c);
            if (a != "OK" || b != "OK" || c != "OK") allOk = false;

            // The bound must save work without changing the answer.
            if (b == "OK" && c == "OK" && plain.result.cost != bound.result.cost) {
                std::cout << "  The two cheapest costs differ!\n";
                allOk = false;
            }
            std::cout << "\n";
        }
    } catch (const std::exception& e) {
        std::cout << "ERROR " << e.what() << "\n";
        return 1;
    }
    std::cout << (allOk ? "All results are correct\n" : "Some results are missing or wrong\n");
    return allOk ? 0 : 1;
}
