#include "solution.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <set>
#include <sstream>

namespace solution {

namespace {

const double PI = 3.14159265358979323846;

struct UnknownDef {
    std::string key;
    std::string label;
    std::string symbol;
    std::string unit;
};

// Canonical order: each quantity only depends on quantities listed before it.
const std::vector<UnknownDef>& defs() {
    static const std::vector<UnknownDef> d = {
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
    };
    return d;
}

std::vector<std::string> dependencies(const std::string& key) {
    if (key == "timeToMaxHeight") return {"vy0"};
    if (key == "maxHeight") return {"vy0"};
    if (key == "riseAboveLaunch") return {"vy0"};
    if (key == "timeOfFlight") return {"vy0"};
    if (key == "range") return {"vx", "timeOfFlight"};
    if (key == "finalVy") return {"vy0", "timeOfFlight"};
    if (key == "finalSpeed") return {"vx", "finalVy"};
    if (key == "finalAngle") return {"vx", "finalVy"};
    return {};
}

double clean(double x) { return std::fabs(x) < 1e-9 ? 0.0 : x; }

std::string par(double x, int sig = 3) {  // wraps negative numbers in parentheses
    std::string s = format(x, sig);
    return x < 0 ? "(" + s + ")" : s;
}

std::string unitLatex(const std::string& unit) {
    if (unit == "degrees") return "^\\circ";
    if (unit == "m/s^2") return "\\,\\text{m/s}^2";
    return "\\,\\text{" + unit + "}";
}

}  // namespace

std::string format(double value, int sig) {
    if (std::fabs(value) < 1e-9) return "0";
    int magnitude = static_cast<int>(std::floor(std::log10(std::fabs(value))));
    int decimals = std::max(0, sig - 1 - magnitude);
    decimals = std::min(decimals, 10);
    std::ostringstream out;
    out << std::fixed << std::setprecision(decimals) << value;
    return out.str();
}

std::vector<std::string> allUnknownKeys() {
    std::vector<std::string> keys;
    for (const auto& d : defs()) keys.push_back(d.key);
    return keys;
}

bool isKnownUnknown(const std::string& key) {
    for (const auto& d : defs()) if (d.key == key) return true;
    return false;
}

Solution solveProjectile(const physics::ProjectileInput& in,
                         const std::vector<std::string>& find) {
    Solution sol;
    sol.raw = physics::calculate(in);
    sol.trajectory = physics::generateTrajectory(in, sol.raw, 100);
    const physics::ProjectileResult& r = sol.raw;

    const double a = in.angleDeg * PI / 180.0;
    const double finalAngle = clean(r.finalAngleDeg);

    // Value of every quantity, by key.
    auto valueOf = [&](const std::string& key) -> double {
        if (key == "vx") return clean(r.vx);
        if (key == "vy0") return clean(r.vy0);
        if (key == "timeToMaxHeight") return clean(r.timeToMaxHeight);
        if (key == "maxHeight") return clean(r.maxHeight);
        if (key == "riseAboveLaunch") return clean(r.maxHeight - in.h0);
        if (key == "timeOfFlight") return clean(r.timeOfFlight);
        if (key == "range") return clean(r.range);
        if (key == "finalVy") return clean(r.finalVy);
        if (key == "finalSpeed") return clean(r.finalSpeed);
        return finalAngle;
    };

    auto makeItem = [&](const UnknownDef& d) {
        Item it;
        it.key = d.key; it.label = d.label; it.symbol = d.symbol; it.unit = d.unit;
        it.value = valueOf(d.key);
        it.display = format(it.value);
        return it;
    };

    // Given values
    auto given = [&](const std::string& key, const std::string& label, const std::string& symbol,
                     const std::string& unit, double v) {
        Item it{key, label, symbol, unit, v, format(v)};
        sol.given.push_back(it);
    };
    given("v0", "Initial speed", "v_0", "m/s", in.v0);
    given("angle", "Launch angle", "\\theta", "degrees", in.angleDeg);
    given("h0", "Initial height", "y_0", "m", in.h0);
    given("g", "Gravitational acceleration", "g", "m/s\xC2\xB2", in.g);

    sol.assumptions = {
        "Ideal projectile motion: air resistance is ignored.",
        "The landing level is y = 0, and gravity is constant.",
    };

    // Which unknowns the problem asks for, and which ones are needed along the way.
    std::set<std::string> requested;
    for (const auto& k : find) if (isKnownUnknown(k)) requested.insert(k);
    std::set<std::string> needed = requested;
    bool changed = true;
    while (changed) {
        changed = false;
        for (const auto& k : std::set<std::string>(needed)) {
            for (const auto& dep : dependencies(k)) {
                if (needed.insert(dep).second) changed = true;
            }
        }
    }

    for (const auto& d : defs()) {
        sol.results.push_back(makeItem(d));
        if (requested.count(d.key)) sol.find.push_back(makeItem(d));
    }

    const std::string V0 = format(in.v0), ANG = format(in.angleDeg), H0 = format(in.h0), G = format(in.g);
    const std::string VX = par(valueOf("vx")), VY = par(valueOf("vy0"));
    const std::string T = format(valueOf("timeOfFlight"));

    for (const auto& d : defs()) {
        if (!needed.count(d.key)) continue;

        Block b;
        b.key = d.key;
        b.title = d.label;
        b.requested = requested.count(d.key) > 0;
        const std::string out = format(valueOf(d.key));
        const std::string sym = d.symbol;
        const std::string unitL = unitLatex(d.unit);
        auto line = [&](const std::string& kind, const std::string& latex, const std::string& text = "") {
            b.lines.push_back({kind, latex, text});
        };

        if (d.key == "vx") {
            line("explain", "", "The horizontal component of the launch velocity uses the cosine of the launch angle. It stays constant during the flight.");
            line("formula", "v_x = v_0 \\cos\\theta");
            line("substitution", "v_x = (" + V0 + ")\\cos(" + ANG + "^\\circ)");
            line("calculation", "v_x = " + V0 + " \\times " + format(std::cos(a), 4) + " = " + out + unitL);
        } else if (d.key == "vy0") {
            line("explain", "", "The initial vertical component uses the sine of the launch angle.");
            line("formula", "v_{0y} = v_0 \\sin\\theta");
            line("substitution", "v_{0y} = (" + V0 + ")\\sin(" + ANG + "^\\circ)");
            line("calculation", "v_{0y} = " + V0 + " \\times " + par(std::sin(a), 4) + " = " + out + unitL);
        } else if (d.key == "timeToMaxHeight") {
            if (r.vy0 > 0.0) {
                line("explain", "", "At the highest point the vertical velocity is zero, so v_y = v_{0y} - g t = 0.");
                line("formula", "t_{\\text{peak}} = \\frac{v_{0y}}{g}");
                line("substitution", "t_{\\text{peak}} = \\frac{" + VY + "}{" + G + "}");
                line("calculation", "t_{\\text{peak}} = " + out + unitL);
            } else {
                line("explain", "", "The projectile is not moving upward, so its highest point is where it starts (t = 0).");
                line("calculation", "t_{\\text{peak}} = 0" + unitL);
            }
        } else if (d.key == "maxHeight") {
            if (r.vy0 > 0.0) {
                const std::string rise = format(r.vy0 * r.vy0 / (2.0 * in.g));
                line("explain", "", "At the highest point v_y = 0, so v_y^2 = v_{0y}^2 - 2g(y - y_0) gives how far the projectile rises above its starting height.");
                line("formula", "y_{\\max} = y_0 + \\frac{v_{0y}^2}{2g}");
                line("substitution", "y_{\\max} = " + H0 + " + \\frac{(" + VY + ")^2}{2(" + G + ")}");
                line("calculation", "y_{\\max} = " + H0 + " + " + rise + " = " + out + unitL);
            } else {
                line("explain", "", "The projectile never rises above its starting point, so the maximum height equals the initial height.");
                line("formula", "y_{\\max} = y_0");
                line("calculation", "y_{\\max} = " + out + unitL);
            }
        } else if (d.key == "riseAboveLaunch") {
            if (r.vy0 > 0.0) {
                line("explain", "", "At the highest point v_y = 0, so the rise above the launch point depends only on the initial vertical speed and gravity.");
                line("formula", "\\Delta y_{\\max} = \\frac{v_{0y}^2}{2g}");
                line("substitution", "\\Delta y_{\\max} = \\frac{(" + VY + ")^2}{2(" + G + ")}");
                line("calculation", "\\Delta y_{\\max} = " + out + unitL);
            } else {
                line("explain", "", "The projectile never rises above its launch point, so the rise is zero.");
                line("calculation", "\\Delta y_{\\max} = 0" + unitL);
            }
        } else if (d.key == "timeOfFlight") {
            const double disc = r.vy0 * r.vy0 + 2.0 * in.g * in.h0;
            const std::string root = format(std::sqrt(disc));
            line("explain", "", "The projectile lands when its height reaches zero. Solve y_0 + v_{0y}t - \xC2\xBD g t\xC2\xB2 = 0 for the positive root (a negative time would be before the launch).");
            line("formula", "t_{\\text{flight}} = \\frac{v_{0y} + \\sqrt{v_{0y}^2 + 2 g y_0}}{g}");
            line("substitution", "t_{\\text{flight}} = \\frac{" + VY + " + \\sqrt{(" + VY + ")^2 + 2(" + G + ")(" + H0 + ")}}{" + G + "}");
            line("calculation", "\\sqrt{" + format(disc) + "} = " + root);
            line("calculation", "t_{\\text{flight}} = \\frac{" + VY + " + " + root + "}{" + G + "} = " + out + unitL);
        } else if (d.key == "range") {
            line("explain", "", "Horizontal velocity is constant, so the horizontal distance is speed multiplied by time in the air.");
            line("formula", "R = v_x \\, t_{\\text{flight}}");
            line("substitution", "R = (" + VX + ")(" + T + ")");
            line("calculation", "R = " + format(valueOf("vx"), 4) + " \\times " + format(valueOf("timeOfFlight"), 4) + " = " + out + unitL);
        } else if (d.key == "finalVy") {
            line("explain", "", "Gravity changes the vertical velocity at a steady rate. A negative result means the projectile is moving downward.");
            line("formula", "v_y = v_{0y} - g\\, t_{\\text{flight}}");
            line("substitution", "v_y = (" + VY + ") - (" + G + ")(" + T + ")");
            line("calculation", "v_y = " + VY + " - " + format(in.g * r.timeOfFlight) + " = " + out + unitL);
        } else if (d.key == "finalSpeed") {
            const std::string vy = par(valueOf("finalVy"));
            line("explain", "", "The speed is the magnitude of the velocity vector, found from its horizontal and vertical components.");
            line("formula", "v = \\sqrt{v_x^2 + v_y^2}");
            line("substitution", "v = \\sqrt{(" + VX + ")^2 + (" + vy + ")^2}");
            line("calculation", "v = \\sqrt{" + format(r.finalVx * r.finalVx + r.finalVy * r.finalVy) + "} = " + out + unitL);
        } else if (d.key == "finalAngle") {
            const std::string vy = format(std::fabs(r.finalVy));
            line("explain", "", "The angle below the horizontal comes from the ratio of the vertical to the horizontal velocity.");
            line("formula", "\\theta_f = \\tan^{-1}\\left(\\frac{|v_y|}{v_x}\\right)");
            if (std::fabs(r.finalVx) < 1e-9) {
                line("calculation", "v_x = 0 \\;\\Rightarrow\\; \\theta_f = " + out + "^\\circ");
            } else {
                line("substitution", "\\theta_f = \\tan^{-1}\\left(\\frac{" + vy + "}{" + VX + "}\\right)");
                line("calculation", "\\theta_f = " + out + "^\\circ");
            }
        }

        line("answer", sym + " = " + out + unitL, d.label);
        sol.blocks.push_back(b);
    }
    return sol;
}

}  // namespace solution