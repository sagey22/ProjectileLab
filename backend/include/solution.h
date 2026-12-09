#pragma once

#include <map>
#include <string>
#include <vector>

#include "physics.h"

// Builds a student-friendly, step-by-step solution for a projectile problem.
// Every number is computed here in C++; the frontend only displays the result.
//
// A problem is described by a "mode" (which values the student is given) and the
// list of unknowns to find. The mode decides how the launch speed, angle and
// height are worked out from the given values:
//
//   launch               v0, angle, h0, g            (+ optional yTarget, xTarget)
//   components           vx, vy0, h0, g
//   flightTime           v0, angle, T, g             -> finds the launch height
//   horizontalSpeed      hStart, hEnd, X, g          -> finds the launch speed
//   maxHeightAngle       H, angle, g                 -> finds the launch speed
//   angleFromDistanceTime v0, X, T, g                -> finds the launch angle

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

// A labelled point to draw on the graph (for example "At the shelf").
struct Mark {
    std::string label;
    double x = 0.0;
    double y = 0.0;
};

// An extra line on the graph (for example the monkey falling, or the same jump on earth).
struct ExtraPath {
    std::string label;
    std::vector<double> x;
    std::vector<double> y;
};

struct Solution {
    std::string mode;
    std::vector<Item> given;
    std::vector<Item> find;
    std::vector<Item> results;  // every available quantity, for comparing runs
    std::vector<Block> blocks;
    std::vector<std::string> assumptions;
    physics::ProjectileInput launch;   // the full launch worked out from the given values
    physics::ProjectileResult raw;
    std::vector<physics::TrajectoryPoint> trajectory;
    std::vector<Mark> marks;
    std::vector<ExtraPath> extras;
    std::string mainLabel;            // names the main path on the graph (empty = just "Current")
    std::string endLabel = "Landing"; // what the last point of the main path means
    bool showPeak = true;             // draw the highest point?
};

// Outcome of solve(): either a Solution, a message for the whole request, or messages per input.
struct SolveOutcome {
    bool ok = false;
    std::string error;                          // request-level problem (unknown mode, bad find...)
    std::vector<physics::FieldError> errors;    // problems with individual inputs
    Solution solution;
};

bool isKnownMode(const std::string& mode);
std::vector<std::string> allUnknownKeys();
bool isKnownUnknown(const std::string& key);

// Rounds to `sig` significant figures and returns plain (non-scientific) text.
std::string format(double value, int sig = 3);

// `values` holds the problem's inputs by key. An empty `find` means "everything available".
SolveOutcome solve(const std::string& mode,
                   const std::map<std::string, double>& values,
                   const std::vector<std::string>& find);

// Convenience wrapper for the plain launch mode. Call physics::validateFields first.
Solution solveProjectile(const physics::ProjectileInput& in,
                         const std::vector<std::string>& find);

}  // namespace solution