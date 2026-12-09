#include <cmath>
#include <iostream>
#include <map>
#include <string>

#include "database.h"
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

    // ---- Textbook problems, solved through solution::solve (book answers where the key has them)
    {
        auto get = [](const solution::SolveOutcome& o, const std::string& key) {
            for (const auto& it : o.solution.results) if (it.key == key) return it;
            return solution::Item{};
        };
        auto disp = [&](const std::string& name, const solution::SolveOutcome& o, const std::string& key, const std::string& expected) {
            std::string actual = get(o, key).display;
            checkBool(name + " = " + expected + " (got " + actual + ")", actual == expected, true);
        };
        auto go = [](const std::string& mode, std::map<std::string, double> v, std::vector<std::string> find = {}) {
            return solution::solve(mode, v, find);
        };

        auto p39 = go("flightTime", {{"v0", 1.10}, {"angle", 0}, {"T", 0.350}});
        checkBool("3.9 solves", p39.ok, true);
        disp("3.9 height", p39, "launchHeight", "0.600");
        disp("3.9 range", p39, "range", "0.385");
        disp("3.9 vy", p39, "finalVy", "-3.43");
        disp("3.9 speed", p39, "finalSpeed", "3.60");
        disp("3.9 angle", p39, "finalAngle", "72.2");

        auto p310 = go("horizontalSpeed", {{"hStart", 9.00}, {"X", 1.75}});
        check("3.10 minimum speed", get(p310, "launchSpeed").value, 1.75 / std::sqrt(2 * 9.00 / 9.8), 1e-9);

        auto p311 = go("flightTime", {{"v0", 0.950}, {"angle", 0}, {"T", 3.50}});
        disp("3.11 range", p311, "range", "3.32");

        auto p312 = go("components", {{"vx", 20.0}, {"vy0", 12.0}});
        check("3.12 time to peak", get(p312, "timeToMaxHeight").value, 12.0 / 9.8, 1e-9);
        check("3.12 height", get(p312, "riseAboveLaunch").value, 144.0 / 19.6, 1e-9);
        check("3.12 flight is twice the rise time", get(p312, "timeOfFlight").value, 2 * 12.0 / 9.8, 1e-9);
        check("3.12 range", get(p312, "range").value, 20.0 * 2 * 12.0 / 9.8, 1e-9);

        auto p313 = go("horizontalSpeed", {{"hStart", 21.3}, {"hEnd", 1.8}, {"X", 61.0}});
        disp("3.13 speed to clear", p313, "launchSpeed", "30.6");
        disp("3.13 landing speed", p313, "finalSpeed", "36.3");

        auto p314 = go("maxHeightAngle", {{"H", 0.587}, {"angle", 58.0}});
        disp("3.14 takeoff speed", p314, "launchSpeed", "4.00");
        disp("3.14 range", p314, "range", "1.47");

        auto p317 = go("launch", {{"v0", 30.0}, {"angle", 36.9}, {"h0", 0}, {"yTarget", 10.0}});
        // The book prints 0.683 s; the exact value is 0.6820 s (the key rounds an intermediate step).
        check("3.17 t1 (book: 0.683 s)", get(p317, "timeAtHeightUp").value, 0.683, 0.0015);
        disp("3.17 t2", p317, "timeAtHeightDown", "2.99");
        disp("3.17 vx", p317, "vx", "24.0");
        disp("3.17 vy1", p317, "vyAtHeightUp", "11.3");
        disp("3.17 vy2", p317, "vyAtHeightDown", "-11.3");
        disp("3.17 return speed", p317, "finalSpeed", "30.0");
        disp("3.17 return angle", p317, "finalAngle", "36.9");

        auto p318 = go("flightTime", {{"v0", 12.0}, {"angle", 51.0}, {"T", 2.08}});
        check("3.18 release height", get(p318, "launchHeight").value,
              0.5 * 9.8 * 2.08 * 2.08 - 12.0 * std::sin(51.0 * 3.14159265358979323846 / 180.0) * 2.08, 1e-9);
        check("3.18 range", get(p318, "range").value, 12.0 * std::cos(51.0 * 3.14159265358979323846 / 180.0) * 2.08, 1e-9);

        auto p319 = go("launch", {{"v0", 6.4}, {"angle", 60.0}, {"h0", 0}, {"xTarget", 2.1}});
        check("3.19 shelf height (book: 1.5 m)", get(p319, "heightAtX").value, 1.5, 0.05);
        check("3.19 vertical velocity (book: -0.89 m/s)", get(p319, "vyAtX").value, -0.89, 0.005);

        auto p322 = go("angleFromDistanceTime", {{"v0", 25.0}, {"X", 45.0}, {"T", 3.00}});
        disp("3.22 angle", p322, "launchAngle", "53.1");
        disp("3.22 speed at top", p322, "speedAtPeak", "15.0");
        disp("3.22 acceleration at top", p322, "accelAtPeak", "9.80");
        disp("3.22 height at building", p322, "heightAtT", "15.9");
        disp("3.22 speed at building", p322, "speedAtT", "17.7");

        // Errors
        auto tooShort = go("flightTime", {{"v0", 1.0}, {"angle", 0}, {"T", 0}});
        checkBool("zero time rejected", !tooShort.ok && tooShort.errors.size() == 1 && tooShort.errors[0].field == "T", true);
        auto negH = go("flightTime", {{"v0", 20.0}, {"angle", 60.0}, {"T", 1.0}});
        checkBool("time too short rejected", !negH.ok && negH.errors[0].field == "T", true);
        auto farX = go("launch", {{"v0", 6.4}, {"angle", 60.0}, {"xTarget", 50.0}});
        checkBool("distance past the range rejected", !farX.ok && farX.errors[0].field == "xTarget", true);
        auto highY = go("launch", {{"v0", 10.0}, {"angle", 30.0}, {"yTarget", 50.0}});
        checkBool("unreachable height rejected", !highY.ok && highY.errors[0].field == "yTarget", true);
        auto slow = go("angleFromDistanceTime", {{"v0", 5.0}, {"X", 45.0}, {"T", 3.0}});
        checkBool("too-slow speed rejected", !slow.ok && slow.errors[0].field == "v0", true);
        auto extra = go("launch", {{"v0", 10.0}, {"angle", 30.0}, {"bogus", 1.0}});
        checkBool("unused input rejected", !extra.ok && extra.errors[0].field == "bogus", true);
        auto missing = go("launch", {{"v0", 10.0}});
        checkBool("missing input rejected", !missing.ok && missing.errors[0].field == "angle", true);
        auto badFind = go("launch", {{"v0", 10.0}, {"angle", 30.0}}, {"timeAtX"});
        checkBool("quantity without its input rejected", !badFind.ok && !badFind.error.empty(), true);
        auto badMode = go("nope", {});
        checkBool("unknown mode rejected", !badMode.ok && !badMode.error.empty(), true);
        auto noLand = go("horizontalSpeed", {{"hStart", 5.0}, {"hEnd", 5.0}, {"X", 3.0}});
        checkBool("landing not below start rejected", !noLand.ok && noLand.errors[0].field == "hEnd", true);
    }

    // ---- The six special problems (book answers where the key has them)
    {
        auto get = [](const solution::SolveOutcome& o, const std::string& key) {
            for (const auto& it : o.solution.results) if (it.key == key) return it;
            return solution::Item{};
        };
        auto disp = [&](const std::string& name, const solution::SolveOutcome& o, const std::string& key, const std::string& expected) {
            std::string actual = get(o, key).display;
            checkBool(name + " = " + expected + " (got " + actual + ")", actual == expected, true);
        };
        auto go = [](const std::string& mode, std::map<std::string, double> v, std::vector<std::string> find = {}) {
            return solution::solve(mode, v, find);
        };

        // 3.15: exact value 9.80 / 2.76^2 = 1.2865 (the book key prints 1.28)
        auto p315 = go("rangeRatio", {{"ratio", 2.76}});
        check("3.15 gravity on Planet X", get(p315, "gPlanet").value, 9.8 / (2.76 * 2.76), 1e-9);
        check("3.15 stays within 1% of the book value 1.28", get(p315, "gPlanet").value, 1.28, 0.013);
        checkBool("3.15 draws the earth path too", p315.ok && p315.solution.extras.size() == 1, true);

        // 3.20: dart and monkey at 12.0, 8.0 and 4.0 m/s
        auto m12 = go("monkeyDart", {{"v0", 12.0}, {"angle", 42.0}, {"X", 3.0}});
        auto m8 = go("monkeyDart", {{"v0", 8.0}, {"angle", 42.0}, {"X", 3.0}});
        auto m4 = go("monkeyDart", {{"v0", 4.0}, {"angle", 42.0}, {"X", 3.0}});
        const double H = 3.0 * std::tan(42.0 * 3.14159265358979323846 / 180.0);
        check("3.20 monkey height", get(m12, "monkeyHeight").value, H, 1e-9);
        disp("3.20 meeting height at 12.0 m/s", m12, "meetHeight", "2.15");
        disp("3.20 meeting height at 8.0 m/s", m8, "meetHeight", "1.45");
        disp("3.20 no meeting at 4.0 m/s", m4, "meetHeight", "they do not meet");
        checkBool("3.20 monkey path is drawn", m12.solution.extras.size() == 1, true);
        checkBool("3.20 dart path stops at the meeting point", m12.solution.trajectory.back().x > 2.99 && m12.solution.trajectory.back().x < 3.01, true);

        // 3.23: balloon and basket (book: 296 m, 176 m, 198 m, vx 15.0, vy -58.8 and -78.8)
        auto p323 = go("balloonStone", {{"balloonSpeed", 20.0}, {"vRel", 15.0}, {"T", 6.0}});
        disp("3.23 balloon height at throw", p323, "launchHeight", "296");
        disp("3.23 balloon height at landing", p323, "balloonHeightAtHit", "176");
        disp("3.23 distance from the basket", p323, "distanceFromBasket", "198");
        disp("3.23 horizontal velocity", p323, "vx", "15.0");
        disp("3.23 ground-frame vertical velocity", p323, "finalVy", "-78.8");
        disp("3.23 basket-frame vertical velocity", p323, "vyInBasketFrame", "-58.8");

        // 3.47: rocket on an incline (book: 123 m and 280 m)
        auto p347 = go("inclineLaunch", {{"L", 200.0}, {"a", 1.25}, {"alpha", 35.0}});
        disp("3.47 maximum height", p347, "maxHeight", "123");
        disp("3.47 range beyond A", p347, "distanceFromA", "280");
        check("3.47 speed leaving the incline", get(p347, "launchSpeed").value, std::sqrt(2 * 1.25 * 200.0), 1e-9);

        // 3.48: Mars scaling, 1 / 0.379 = 2.64 for time, height and distance
        auto p348 = go("gravityScaling", {{"gRatio", 0.379}});
        disp("3.48 time ratio", p348, "timeRatio", "2.64");
        disp("3.48 height ratio", p348, "heightRatio", "2.64");
        disp("3.48 distance ratio", p348, "distanceRatio", "2.64");
        // the plotted jumps really do differ by that factor
        check("3.48 plotted range ratio", p348.solution.raw.range / (8.0 * 8.0 * std::sin(60.0 * 3.14159265358979323846 / 180.0) / 9.8), 1.0 / 0.379, 1e-9);

        // 3.49: dynamite (book: 22 m/s)
        auto p349 = go("maxRangeSpeed", {{"Rmax", 50.0}});
        check("3.49 debris speed", get(p349, "launchSpeed").value, std::sqrt(9.8 * 50.0), 1e-9);
        check("3.49 rounds to the book's 22 m/s", get(p349, "launchSpeed").value, 22.0, 0.5);

        // Errors
        checkBool("ratio must be positive", !go("rangeRatio", {{"ratio", 0}}).ok, true);
        checkBool("dart angle 90 rejected", !go("monkeyDart", {{"v0", 10.0}, {"angle", 90.0}, {"X", 3.0}}).ok, true);
        checkBool("zero incline length rejected", !go("inclineLaunch", {{"L", 0}, {"a", 1.25}, {"alpha", 35.0}}).ok, true);
        checkBool("find not available in this mode rejected", !go("maxRangeSpeed", {{"Rmax", 50.0}}, {"gPlanet"}).ok, true);
    }

    // ---- Database (in memory, so nothing is written to disk)
    {
        db::Database store;
        std::string err;
        checkBool("database opens", store.open(":memory:", err), true);

        db::ProblemRow a;
        a.code = "3.16"; a.number = 16; a.title = "Shell"; a.level = "Beginner"; a.ready = true;
        a.defaultsJson = "{\"v0\":50}";
        db::ProblemRow b;
        b.code = "3.2"; b.number = 2; b.title = "Problem 3.2";
        checkBool("add problems", store.upsertProblem(a, err) && store.upsertProblem(b, err), true);

        auto rows = store.listProblems();
        checkBool("list is ordered by number", rows.size() == 2 && rows[0].code == "3.2" && rows[1].code == "3.16", true);
        checkBool("ready flag stored", rows[1].ready && !rows[0].ready, true);
        checkBool("json text round trips", rows[1].defaultsJson == "{\"v0\":50}", true);

        // Updating text keeps progress.
        db::AttemptResult r;
        checkBool("first attempt (changed values)", store.recordAttempt("3.16", "{}", false, r, err), true);
        checkBool("attempt counted, not completed", r.attempts == 1 && !r.completed && !r.newlyCompleted, true);
        checkBool("original attempt", store.recordAttempt("3.16", "{}", true, r, err), true);
        checkBool("now completed (newly)", r.attempts == 2 && r.completed && r.newlyCompleted, true);
        checkBool("another original attempt", store.recordAttempt("3.16", "{}", true, r, err), true);
        checkBool("stays completed, not newly", r.attempts == 3 && r.completed && !r.newlyCompleted, true);
        checkBool("changed values never un-complete", store.recordAttempt("3.16", "{}", false, r, err) && r.completed && r.attempts == 4, true);

        a.title = "Shell Fired From Level Ground";
        checkBool("update problem text", store.upsertProblem(a, err), true);
        db::ProblemRow got;
        checkBool("progress survives an update", store.getProblem("3.16", got) && got.completed && got.attempts == 4 &&
                  got.title == "Shell Fired From Level Ground", true);
        checkBool("unknown problem not found", !store.getProblem("9.99", got), true);
        checkBool("attempt on unknown problem fails", !store.recordAttempt("9.99", "{}", true, r, err), true);

        auto prog = store.progress();
        checkBool("progress totals", prog.total == 2 && prog.completed == 1 && prog.attempts == 4, true);

        checkBool("reset works", store.resetProgress(err), true);
        prog = store.progress();
        checkBool("reset clears progress but keeps problems", prog.total == 2 && prog.completed == 0 && prog.attempts == 0, true);
    }

    std::cout << (failures == 0 ? "\nAll tests passed.\n" : "\nSome tests FAILED.\n");
    return failures == 0 ? 0 : 1;
}