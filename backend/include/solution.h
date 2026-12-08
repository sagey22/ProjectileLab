#pragma once

#include <string>
#include <vector>

#include "physics.h"

// Builds a student-friendly, step-by-step solution for a projectile problem.
// Every number is computed here in C++; the frontend only displays the result.

namespace solution {

// One line inside a solution block.
// kind: "explain", "formula", "substitution", "calculation" or "answer".
// `latex` is a LaTeX expression (empty for "explain"), `text` is plain text.
struct Line {
    std::string kind;
    std::string latex;
    std::string text;
};

// The working for one unknown (for example "Time of flight").
struct Block {
    std::string key;
    std::string title;
    bool requested = false;  // false = an intermediate step needed by another unknown
    std::vector<Line> lines;
};

// A quantity with its symbol, value and unit (used for given values, unknowns and results).
struct Item {
    std::string key;
    std::string label;
    std::string symbol;   // LaTeX
    std::string unit;
    double value = 0.0;
    std::string display;  // value rounded to 3 significant figures
};

struct Solution {
    std::vector<Item> given;
    std::vector<Item> find;
    std::vector<Item> results;  // every computed quantity, for comparing runs
    std::vector<Block> blocks;
    std::vector<std::string> assumptions;
    physics::ProjectileResult raw;
    std::vector<physics::TrajectoryPoint> trajectory;
};

std::vector<std::string> allUnknownKeys();
bool isKnownUnknown(const std::string& key);

// Rounds to `sig` significant figures and returns plain (non-scientific) text.
std::string format(double value, int sig = 3);

// `find` lists the unknowns the problem asks for. Call physics::validateFields first.
Solution solveProjectile(const physics::ProjectileInput& in,
                         const std::vector<std::string>& find);

}  // namespace solution