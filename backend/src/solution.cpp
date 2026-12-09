#include "solution.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <set>
#include <sstream>

namespace solution {

std::string format(double value, int sig) {
    if (std::fabs(value) < 1e-9) return "0";
    int magnitude = static_cast<int>(std::floor(std::log10(std::fabs(value))));
    int decimals = std::max(0, sig - 1 - magnitude);
    decimals = std::min(decimals, 10);
    std::ostringstream out;
    out << std::fixed << std::setprecision(decimals) << value;
    return out.str();
}

namespace {

const double PI = 3.14159265358979323846;
const std::string MS2 = "m/s\xC2\xB2";  // m/s squared, UTF-8
const std::string RATIO = "(times the earth value)";

double toRad(double deg) { return deg * PI / 180.0; }
double toDeg(double rad) { return rad * 180.0 / PI; }
double clean(double x) { return std::fabs(x) < 1e-9 ? 0.0 : x; }

// Wraps negative numbers in parentheses so substitutions read correctly.
std::string par(double x, int sig = 3) {
    std::string s = format(x, sig);
    return x < 0 ? "(" + s + ")" : s;
}

std::string unitLatex(const std::string& unit) {
    if (unit == "degrees") return "^\\circ";
    if (unit == MS2) return "\\,\\text{m/s}^2";
    if (unit.empty()) return "";
    if (unit[0] == '(') return "\\;\\text{" + unit + "}";
    return "\\,\\text{" + unit + "}";
}

std::string plain(double x) {
    std::ostringstream o;
    o << x;
    return o.str();
}

// ---------------------------------------------------------------- quantities

struct UnknownDef {
    std::string key, label, symbol, unit;
};

// Canonical order: a quantity only depends on quantities listed before it.
const std::vector<UnknownDef>& defs() {
    static const std::vector<UnknownDef> d = {
        {"launchHeight", "Launch height above the landing level", "y_0", "m"},
        {"launchSpeed", "Launch speed", "v_0", "m/s"},
        {"launchAngle", "Launch angle", "\\theta", "degrees"},
        {"vx", "Horizontal velocity component", "v_x", "m/s"},
        {"vy0", "Initial vertical velocity component", "v_{0y}", "m/s"},
        {"timeToMaxHeight", "Time to reach the highest point", "t_{\\text{peak}}", "s"},
        {"maxHeight", "Maximum height above the ground", "y_{\\max}", "m"},
        {"riseAboveLaunch", "Maximum height above the launch point", "\\Delta y_{\\max}", "m"},
        {"timeOfFlight", "Time of flight", "t_{\\text{flight}}", "s"},
        {"range", "Horizontal range", "R", "m"},
        {"finalVy", "Vertical velocity at landing", "v_y", "m/s"},
        {"finalSpeed", "Speed at landing", "v", "m/s"},
        {"finalAngle", "Angle below the horizontal at landing", "\\theta_f", "degrees"},
        {"speedAtPeak", "Speed at the highest point", "v_{\\text{top}}", "m/s"},
        {"accelAtPeak", "Acceleration at the highest point", "a_{\\text{top}}", MS2},
        {"timeAtHeightUp", "Time at the target height (going up)", "t_1", "s"},
        {"timeAtHeightDown", "Time at the target height (coming down)", "t_2", "s"},
        {"vyAtHeightUp", "Vertical velocity at the first time", "v_{y1}", "m/s"},
        {"vyAtHeightDown", "Vertical velocity at the second time", "v_{y2}", "m/s"},
        {"timeAtX", "Time to reach the given horizontal distance", "t_x", "s"},
        {"heightAtX", "Height at the given horizontal distance", "y_x", "m"},
        {"vyAtX", "Vertical velocity at the given horizontal distance", "v_{y}", "m/s"},
        {"heightAtT", "Height at the given time", "y_T", "m"},
        {"speedAtT", "Speed at the given time", "v_T", "m/s"},
        {"gPlanet", "Acceleration due to gravity on Planet X", "g_X", MS2},
        {"monkeyHeight", "Initial height of the monkey above the gun", "H", "m"},
        {"timeToMonkey", "Time for the dart to reach the monkey's position", "t_d", "s"},
        {"meetHeight", "Height above the ground where the dart and monkey meet", "y_{\\text{meet}}", "m"},
        {"balloonHeightAtHit", "Height of the balloon when the stone hits the ground", "y_b", "m"},
        {"distanceFromBasket", "Distance from the stone to the basket when it lands", "d", "m"},
        {"vyInBasketFrame", "Vertical velocity of the stone relative to the basket, just before landing", "v_{y,\\text{basket}}", "m/s"},
        {"distanceFromA", "Greatest horizontal distance beyond point A", "x_{\\text{total}}", "m"},
        {"timeRatio", "Time in the air compared with earth", "T_{\\text{Mars}}/T_{\\text{earth}}", RATIO},
        {"heightRatio", "Maximum height compared with earth", "h_{\\text{Mars}}/h_{\\text{earth}}", RATIO},
        {"distanceRatio", "Horizontal distance compared with earth", "D_{\\text{Mars}}/D_{\\text{earth}}", RATIO},
    };
    return d;
}

// ---------------------------------------------------------------- inputs

struct InputDef {
    std::string label, symbol, unit;
    double lo, hi;
    bool loOpen;  // true: value must be greater than lo (not equal)
};

const std::map<std::string, InputDef>& inputCatalog() {
    static const std::map<std::string, InputDef> c = {
        {"v0", {"Initial speed", "v_0", "m/s", 0, 10000, false}},
        {"angle", {"Launch angle", "\\theta", "degrees", -90, 90, false}},
        {"h0", {"Initial height", "y_0", "m", 0, 100000, false}},
        {"g", {"Gravitational acceleration", "g", MS2, 0, 1000, true}},
        {"vx", {"Horizontal velocity component", "v_x", "m/s", 0, 10000, false}},
        {"vy0", {"Initial vertical velocity component", "v_{0y}", "m/s", -10000, 10000, false}},
        {"T", {"Time", "T", "s", 0, 10000, true}},
        {"X", {"Horizontal distance", "X", "m", 0, 1000000, true}},
        {"hStart", {"Height of the starting point", "y_{\\text{start}}", "m", 0, 100000, false}},
        {"hEnd", {"Height of the landing point", "y_{\\text{end}}", "m", 0, 100000, false}},
        {"H", {"Maximum height", "H", "m", 0, 100000, true}},
        {"yTarget", {"Target height", "y", "m", 0, 100000, false}},
        {"xTarget", {"Horizontal distance", "x", "m", 0, 1000000, true}},
        {"ratio", {"Range ratio (Planet X \xC3\xB7 earth)", "D_X/D", "", 0, 1000, true}},
        {"gRatio", {"Gravity ratio (Mars \xC3\xB7 earth)", "g_{\\text{Mars}}/g_{\\text{earth}}", "", 0, 1000, true}},
        {"balloonSpeed", {"Speed of the descending balloon", "v_b", "m/s", 0, 1000, false}},
        {"vRel", {"Speed of the stone relative to the basket", "v_{\\text{rel}}", "m/s", 0, 10000, false}},
        {"L", {"Length of the incline", "L", "m", 0, 100000, true}},
        {"a", {"Acceleration along the incline", "a", MS2, 0, 1000, true}},
        {"alpha", {"Incline angle", "\\alpha", "degrees", 0, 90, true}},
        {"Rmax", {"Greatest distance from the explosion", "R_{\\max}", "m", 0, 1000000, true}},
    };
    return c;
}

struct ModeInput {
    std::string key;
    bool required;
    bool hasDefault;
    double defaultValue;
    std::string label;  // overrides the catalog label when not empty
};

const std::map<std::string, std::vector<ModeInput>>& modeTable() {
    static const std::map<std::string, std::vector<ModeInput>> t = {
        {"launch", {{"v0", true, false, 0, ""}, {"angle", true, false, 0, ""},
                    {"h0", false, true, 0.0, ""}, {"g", false, true, 9.8, ""},
                    {"yTarget", false, false, 0, ""}, {"xTarget", false, false, 0, ""}}},
        {"components", {{"vx", true, false, 0, ""}, {"vy0", true, false, 0, ""},
                        {"h0", false, true, 0.0, ""}, {"g", false, true, 9.8, ""}}},
        {"flightTime", {{"v0", true, false, 0, ""}, {"angle", true, false, 0, ""},
                        {"T", true, false, 0, "Time in the air"}, {"g", false, true, 9.8, ""}}},
        {"horizontalSpeed", {{"hStart", true, false, 0, ""}, {"hEnd", false, true, 0.0, ""},
                             {"X", true, false, 0, ""}, {"g", false, true, 9.8, ""}}},
        {"maxHeightAngle", {{"H", true, false, 0, ""}, {"angle", true, false, 0, ""},
                            {"g", false, true, 9.8, ""}}},
        {"angleFromDistanceTime", {{"v0", true, false, 0, ""}, {"X", true, false, 0, ""},
                                   {"T", true, false, 0, "Time to reach the target"},
                                   {"g", false, true, 9.8, ""}}},
        {"rangeRatio", {{"ratio", true, false, 0, ""}, {"g", false, true, 9.8, "Gravity on earth"},
                        {"v0", false, true, 3.0, "Speed off the table (for the graph only)"},
                        {"hStart", false, true, 1.5, "Table height (for the graph only)"}}},
        {"gravityScaling", {{"gRatio", true, false, 0, ""}, {"g", false, true, 9.8, "Gravity on earth"},
                            {"v0", false, true, 8.0, "Jump speed (for the graph only)"},
                            {"angle", false, true, 30.0, "Takeoff angle (for the graph only)"}}},
        {"monkeyDart", {{"v0", true, false, 0, "Initial speed of the dart"},
                        {"angle", true, false, 0, "Departure angle"},
                        {"X", true, false, 0, "Horizontal distance to the monkey"},
                        {"g", false, true, 9.8, ""}}},
        {"balloonStone", {{"balloonSpeed", true, false, 0, ""}, {"vRel", true, false, 0, ""},
                          {"T", true, false, 0, "Time the stone is in the air"},
                          {"g", false, true, 9.8, ""}}},
        {"inclineLaunch", {{"L", true, false, 0, ""}, {"a", true, false, 0, ""},
                           {"alpha", true, false, 0, ""}, {"g", false, true, 9.8, ""}}},
        {"maxRangeSpeed", {{"Rmax", true, false, 0, ""}, {"g", false, true, 9.8, ""}}},
    };
    return t;
}

// Renames the field of an error (derived launch values map back to the inputs the student typed).
void remap(std::vector<physics::FieldError>& errs, const std::map<std::string, std::string>& names) {
    for (auto& e : errs) {
        auto it = names.find(e.field);
        if (it != names.end()) e.field = it->second;
    }
}

}  // namespace

bool isKnownMode(const std::string& mode) { return modeTable().count(mode) > 0; }

std::vector<std::string> allUnknownKeys() {
    std::vector<std::string> keys;
    for (const auto& d : defs()) keys.push_back(d.key);
    return keys;
}

bool isKnownUnknown(const std::string& key) {
    for (const auto& d : defs()) if (d.key == key) return true;
    return false;
}

namespace {

// Is this quantity something the given mode can find?
bool askable(const std::string& key, const std::string& mode, bool hasY, bool hasX) {
    // Some modes answer only their own questions.
    static const std::map<std::string, std::set<std::string>> only = {
        {"rangeRatio", {"gPlanet"}},
        {"gravityScaling", {"timeRatio", "heightRatio", "distanceRatio"}},
        {"monkeyDart", {"monkeyHeight", "timeToMonkey", "meetHeight"}},
        {"balloonStone", {"launchHeight", "vx", "finalVy", "balloonHeightAtHit", "distanceFromBasket", "vyInBasketFrame"}},
        {"inclineLaunch", {"launchSpeed", "launchHeight", "vx", "vy0", "timeToMaxHeight", "maxHeight",
                           "riseAboveLaunch", "timeOfFlight", "range", "finalVy", "finalSpeed", "finalAngle", "distanceFromA"}},
        {"maxRangeSpeed", {"launchSpeed", "vx", "vy0", "timeToMaxHeight", "maxHeight", "timeOfFlight", "range"}},
    };
    auto restricted = only.find(mode);
    if (restricted != only.end()) return restricted->second.count(key) > 0;

    if (key == "launchHeight") return mode == "flightTime" || mode == "horizontalSpeed";
    if (key == "launchSpeed") return mode == "horizontalSpeed" || mode == "maxHeightAngle" || mode == "components";
    if (key == "launchAngle") return mode == "angleFromDistanceTime" || mode == "components";
    if (key == "vx" || key == "vy0") return mode != "components";
    if (key == "timeOfFlight") return mode != "flightTime";
    if (key == "timeAtHeightUp" || key == "timeAtHeightDown" || key == "vyAtHeightUp" || key == "vyAtHeightDown") return hasY;
    if (key == "timeAtX" || key == "heightAtX" || key == "vyAtX") return hasX;
    if (key == "heightAtT" || key == "speedAtT") return mode == "angleFromDistanceTime";
    static const std::set<std::string> special = {
        "gPlanet", "monkeyHeight", "timeToMonkey", "meetHeight", "balloonHeightAtHit", "distanceFromBasket",
        "vyInBasketFrame", "distanceFromA", "timeRatio", "heightRatio", "distanceRatio"};
    if (special.count(key)) return false;
    return true;
}

// Modes where the launch speed is worked out (so it needs its own step before v_x and v_0y).
bool derivesSpeed(const std::string& mode) {
    return mode == "horizontalSpeed" || mode == "maxHeightAngle" || mode == "inclineLaunch" || mode == "maxRangeSpeed";
}
// Modes where the launch height is worked out.
bool derivesHeight(const std::string& mode) {
    return mode == "horizontalSpeed" || mode == "flightTime" || mode == "balloonStone" || mode == "inclineLaunch";
}

std::vector<std::string> dependencies(const std::string& key, const std::string& mode) {
    const bool derivedSpeed = derivesSpeed(mode);
    const bool derivedAngle = (mode == "angleFromDistanceTime");
    const bool derivedHeight = derivesHeight(mode);

    std::vector<std::string> deps;
    auto add = [&](const std::string& k) { deps.push_back(k); };
    auto usesLaunch = [&]() {  // anything computed from v0 and the angle
        if (derivedSpeed) add("launchSpeed");
        if (derivedAngle) add("launchAngle");
    };

    if (key == "launchSpeed" && mode == "horizontalSpeed") add("launchHeight");
    else if (key == "vx" || key == "vy0") { if (mode != "balloonStone") usesLaunch(); }
    else if (key == "timeToMaxHeight" || key == "riseAboveLaunch") add("vy0");
    else if (key == "maxHeight") { add("vy0"); if (derivedHeight) add("launchHeight"); }
    else if (key == "timeOfFlight") { add("vy0"); if (derivedHeight) add("launchHeight"); }
    else if (key == "range") { add("vx"); add("timeOfFlight"); }
    else if (key == "finalVy") { add("vy0"); add("timeOfFlight"); }
    else if (key == "finalSpeed" || key == "finalAngle") { add("vx"); add("finalVy"); }
    else if (key == "speedAtPeak") add("vx");
    else if (key == "timeAtHeightUp" || key == "timeAtHeightDown") { add("vy0"); if (derivedHeight) add("launchHeight"); }
    else if (key == "vyAtHeightUp") { add("vy0"); add("timeAtHeightUp"); }
    else if (key == "vyAtHeightDown") { add("vy0"); add("timeAtHeightDown"); }
    else if (key == "timeAtX") add("vx");
    else if (key == "heightAtX") { add("vy0"); add("timeAtX"); if (derivedHeight) add("launchHeight"); }
    else if (key == "vyAtX") { add("vy0"); add("timeAtX"); }
    else if (key == "heightAtT") { add("vy0"); if (derivedHeight) add("launchHeight"); }
    else if (key == "speedAtT") { add("vx"); add("vy0"); }
    else if (key == "timeToMonkey") add("vx");
    else if (key == "meetHeight") { add("monkeyHeight"); add("timeToMonkey"); }
    else if (key == "balloonHeightAtHit") add("launchHeight");
    else if (key == "distanceFromBasket") { add("vx"); add("balloonHeightAtHit"); }
    else if (key == "vyInBasketFrame") add("finalVy");
    else if (key == "distanceFromA") add("range");
    return deps;
}

}  // namespace

SolveOutcome solve(const std::string& mode,
                   const std::map<std::string, double>& values,
                   const std::vector<std::string>& find) {
    SolveOutcome out;
    auto modeIt = modeTable().find(mode);
    if (modeIt == modeTable().end()) {
        out.error = "Unsupported problem mode: " + mode;
        return out;
    }
    const std::vector<ModeInput>& modeInputs = modeIt->second;
    const auto& catalog = inputCatalog();

    // 1. Gather the inputs, apply defaults, and complain about anything missing or unused.
    std::map<std::string, double> v;
    std::vector<physics::FieldError> errs;
    std::set<std::string> known;
    for (const auto& mi : modeInputs) known.insert(mi.key);
    for (const auto& kv : values) {
        if (!known.count(kv.first)) errs.push_back({kv.first, "This input is not used by this problem."});
    }
    for (const auto& mi : modeInputs) {
        auto f = values.find(mi.key);
        if (f != values.end()) v[mi.key] = f->second;
        else if (mi.required) errs.push_back({mi.key, "This value is required."});
        else if (mi.hasDefault) v[mi.key] = mi.defaultValue;
    }
    if (!errs.empty()) { out.errors = errs; return out; }

    // 2. Range checks for each input.
    for (const auto& mi : modeInputs) {
        auto f = v.find(mi.key);
        if (f == v.end()) continue;
        const InputDef& d = catalog.at(mi.key);
        const std::string label = mi.label.empty() ? d.label : mi.label;
        const double x = f->second;
        const bool bad = !std::isfinite(x) || (d.loOpen ? x <= d.lo : x < d.lo) || x > d.hi;
        if (bad) {
            std::string unit = d.unit.empty() ? "" : (d.unit == "degrees" ? " degrees" : " " + d.unit);
            std::string msg = d.loOpen
                ? label + " must be greater than " + plain(d.lo) + " and at most " + plain(d.hi) + unit + "."
                : label + " must be between " + plain(d.lo) + " and " + plain(d.hi) + unit + ".";
            errs.push_back({mi.key, msg});
        }
    }
    if (!errs.empty()) { out.errors = errs; return out; }

    // 3. Work out the full launch (speed, angle, height, gravity) from the given values.
    physics::ProjectileInput in;
    in.g = v.count("g") ? v["g"] : 9.8;

    if (mode == "launch") {
        in.v0 = v["v0"]; in.angleDeg = v["angle"]; in.h0 = v["h0"];
        errs = physics::validateFields(in);
    } else if (mode == "components") {
        in.v0 = std::hypot(v["vx"], v["vy0"]);
        in.angleDeg = toDeg(std::atan2(v["vy0"], v["vx"]));
        in.h0 = v["h0"];
        errs = physics::validateFields(in);
        remap(errs, {{"v0", "vx"}, {"angle", "vy0"}});
    } else if (mode == "flightTime") {
        in.v0 = v["v0"]; in.angleDeg = v["angle"];
        const double T = v["T"];
        const double vy = in.v0 * std::sin(toRad(in.angleDeg));
        in.h0 = 0.5 * in.g * T * T - vy * T;
        if (in.h0 < -1e-9) {
            errs.push_back({"T", "This time is too short: with this speed and angle the projectile would have to start below the ground."});
        } else {
            if (in.h0 < 0) in.h0 = 0;
            errs = physics::validateFields(in);
            remap(errs, {{"h0", "T"}});
        }
    } else if (mode == "horizontalSpeed") {
        in.h0 = v["hStart"] - v["hEnd"];
        if (in.h0 <= 0) {
            errs.push_back({"hEnd", "The landing point must be lower than the starting point."});
        } else {
            in.angleDeg = 0.0;
            in.v0 = v["X"] / std::sqrt(2.0 * in.h0 / in.g);
            errs = physics::validateFields(in);
            remap(errs, {{"v0", "X"}, {"h0", "hStart"}});
        }
    } else if (mode == "maxHeightAngle") {
        in.angleDeg = v["angle"];
        if (in.angleDeg <= 0.0) {
            errs.push_back({"angle", "The launch angle must be above 0 degrees."});
        } else {
            in.h0 = 0.0;
            in.v0 = std::sqrt(2.0 * in.g * v["H"]) / std::sin(toRad(in.angleDeg));
            errs = physics::validateFields(in);
            remap(errs, {{"v0", "H"}});
        }
    } else if (mode == "angleFromDistanceTime") {
        in.v0 = v["v0"]; in.h0 = 0.0;
        const double vxNeeded = v["X"] / v["T"];
        if (in.v0 <= 0.0) {
            errs.push_back({"v0", "The initial speed must be above 0."});
        } else if (vxNeeded > in.v0) {
            errs.push_back({"v0", "Too slow: the speed must be at least " + format(vxNeeded) + " m/s to cover that distance in that time."});
        } else {
            in.angleDeg = toDeg(std::acos(vxNeeded / in.v0));
            errs = physics::validateFields(in);
        }
    } else if (mode == "rangeRatio") {
        // The graph shows the ball on Planet X; the real answer only needs the ratio.
        in.g = v["g"] / (v["ratio"] * v["ratio"]);
        in.v0 = v["v0"]; in.angleDeg = 0.0; in.h0 = v["hStart"];
        if (in.v0 <= 0.0) errs.push_back({"v0", "The speed must be above 0."});
        else if (in.h0 <= 0.0) errs.push_back({"hStart", "The table must have some height."});
        else errs = physics::validateFields(in);
    } else if (mode == "gravityScaling") {
        in.g = v["gRatio"] * v["g"];
        in.v0 = v["v0"]; in.angleDeg = v["angle"]; in.h0 = 0.0;
        if (in.angleDeg <= 0.0) errs.push_back({"angle", "The takeoff angle must be above 0 degrees."});
        else errs = physics::validateFields(in);
    } else if (mode == "monkeyDart") {
        in.v0 = v["v0"]; in.angleDeg = v["angle"]; in.h0 = 0.0;
        if (in.angleDeg <= 0.0 || in.angleDeg >= 90.0) errs.push_back({"angle", "The departure angle must be between 0 and 90 degrees."});
        else if (in.v0 <= 0.0) errs.push_back({"v0", "The speed must be above 0."});
        else errs = physics::validateFields(in);
    } else if (mode == "balloonStone") {
        const double vy = -v["balloonSpeed"];
        in.v0 = std::hypot(v["vRel"], vy);
        in.angleDeg = toDeg(std::atan2(vy, v["vRel"]));
        in.h0 = 0.5 * in.g * v["T"] * v["T"] - vy * v["T"];
        if (in.v0 <= 0.0) errs.push_back({"vRel", "The stone must be moving: use a speed above 0 for the stone or the balloon."});
        else errs = physics::validateFields(in);
    } else if (mode == "inclineLaunch") {
        in.v0 = std::sqrt(2.0 * v["a"] * v["L"]);
        in.angleDeg = v["alpha"];
        in.h0 = v["L"] * std::sin(toRad(v["alpha"]));
        errs = physics::validateFields(in);
        remap(errs, {{"v0", "L"}, {"h0", "L"}, {"angle", "alpha"}});
    } else if (mode == "maxRangeSpeed") {
        in.v0 = std::sqrt(in.g * v["Rmax"]);
        in.angleDeg = 45.0; in.h0 = 0.0;
        errs = physics::validateFields(in);
        remap(errs, {{"v0", "Rmax"}});
    }
    if (!errs.empty()) { out.errors = errs; return out; }

    const physics::ProjectileResult r = physics::calculate(in);

    // 4. Checks for the optional "at this height / at this distance" inputs.
    const bool hasY = v.count("yTarget") > 0;
    const bool hasX = v.count("xTarget") > 0;
    double yDisc = 0.0;
    if (hasY) {
        yDisc = r.vy0 * r.vy0 - 2.0 * in.g * (v["yTarget"] - in.h0);
        if (r.vy0 <= 0.0 || v["yTarget"] < in.h0) {
            errs.push_back({"yTarget", "The target height must be at or above the launch height, and the projectile must be moving upward."});
        } else if (yDisc < 0.0) {
            errs.push_back({"yTarget", "The projectile never reaches this height (its highest point is " + format(r.maxHeight) + " m)."});
        }
    }
    if (hasX) {
        if (r.vx <= 1e-9) {
            errs.push_back({"xTarget", "The projectile has no horizontal motion, so it never reaches this distance."});
        } else if (v["xTarget"] / r.vx > r.timeOfFlight + 1e-9) {
            errs.push_back({"xTarget", "The projectile lands before reaching this distance (its range is " + format(r.range) + " m)."});
        }
    }
    if (!errs.empty()) { out.errors = errs; return out; }

    // 5. Which quantities to find.
    std::vector<std::string> wanted = find;
    for (const auto& k : wanted) {
        if (!isKnownUnknown(k)) { out.error = "Unknown quantity in find: " + k; return out; }
        if (!askable(k, mode, hasY, hasX)) {
            out.error = "This quantity can't be found for this problem: " + k;
            return out;
        }
    }
    if (wanted.empty()) {
        for (const auto& d : defs()) if (askable(d.key, mode, hasY, hasX)) wanted.push_back(d.key);
    }

    // ---------------------------------------------------------------- build the solution
    Solution sol;
    sol.mode = mode;
    sol.launch = in;
    sol.raw = r;
    sol.trajectory = physics::generateTrajectory(in, r, 100);

    const double a = toRad(in.angleDeg);
    const double Tflight = (mode == "flightTime") ? v["T"] : r.timeOfFlight;
    const double vx = (mode == "components") ? v["vx"] : r.vx;
    const double vy0 = (mode == "components") ? v["vy0"] : r.vy0;

    // Quantities that depend on the optional inputs.
    double t1 = 0, t2 = 0, tX = 0, yX = 0, tT = 0, yT = 0;
    if (hasY) {
        const double root = std::sqrt(std::max(0.0, yDisc));
        t1 = (vy0 - root) / in.g;
        t2 = (vy0 + root) / in.g;
    }
    if (hasX) {
        tX = v["xTarget"] / vx;
        yX = in.h0 + vy0 * tX - 0.5 * in.g * tX * tX;
    }
    if (mode == "angleFromDistanceTime") {
        tT = v["T"];
        yT = in.h0 + vy0 * tT - 0.5 * in.g * tT * tT;
    }
    const double vyT = vy0 - in.g * tT;

    // --- values used only by the special modes
    const double gEarth = v.count("g") ? v["g"] : 9.8;
    double gPlanetValue = 0, monkeyH = 0, tMonkey = 0, yMeet = 0, tMonkeyFall = 0;
    bool meets = false;
    double balloonYAtHit = 0, basketDistance = 0, vyBasket = 0, totalFromA = 0, scaleRatio = 0;
    if (mode == "rangeRatio") gPlanetValue = in.g;
    if (mode == "gravityScaling") scaleRatio = 1.0 / v["gRatio"];
    if (mode == "monkeyDart") {
        monkeyH = v["X"] * std::tan(toRad(in.angleDeg));
        tMonkey = v["X"] / vx;
        yMeet = monkeyH - 0.5 * in.g * tMonkey * tMonkey;
        meets = yMeet >= 0.0;
        tMonkeyFall = std::sqrt(2.0 * monkeyH / in.g);
    }
    if (mode == "balloonStone") {
        balloonYAtHit = in.h0 - v["balloonSpeed"] * v["T"];
        basketDistance = std::hypot(vx * v["T"], balloonYAtHit);
        vyBasket = r.finalVy + v["balloonSpeed"];
    }
    if (mode == "inclineLaunch") totalFromA = v["L"] * std::cos(toRad(v["alpha"])) + r.range;

    // --- graph extras
    sol.showPeak = r.vy0 > 0.0;
    auto samplePath = [&](const physics::ProjectileInput& launch, ExtraPath& path) {
        physics::ProjectileResult rr = physics::calculate(launch);
        for (const auto& pt : physics::generateTrajectory(launch, rr, 100)) {
            path.x.push_back(pt.x);
            path.y.push_back(pt.y);
        }
        return rr;
    };
    if (mode == "rangeRatio") {
        physics::ProjectileInput earth = in;
        earth.g = gEarth;
        ExtraPath path;
        path.label = "On earth (g = " + format(gEarth) + " m/s\xC2\xB2)";
        physics::ProjectileResult re = samplePath(earth, path);
        sol.extras.push_back(path);
        sol.mainLabel = "Planet X (g = " + format(in.g) + " m/s\xC2\xB2)";
        sol.marks.push_back({"D", re.range, 0.0});
        sol.marks.push_back({format(v["ratio"]) + " D", r.range, 0.0});
    }
    if (mode == "gravityScaling") {
        physics::ProjectileInput earth = in;
        earth.g = gEarth;
        ExtraPath path;
        path.label = "On earth (g = " + format(gEarth) + " m/s\xC2\xB2)";
        physics::ProjectileResult re = samplePath(earth, path);
        sol.extras.push_back(path);
        sol.mainLabel = "On Mars (g = " + format(in.g) + " m/s\xC2\xB2)";
        sol.marks.push_back({"Earth: D", re.range, 0.0});
        sol.marks.push_back({"Mars", r.range, 0.0});
    }
    if (mode == "monkeyDart") {
        const double tEnd = meets ? tMonkey : r.timeOfFlight;
        sol.trajectory.clear();
        for (int i = 0; i < 100; ++i) {
            const double t = tEnd * i / 99.0;
            sol.trajectory.push_back({t, vx * t, std::max(0.0, vy0 * t - 0.5 * in.g * t * t)});
        }
        sol.showPeak = r.vy0 > 0.0 && r.timeToMaxHeight < tEnd;
        sol.endLabel = meets ? "Meeting point" : "Dart lands";
        ExtraPath monkey;
        monkey.label = "Monkey falling";
        const double tm = meets ? tMonkey : tMonkeyFall;
        for (int i = 0; i < 60; ++i) {
            const double t = tm * i / 59.0;
            monkey.x.push_back(v["X"]);
            monkey.y.push_back(std::max(0.0, monkeyH - 0.5 * in.g * t * t));
        }
        sol.extras.push_back(monkey);
        if (meets) sol.marks.push_back({"Dart meets monkey", v["X"], yMeet});
        else sol.marks.push_back({"Monkey lands", v["X"], 0.0});
        sol.marks.push_back({"Monkey starts here", v["X"], monkeyH});
    }
    if (mode == "balloonStone") {
        ExtraPath basket;
        basket.label = "Basket (descending)";
        for (int i = 0; i < 40; ++i) {
            basket.x.push_back(0.0);
            basket.y.push_back(in.h0 - v["balloonSpeed"] * v["T"] * i / 39.0);
        }
        sol.extras.push_back(basket);
        sol.marks.push_back({"Basket when the stone lands", 0.0, balloonYAtHit});
    }
    if (mode == "inclineLaunch") {
        ExtraPath incline;
        incline.label = "Incline";
        const double run = v["L"] * std::cos(toRad(v["alpha"]));
        for (int i = 0; i < 2; ++i) {
            incline.x.push_back(-run * (1 - i));
            incline.y.push_back(in.h0 * i);
        }
        sol.extras.push_back(incline);
        sol.marks.push_back({"A", -run, 0.0});
    }

    if (hasY) {
        sol.marks.push_back({"t\xE2\x82\x81", vx * t1, v["yTarget"]});
        sol.marks.push_back({"t\xE2\x82\x82", vx * t2, v["yTarget"]});
    }
    if (hasX) sol.marks.push_back({"At x = " + format(v["xTarget"]) + " m", v["xTarget"], yX});
    if (mode == "angleFromDistanceTime") sol.marks.push_back({"At t = " + format(tT) + " s", vx * tT, yT});

    auto valueOf = [&](const std::string& key) -> double {
        if (key == "launchHeight") return clean(in.h0);
        if (key == "launchSpeed") return clean(in.v0);
        if (key == "launchAngle") return clean(in.angleDeg);
        if (key == "vx") return clean(vx);
        if (key == "vy0") return clean(vy0);
        if (key == "timeToMaxHeight") return clean(r.timeToMaxHeight);
        if (key == "maxHeight") return clean(r.maxHeight);
        if (key == "riseAboveLaunch") return clean(r.maxHeight - in.h0);
        if (key == "timeOfFlight") return clean(Tflight);
        if (key == "range") return clean(r.range);
        if (key == "finalVy") return clean(r.finalVy);
        if (key == "finalSpeed") return clean(r.finalSpeed);
        if (key == "finalAngle") return clean(r.finalAngleDeg);
        if (key == "speedAtPeak") return clean(vx);
        if (key == "accelAtPeak") return in.g;
        if (key == "timeAtHeightUp") return clean(t1);
        if (key == "timeAtHeightDown") return clean(t2);
        if (key == "vyAtHeightUp") return clean(vy0 - in.g * t1);
        if (key == "vyAtHeightDown") return clean(vy0 - in.g * t2);
        if (key == "timeAtX") return clean(tX);
        if (key == "heightAtX") return clean(yX);
        if (key == "vyAtX") return clean(vy0 - in.g * tX);
        if (key == "heightAtT") return clean(yT);
        if (key == "speedAtT") return clean(std::hypot(vx, vyT));
        if (key == "gPlanet") return clean(gPlanetValue);
        if (key == "monkeyHeight") return clean(monkeyH);
        if (key == "timeToMonkey") return clean(tMonkey);
        if (key == "meetHeight") return meets ? clean(yMeet) : 0.0;
        if (key == "balloonHeightAtHit") return clean(balloonYAtHit);
        if (key == "distanceFromBasket") return clean(basketDistance);
        if (key == "vyInBasketFrame") return clean(vyBasket);
        if (key == "distanceFromA") return clean(totalFromA);
        if (key == "timeRatio" || key == "heightRatio" || key == "distanceRatio") return clean(scaleRatio);
        return 0.0;
    };

    auto labelFor = [&](const UnknownDef& d) -> std::string {
        if (mode == "balloonStone") {
            if (d.key == "launchHeight") return "Height of the balloon when the stone is thrown";
            if (d.key == "vx") return "Horizontal velocity (the same for both observers)";
            if (d.key == "finalVy") return "Vertical velocity relative to the ground, just before landing";
        }
        if (mode == "inclineLaunch") {
            if (d.key == "launchHeight") return "Height of the end of the incline above point A";
            if (d.key == "launchSpeed") return "Speed of the rocket when it leaves the incline";
            if (d.key == "range") return "Horizontal range after leaving the incline";
            if (d.key == "maxHeight") return "Maximum height above the ground";
        }
        if (mode == "maxRangeSpeed" && d.key == "launchSpeed") return "Maximum speed of the debris";
        return d.label;
    };
    auto makeItem = [&](const UnknownDef& d) {
        Item it;
        it.key = d.key; it.label = labelFor(d); it.symbol = d.symbol; it.unit = d.unit;
        it.value = valueOf(d.key);
        it.display = format(it.value);
        if (d.key == "meetHeight" && !meets) { it.display = "they do not meet"; it.unit = ""; }
        return it;
    };

    // Given values (everything the student can edit), in the order of the mode table.
    for (const auto& mi : modeInputs) {
        auto f = v.find(mi.key);
        if (f == v.end()) continue;
        const InputDef& d = catalog.at(mi.key);
        Item it{mi.key, mi.label.empty() ? d.label : mi.label, d.symbol, d.unit, f->second, format(f->second)};
        sol.given.push_back(it);
    }

    sol.assumptions = {
        "Ideal projectile motion: air resistance is ignored.",
        "The landing level is y = 0, and gravity is constant.",
    };
    if (mode == "horizontalSpeed") sol.assumptions.push_back("The launch is horizontal (launch angle = 0\xC2\xB0).");
    if (mode == "maxHeightAngle") sol.assumptions.push_back("The launch is from ground level (y\xE2\x82\x80 = 0).");
    if (mode == "angleFromDistanceTime") sol.assumptions.push_back("The launch point and the landing level are both at ground level (y\xE2\x82\x80 = 0).");

    // Quantities supplied directly as inputs have no working of their own.
    std::set<std::string> givenKeys;
    if (mode == "components") { givenKeys.insert("vx"); givenKeys.insert("vy0"); }
    if (mode == "flightTime") givenKeys.insert("timeOfFlight");

    // The unknowns asked for, plus every earlier step they depend on.
    std::set<std::string> requested(wanted.begin(), wanted.end());
    std::set<std::string> needed = requested;
    for (bool changed = true; changed;) {
        changed = false;
        for (const auto& k : std::set<std::string>(needed)) {
            for (const auto& dep : dependencies(k, mode)) {
                if (needed.insert(dep).second) changed = true;
            }
        }
    }

    for (const auto& d : defs()) {
        if (!askable(d.key, mode, hasY, hasX)) continue;
        sol.results.push_back(makeItem(d));
        if (requested.count(d.key)) sol.find.push_back(makeItem(d));
    }

    // Common pieces of text used in the working.
    const std::string V0 = format(in.v0), ANG = format(in.angleDeg), H0 = format(in.h0), G = format(in.g);
    const std::string VX = par(vx), VY = par(vy0), T = format(Tflight);

    for (const auto& d : defs()) {
        if (!needed.count(d.key) || givenKeys.count(d.key)) continue;

        Block b;
        b.key = d.key;
        b.title = labelFor(d);
        b.requested = requested.count(d.key) > 0;
        const std::string out_ = format(valueOf(d.key));
        const std::string unitL = unitLatex(d.unit);
        auto E = [&](const std::string& text) { b.lines.push_back({"explain", "", text}); };
        auto L = [&](const std::string& kind, const std::string& latex) { b.lines.push_back({kind, latex, ""}); };
        const std::string& k = d.key;

        if (k == "launchHeight") {
            if (mode == "balloonStone") {
                const double bs = v["balloonSpeed"];
                E("Seen from the ground, the stone also moves downward with the balloon, so its initial vertical velocity is v_{0y} = -v_b. It reaches the ground after the time T. Write y_0 + v_{0y}T - \xC2\xBD g T\xC2\xB2 = 0 and solve for the starting height y_0.");
                L("formula", R"L(y_0 = \tfrac{1}{2} g T^2 - v_{0y} T)L");
                L("substitution", "y_0 = \\tfrac{1}{2}(" + G + ")(" + T + ")^2 - (" + VY + ")(" + T + ")");
                L("calculation", "y_0 = " + format(0.5 * in.g * Tflight * Tflight) + " + " + format(bs * Tflight) + " = " + out_ + unitL);
            } else if (mode == "inclineLaunch") {
                E("The end of the incline is above point A by the length of the incline times the sine of its angle.");
                L("formula", R"L(y_0 = L \sin\alpha)L");
                L("substitution", "y_0 = (" + format(v["L"]) + ")\\sin(" + format(v["alpha"]) + "^\\circ)");
                L("calculation", "y_0 = " + out_ + unitL);
            } else if (mode == "horizontalSpeed") {
                E("The launch height above the landing level is the difference between the two heights.");
                L("formula", R"L(y_0 = y_{\text{start}} - y_{\text{end}})L");
                L("substitution", "y_0 = " + format(v["hStart"]) + " - " + format(v["hEnd"]));
                L("calculation", "y_0 = " + out_ + unitL);
            } else {
                const double vyl = in.v0 * std::sin(a);
                E("The projectile lands at y = 0 after the time T. Write y = y_0 + v_{0y}T - \xC2\xBD g T\xC2\xB2 = 0 and solve for the launch height y_0.");
                L("formula", R"L(y_0 = \tfrac{1}{2} g T^2 - v_0 \sin\theta \, T)L");
                L("substitution", "y_0 = \\tfrac{1}{2}(" + G + ")(" + T + ")^2 - (" + V0 + ")\\sin(" + ANG + "^\\circ)(" + T + ")");
                L("calculation", "y_0 = " + format(0.5 * in.g * Tflight * Tflight) + " - " + format(vyl * Tflight) + " = " + out_ + unitL);
            }
        } else if (k == "launchSpeed") {
            if (mode == "horizontalSpeed") {
                const double Tfall = std::sqrt(2.0 * in.h0 / in.g);
                E("The launch is horizontal, so there is no vertical velocity at the start. First find how long it takes to fall the height y_0, then divide the horizontal distance by that time.");
                L("formula", R"L(T = \sqrt{\frac{2 y_0}{g}})L");
                L("substitution", "T = \\sqrt{\\frac{2(" + H0 + ")}{" + G + "}}");
                L("calculation", "T = " + format(Tfall) + "\\,\\text{s}");
                L("formula", R"L(v_0 = \frac{X}{T})L");
                L("substitution", "v_0 = \\frac{" + format(v["X"]) + "}{" + format(Tfall) + "}");
            } else if (mode == "maxHeightAngle") {
                const double root = std::sqrt(2.0 * in.g * v["H"]);
                E("At the highest point the vertical velocity is zero, so v_{0y}\xC2\xB2 = 2gH. Since v_{0y} = v_0 sin \xCE\xB8, the launch speed follows.");
                L("formula", R"L(v_0 = \frac{\sqrt{2 g H}}{\sin\theta})L");
                L("substitution", "v_0 = \\frac{\\sqrt{2(" + G + ")(" + format(v["H"]) + ")}}{\\sin(" + ANG + "^\\circ)}");
                L("calculation", "\\sqrt{2gH} = " + format(root) + "\\,\\text{m/s}");
            } else if (mode == "inclineLaunch") {
                E("Starting from rest, the rocket speeds up along the incline. For constant acceleration over the distance L, v\xC2\xB2 = 2 a L.");
                L("formula", R"L(v_0 = \sqrt{2 a L})L");
                L("substitution", "v_0 = \\sqrt{2(" + format(v["a"]) + ")(" + format(v["L"]) + ")}");
            } else if (mode == "maxRangeSpeed") {
                E("The greatest range on level ground comes from a 45\xC2\xB0 launch. Then R = v_0\xC2\xB2 / g (because sin 90\xC2\xB0 = 1), so the speed follows from the greatest distance.");
                L("formula", R"L(v_0 = \sqrt{g R_{\max}})L");
                L("substitution", "v_0 = \\sqrt{(" + G + ")(" + format(v["Rmax"]) + ")}");
            } else {  // components
                E("The launch speed is the magnitude of the velocity vector.");
                L("formula", R"L(v_0 = \sqrt{v_x^2 + v_{0y}^2})L");
                L("substitution", "v_0 = \\sqrt{(" + par(vx) + ")^2 + (" + par(vy0) + ")^2}");
            }
            L("calculation", "v_0 = " + out_ + unitL);
        } else if (k == "launchAngle") {
            if (mode == "angleFromDistanceTime") {
                const double vxN = v["X"] / v["T"];
                E("The horizontal velocity is constant, so it equals the distance divided by the time. The angle then comes from v_x = v_0 cos \xCE\xB8.");
                L("formula", R"L(v_x = \frac{X}{T})L");
                L("substitution", "v_x = \\frac{" + format(v["X"]) + "}{" + format(v["T"]) + "}");
                L("calculation", "v_x = " + format(vxN) + "\\,\\text{m/s}");
                L("formula", R"L(\theta = \cos^{-1}\left(\frac{v_x}{v_0}\right))L");
                L("substitution", "\\theta = \\cos^{-1}\\left(\\frac{" + format(vxN) + "}{" + V0 + "}\\right)");
            } else {  // components
                E("The launch angle comes from the ratio of the vertical to the horizontal component.");
                L("formula", R"L(\theta = \tan^{-1}\left(\frac{v_{0y}}{v_x}\right))L");
                L("substitution", "\\theta = \\tan^{-1}\\left(\\frac{" + par(vy0) + "}{" + par(vx) + "}\\right)");
            }
            L("calculation", "\\theta = " + out_ + "^\\circ");
        } else if (k == "vx" && mode == "balloonStone") {
            E("The stone is thrown perpendicular to the balloon's downward path, which means horizontally. The basket has no horizontal motion, so the stone's horizontal velocity is the same for every observer.");
            L("formula", R"L(v_x = v_{\text{rel}})L");
            L("calculation", "v_x = " + out_ + unitL);
        } else if (k == "vy0" && mode == "balloonStone") {
            E("Seen from the ground, the stone also moves downward with the balloon, so its initial vertical velocity is the balloon's velocity (downward is negative).");
            L("formula", R"L(v_{0y} = -v_b)L");
            L("substitution", "v_{0y} = -(" + format(v["balloonSpeed"]) + ")");
            L("calculation", "v_{0y} = " + out_ + unitL);
        } else if (k == "vx") {
            E("The horizontal component of the launch velocity uses the cosine of the launch angle. It stays constant during the flight.");
            L("formula", R"L(v_x = v_0 \cos\theta)L");
            L("substitution", "v_x = (" + V0 + ")\\cos(" + ANG + "^\\circ)");
            L("calculation", "v_x = " + V0 + " \\times " + format(std::cos(a), 4) + " = " + out_ + unitL);
        } else if (k == "vy0") {
            E("The initial vertical component uses the sine of the launch angle.");
            L("formula", R"L(v_{0y} = v_0 \sin\theta)L");
            L("substitution", "v_{0y} = (" + V0 + ")\\sin(" + ANG + "^\\circ)");
            L("calculation", "v_{0y} = " + V0 + " \\times " + par(std::sin(a), 4) + " = " + out_ + unitL);
        } else if (k == "timeToMaxHeight") {
            if (vy0 > 0.0) {
                E("At the highest point the vertical velocity is zero, so v_y = v_{0y} - g t = 0.");
                L("formula", R"L(t_{\text{peak}} = \frac{v_{0y}}{g})L");
                L("substitution", "t_{\\text{peak}} = \\frac{" + VY + "}{" + G + "}");
                L("calculation", "t_{\\text{peak}} = " + out_ + unitL);
            } else {
                E("The projectile is not moving upward, so its highest point is where it starts (t = 0).");
                L("calculation", "t_{\\text{peak}} = 0" + unitL);
            }
        } else if (k == "maxHeight") {
            if (vy0 > 0.0) {
                const std::string rise = format(vy0 * vy0 / (2.0 * in.g));
                E("At the highest point v_y = 0, so v_y\xC2\xB2 = v_{0y}\xC2\xB2 - 2g(y - y_0) gives how far the projectile rises above its starting height.");
                L("formula", R"L(y_{\max} = y_0 + \frac{v_{0y}^2}{2g})L");
                L("substitution", "y_{\\max} = " + H0 + " + \\frac{(" + VY + ")^2}{2(" + G + ")}");
                L("calculation", "y_{\\max} = " + H0 + " + " + rise + " = " + out_ + unitL);
            } else {
                E("The projectile never rises above its starting point, so the maximum height equals the initial height.");
                L("formula", R"L(y_{\max} = y_0)L");
                L("calculation", "y_{\\max} = " + out_ + unitL);
            }
        } else if (k == "riseAboveLaunch") {
            if (vy0 > 0.0) {
                E("At the highest point v_y = 0, so the rise above the launch point depends only on the initial vertical speed and gravity.");
                L("formula", R"L(\Delta y_{\max} = \frac{v_{0y}^2}{2g})L");
                L("substitution", "\\Delta y_{\\max} = \\frac{(" + VY + ")^2}{2(" + G + ")}");
                L("calculation", "\\Delta y_{\\max} = " + out_ + unitL);
            } else {
                E("The projectile never rises above its launch point, so the rise is zero.");
                L("calculation", "\\Delta y_{\\max} = 0" + unitL);
            }
        } else if (k == "timeOfFlight") {
            const double disc = vy0 * vy0 + 2.0 * in.g * in.h0;
            const std::string root = format(std::sqrt(disc));
            E("The projectile lands when its height reaches zero. Solve y_0 + v_{0y}t - \xC2\xBD g t\xC2\xB2 = 0 for the positive root (a negative time would be before the launch).");
            L("formula", R"L(t_{\text{flight}} = \frac{v_{0y} + \sqrt{v_{0y}^2 + 2 g y_0}}{g})L");
            L("substitution", "t_{\\text{flight}} = \\frac{" + VY + " + \\sqrt{(" + VY + ")^2 + 2(" + G + ")(" + H0 + ")}}{" + G + "}");
            L("calculation", "\\sqrt{" + format(disc) + "} = " + root);
            L("calculation", "t_{\\text{flight}} = \\frac{" + VY + " + " + root + "}{" + G + "} = " + out_ + unitL);
        } else if (k == "range") {
            E("Horizontal velocity is constant, so the horizontal distance is speed multiplied by time in the air.");
            L("formula", R"L(R = v_x \, t_{\text{flight}})L");
            L("substitution", "R = (" + VX + ")(" + T + ")");
            L("calculation", "R = " + format(vx, 4) + " \\times " + format(Tflight, 4) + " = " + out_ + unitL);
        } else if (k == "finalVy") {
            E("Gravity changes the vertical velocity at a steady rate. A negative result means the projectile is moving downward.");
            L("formula", R"L(v_y = v_{0y} - g\, t_{\text{flight}})L");
            L("substitution", "v_y = (" + VY + ") - (" + G + ")(" + T + ")");
            L("calculation", "v_y = " + VY + " - " + format(in.g * Tflight) + " = " + out_ + unitL);
        } else if (k == "finalSpeed") {
            const std::string vy = par(valueOf("finalVy"));
            E("The speed is the magnitude of the velocity vector, found from its horizontal and vertical components.");
            L("formula", R"L(v = \sqrt{v_x^2 + v_y^2})L");
            L("substitution", "v = \\sqrt{(" + VX + ")^2 + (" + vy + ")^2}");
            L("calculation", "v = \\sqrt{" + format(vx * vx + r.finalVy * r.finalVy) + "} = " + out_ + unitL);
        } else if (k == "finalAngle") {
            const std::string vy = format(std::fabs(r.finalVy));
            E("The angle below the horizontal comes from the ratio of the vertical to the horizontal velocity.");
            L("formula", R"L(\theta_f = \tan^{-1}\left(\frac{|v_y|}{v_x}\right))L");
            if (std::fabs(vx) < 1e-9) {
                L("calculation", "v_x = 0 \\;\\Rightarrow\\; \\theta_f = " + out_ + "^\\circ");
            } else {
                L("substitution", "\\theta_f = \\tan^{-1}\\left(\\frac{" + vy + "}{" + VX + "}\\right)");
                L("calculation", "\\theta_f = " + out_ + "^\\circ");
            }
        } else if (k == "speedAtPeak") {
            E("At the highest point the vertical velocity is zero, so the speed equals the horizontal velocity, which never changes.");
            L("formula", R"L(v_{\text{top}} = v_x)L");
            L("calculation", "v_{\\text{top}} = " + out_ + unitL);
        } else if (k == "accelAtPeak") {
            E("Gravity acts during the whole flight, so the acceleration at the highest point is g, directed downward.");
            L("formula", "a_{\\text{top}} = g");
            L("calculation", "a_{\\text{top}} = " + G + unitL + "\\;\\text{(downward)}");
        } else if (k == "timeAtHeightUp" || k == "timeAtHeightDown") {
            const bool up = (k == "timeAtHeightUp");
            const std::string Y = format(v["yTarget"]);
            const std::string root = format(std::sqrt(std::max(0.0, yDisc)));
            if (up) {
                E("The projectile passes through the height y twice: once going up and once coming down. Solve y_0 + v_{0y}t - \xC2\xBD g t\xC2\xB2 = y for t. The smaller root is the time going up and the larger root is the time coming down.");
            }
            L("formula", up ? R"L(t_1 = \frac{v_{0y} - \sqrt{v_{0y}^2 - 2g(y - y_0)}}{g})L"
                            : R"L(t_2 = \frac{v_{0y} + \sqrt{v_{0y}^2 - 2g(y - y_0)}}{g})L");
            L("substitution", std::string(up ? "t_1" : "t_2") + " = \\frac{" + VY + (up ? " - " : " + ") +
                              "\\sqrt{(" + VY + ")^2 - 2(" + G + ")(" + Y + " - " + H0 + ")}}{" + G + "}");
            L("calculation", "\\sqrt{" + format(yDisc) + "} = " + root);
            L("calculation", std::string(up ? "t_1" : "t_2") + " = \\frac{" + VY + (up ? " - " : " + ") + root + "}{" + G + "} = " + out_ + unitL);
        } else if (k == "vyAtHeightUp" || k == "vyAtHeightDown") {
            const bool up = (k == "vyAtHeightUp");
            const double tt = up ? t1 : t2;
            E(up ? "The vertical velocity at the first time follows from v_y = v_{0y} - g t."
                 : "The same equation gives the vertical velocity at the second time. A negative value means the projectile is moving downward.");
            L("formula", up ? R"L(v_{y1} = v_{0y} - g\, t_1)L" : R"L(v_{y2} = v_{0y} - g\, t_2)L");
            const std::string sym = up ? "v_{y1}" : "v_{y2}";
            L("substitution", sym + " = (" + VY + ") - (" + G + ")(" + format(tt) + ")");
            L("calculation", sym + " = " + VY + " - " + format(in.g * tt) + " = " + out_ + unitL);
        } else if (k == "timeAtX") {
            E("The horizontal velocity is constant, so the time to reach a horizontal distance x is x divided by v_x.");
            L("formula", R"L(t_x = \frac{x}{v_x})L");
            L("substitution", "t_x = \\frac{" + format(v["xTarget"]) + "}{" + VX + "}");
            L("calculation", "t_x = " + out_ + unitL);
        } else if (k == "heightAtX") {
            E("Put the time at that distance into the vertical position equation.");
            L("formula", R"L(y = y_0 + v_{0y} t_x - \tfrac{1}{2} g t_x^2)L");
            L("substitution", "y = " + H0 + " + (" + VY + ")(" + format(tX) + ") - \\tfrac{1}{2}(" + G + ")(" + format(tX) + ")^2");
            L("calculation", "y = " + H0 + " + " + format(vy0 * tX) + " - " + format(0.5 * in.g * tX * tX) + " = " + out_ + unitL);
        } else if (k == "vyAtX") {
            E("The vertical velocity at that moment follows from v_y = v_{0y} - g t. A negative value means the projectile is moving downward.");
            L("formula", R"L(v_y = v_{0y} - g\, t_x)L");
            L("substitution", "v_y = (" + VY + ") - (" + G + ")(" + format(tX) + ")");
            L("calculation", "v_y = " + VY + " - " + format(in.g * tX) + " = " + out_ + unitL);
        } else if (k == "heightAtT") {
            E("Put the given time into the vertical position equation.");
            L("formula", R"L(y_T = y_0 + v_{0y} T - \tfrac{1}{2} g T^2)L");
            L("substitution", "y_T = " + H0 + " + (" + VY + ")(" + format(tT) + ") - \\tfrac{1}{2}(" + G + ")(" + format(tT) + ")^2");
            L("calculation", "y_T = " + H0 + " + " + format(vy0 * tT) + " - " + format(0.5 * in.g * tT * tT) + " = " + out_ + unitL);
        } else if (k == "speedAtT") {
            E("First find the vertical velocity at that time, then combine it with the horizontal velocity to get the speed.");
            L("formula", R"L(v_y = v_{0y} - g T)L");
            L("substitution", "v_y = (" + VY + ") - (" + G + ")(" + format(tT) + ")");
            L("calculation", "v_y = " + VY + " - " + format(in.g * tT) + " = " + format(vyT) + "\\,\\text{m/s}");
            L("formula", R"L(v_T = \sqrt{v_x^2 + v_y^2})L");
            L("substitution", "v_T = \\sqrt{(" + VX + ")^2 + (" + par(vyT) + ")^2}");
            L("calculation", "v_T = \\sqrt{" + format(vx * vx + vyT * vyT) + "} = " + out_ + unitL);
        } else if (k == "gPlanet") {
            const std::string ratio = format(v["ratio"]);
            E("For a ball rolling off a table, the time to fall is t = \xE2\x88\x9A(2h/g) and the horizontal distance is D = v t. With the same speed and table height, D is proportional to 1/\xE2\x88\x9Ag, so (D_X / D)\xC2\xB2 = g_earth / g_X.");
            L("formula", R"L(g_X = \frac{g}{(D_X / D)^2})L");
            L("substitution", "g_X = \\frac{" + format(gEarth) + "}{(" + ratio + ")^2}");
            L("calculation", "g_X = \\frac{" + format(gEarth) + "}{" + format(v["ratio"] * v["ratio"]) + "} = " + out_ + unitL);
        } else if (k == "monkeyHeight") {
            E("The gun is aimed straight at the monkey, so the monkey is at the top of a right triangle: the horizontal side is the distance d and the angle at the gun is the departure angle.");
            L("formula", R"L(H = d \tan\alpha_0)L");
            L("substitution", "H = (" + format(v["X"]) + ")\\tan(" + ANG + "^\\circ)");
            L("calculation", "H = " + format(v["X"]) + " \\times " + format(std::tan(a), 4) + " = " + out_ + unitL);
        } else if (k == "timeToMonkey") {
            E("The dart's horizontal velocity is constant, so the time to cover the horizontal distance d is d divided by v_x.");
            L("formula", R"L(t_d = \frac{d}{v_x})L");
            L("substitution", "t_d = \\frac{" + format(v["X"]) + "}{" + VX + "}");
            L("calculation", "t_d = " + out_ + unitL);
        } else if (k == "meetHeight") {
            const std::string drop = format(0.5 * in.g * tMonkey * tMonkey);
            E("The monkey lets go the instant the dart is fired, so both fall freely. After the time t_d each has dropped \xC2\xBD g t_d\xC2\xB2 below the straight line from the gun to the monkey's starting point. The dart was aimed along that line, so they are at the same place.");
            L("formula", R"L(y_{\text{meet}} = H - \tfrac{1}{2} g t_d^2)L");
            L("substitution", "y_{\\text{meet}} = " + format(monkeyH) + " - \\tfrac{1}{2}(" + G + ")(" + format(tMonkey) + ")^2");
            L("calculation", "y_{\\text{meet}} = " + format(monkeyH) + " - " + drop + " = " + format(yMeet) + "\\,\\text{m}");
            if (!meets) {
                E("The result is negative, so the dart and the monkey would both be below the ground: they do not meet in the air. The dart lands " + format(v["X"] - r.range) + " m short of the monkey's position (its range is " + format(r.range) + " m), and the monkey reaches the ground after " + format(tMonkeyFall) + " s.");
            }
        } else if (k == "balloonHeightAtHit") {
            E("The balloon keeps descending at the same speed the whole time, so it drops v_b T while the stone is in the air.");
            L("formula", R"L(y_b = y_0 - v_b T)L");
            L("substitution", "y_b = " + H0 + " - (" + format(v["balloonSpeed"]) + ")(" + T + ")");
            L("calculation", "y_b = " + H0 + " - " + format(v["balloonSpeed"] * Tflight) + " = " + out_ + unitL);
        } else if (k == "distanceFromBasket") {
            E("When the stone lands, it is v_x T away horizontally from the spot directly below where the basket was when the stone was thrown, and the basket is y_b above the ground. The distance between them follows from the Pythagorean theorem.");
            L("formula", R"L(d = \sqrt{(v_x T)^2 + y_b^2})L");
            L("substitution", "d = \\sqrt{((" + VX + ")(" + T + "))^2 + (" + format(balloonYAtHit) + ")^2}");
            L("calculation", "d = \\sqrt{(" + format(vx * Tflight) + ")^2 + (" + format(balloonYAtHit) + ")^2} = " + out_ + unitL);
        } else if (k == "vyInBasketFrame") {
            E("The basket moves downward at v_b, so relative to the basket the stone's vertical velocity is its velocity relative to the ground minus the basket's velocity.");
            L("formula", R"L(v_{y,\text{basket}} = v_y - (-v_b) = v_y + v_b)L");
            L("substitution", "v_{y,\\text{basket}} = " + par(r.finalVy) + " + " + format(v["balloonSpeed"]));
            L("calculation", "v_{y,\\text{basket}} = " + out_ + unitL);
        } else if (k == "distanceFromA") {
            const double run = v["L"] * std::cos(toRad(v["alpha"]));
            E("The distance from point A is the horizontal run of the incline plus the horizontal range of the flight after the rocket leaves it.");
            L("formula", R"L(x_{\text{total}} = L\cos\alpha + R)L");
            L("substitution", "x_{\\text{total}} = (" + format(v["L"]) + ")\\cos(" + format(v["alpha"]) + "^\\circ) + " + format(r.range));
            L("calculation", "x_{\\text{total}} = " + format(run) + " + " + format(r.range) + " = " + out_ + unitL);
        } else if (k == "timeRatio" || k == "heightRatio" || k == "distanceRatio") {
            if (k == "timeRatio") E("For the same jump the launch velocity is the same on both planets. The time in the air is T = 2 v_{0y} / g, so it is inversely proportional to g.");
            else if (k == "heightRatio") E("The maximum height is h = v_{0y}\xC2\xB2 / (2g), so it is inversely proportional to g.");
            else E("The horizontal distance is D = v_0\xC2\xB2 sin 2\xCE\xB8 / g, so it is inversely proportional to g.");
            L("formula", R"L(\frac{\text{Mars}}{\text{earth}} = \frac{g_{\text{earth}}}{g_{\text{Mars}}} = \frac{1}{g_{\text{Mars}} / g_{\text{earth}}})L");
            L("substitution", "\\frac{1}{" + format(v["gRatio"]) + "}");
            L("calculation", "\\frac{1}{" + format(v["gRatio"]) + "} = " + out_);
        }

        if (k == "meetHeight" && !meets) L("answer", d.symbol + " = \\text{they do not meet}");
        else L("answer", d.symbol + " = " + out_ + unitL);
        b.lines.back().text = labelFor(d);
        sol.blocks.push_back(b);
    }

    out.ok = true;
    out.solution = std::move(sol);
    return out;
}

Solution solveProjectile(const physics::ProjectileInput& in,
                         const std::vector<std::string>& find) {
    std::map<std::string, double> values = {
        {"v0", in.v0}, {"angle", in.angleDeg}, {"h0", in.h0}, {"g", in.g}};
    return solve("launch", values, find).solution;
}

}  // namespace solution