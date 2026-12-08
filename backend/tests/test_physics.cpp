#include <cmath>
#include <iostream>
#include <string>

#include "physics.h"
#include "solution.h"

static int failures = 0;

static void check(const std::string& name, double actual, double expected, double tol) {
    if (std::fabs(actual - expected) > tol) {
        std::cout << "FAIL  " << name << ": got " << actual << ", expected " << expected << "\n";
        ++failures;
    } else {
        std::cout << "ok    " << name << " = " << actual << "\n";
    }
}

static void checkBool(const std::string& name, bool actual, bool expected) {
    if (actual != expected) {
        std::cout << "FAIL  " << name << "\n";
        ++failures;
    } else {
        std::cout << "ok    " << name << "\n";
    }
}

int main() {
    using namespace physics;
    std::string err;

    // Case 1: 20 m/s at 30 degrees from the ground, g = 9.80
    {
        ProjectileInput in{20.0, 30.0, 0.0, 9.80};
        auto r = calculate(in);
        check("case1 vx", r.vx, 17.3205, 0.001);
        check("case1 vy0", r.vy0, 10.0, 0.001);
        check("case1 time of flight", r.timeOfFlight, 2.0408, 0.001);
        check("case1 max height", r.maxHeight, 5.1020, 0.001);
        check("case1 range", r.range, 35.350, 0.01);
        check("case1 final speed equals launch speed", r.finalSpeed, 20.0, 0.001);
        check("case1 final angle", r.finalAngleDeg, 30.0, 0.001);
    }

    // Case 2: horizontal launch from 45.0 m at 10.0 m/s
    {
        ProjectileInput in{10.0, 0.0, 45.0, 9.80};
        auto r = calculate(in);
        check("case2 time of flight", r.timeOfFlight, std::sqrt(2 * 45.0 / 9.80), 1e-9);
        check("case2 range", r.range, 10.0 * std::sqrt(2 * 45.0 / 9.80), 1e-9);
        check("case2 max height", r.maxHeight, 45.0, 1e-9);
        check("case2 final vy", r.finalVy, -9.80 * std::sqrt(2 * 45.0 / 9.80), 1e-9);
    }

    // Case 3: straight up at 19.6 m/s, g = 9.80 -> flight 4.00 s, peak 19.6 m
    {
        ProjectileInput in{19.6, 90.0, 0.0, 9.80};
        auto r = calculate(in);
        check("case3 time of flight", r.timeOfFlight, 4.0, 1e-6);
        check("case3 max height", r.maxHeight, 19.6, 1e-6);
        check("case3 range", r.range, 0.0, 1e-6);
    }

    // Case 4: dropped from rest at 19.6 m -> 2.00 s, lands at 19.6 m/s
    {
        ProjectileInput in{0.0, 0.0, 19.6, 9.80};
        auto r = calculate(in);
        check("case4 time of flight", r.timeOfFlight, 2.0, 1e-9);
        check("case4 final speed", r.finalSpeed, 19.6, 1e-9);
    }

    // Case 5: 45 degrees maximizes range from the ground: R = v0^2 / g
    {
        ProjectileInput in{30.0, 45.0, 0.0, 9.80};
        auto r = calculate(in);
        check("case5 range", r.range, 900.0 / 9.80, 1e-6);
    }

    // Case 6: launched downward from a height, energy check
    // final speed^2 = v0^2 + 2 g h0
    {
        ProjectileInput in{12.0, -20.0, 30.0, 9.80};
        auto r = calculate(in);
        check("case6 final speed", r.finalSpeed, std::sqrt(144.0 + 2 * 9.80 * 30.0), 1e-9);
    }

    // Case 7: Moon gravity, same launch gives longer flight
    {
        ProjectileInput earth{20.0, 30.0, 0.0, 9.80};
        ProjectileInput moon{20.0, 30.0, 0.0, 1.62};
        check("case7 moon flight", calculate(moon).timeOfFlight, 2 * 10.0 / 1.62, 1e-9);
        checkBool("case7 moon flies longer", calculate(moon).timeOfFlight > calculate(earth).timeOfFlight, true);
    }

    // Trajectory endpoints
    {
        ProjectileInput in{20.0, 30.0, 5.0, 9.80};
        auto r = calculate(in);
        auto pts = generateTrajectory(in, r, 50);
        check("trajectory first y", pts.front().y, 5.0, 1e-9);
        check("trajectory last y", pts.back().y, 0.0, 1e-9);
        check("trajectory last x", pts.back().x, r.range, 1e-9);
        checkBool("trajectory has 50 points", pts.size() == 50, true);
    }

    // Validation
    checkBool("reject negative speed", validate({-1, 30, 0, 9.8}, err), false);
    checkBool("reject angle > 90", validate({10, 100, 0, 9.8}, err), false);
    checkBool("reject negative height", validate({10, 30, -1, 9.8}, err), false);
    checkBool("reject zero gravity", validate({10, 30, 0, 0}, err), false);
    checkBool("reject no motion", validate({0, 0, 0, 9.8}, err), false);
    checkBool("reject downward launch from ground", validate({10, -10, 0, 9.8}, err), false);
    checkBool("reject NaN", validate({std::nan(""), 30, 0, 9.8}, err), false);
    checkBool("accept normal input", validate({20, 30, 0, 9.8}, err), true);
    checkBool("accept horizontal launch from height", validate({10, 0, 45, 9.8}, err), true);


    // Per-field validation
    {
        auto errs = validateFields({-1, 100, -5, 0});
        checkBool("four bad fields give four errors", errs.size() == 4, true);
        checkBool("valid input gives no errors", validateFields({20, 30, 0, 9.8}).empty(), true);
        checkBool("ground launch downward flagged on angle",
                  validateFields({10, -10, 0, 9.8}).size() == 1 &&
                  validateFields({10, -10, 0, 9.8})[0].field == "angle", true);
    }

    // Generated solution agrees with the solver
    {
        ProjectileInput in{22.0, 35.0, 0.0, 9.80};
        auto sol = solution::solveProjectile(in, {"range", "maxHeight"});
        auto r = calculate(in);
        checkBool("find lists 2 unknowns", sol.find.size() == 2, true);
        // range needs vx and timeOfFlight (and vy0); maxHeight needs vy0
        checkBool("blocks include needed steps", sol.blocks.size() == 5, true);
        double range = 0;
        for (const auto& it : sol.results) if (it.key == "range") range = it.value;
        check("solution range matches solver", range, r.range, 1e-9);
        auto rise = solution::solveProjectile({30.0, 33.0, 15.0, 9.80}, {"riseAboveLaunch"});
        double riseVal = 0;
        for (const auto& it : rise.results) if (it.key == "riseAboveLaunch") riseVal = it.value;
        check("rise above launch point (30 m/s at 33 deg)", riseVal, std::pow(30.0 * std::sin(33.0 * 3.14159265358979323846 / 180.0), 2) / (2 * 9.80), 1e-9);
        check("format 3 sig figs", std::stod(solution::format(18.0213)), 18.0, 1e-9);
        checkBool("format small value", solution::format(0.49487) == "0.495", true);
        checkBool("format large value", solution::format(425.6) == "426", true);
    }

    std::cout << (failures == 0 ? "\nAll tests passed.\n" : "\nSome tests FAILED.\n");
    return failures == 0 ? 0 : 1;
}