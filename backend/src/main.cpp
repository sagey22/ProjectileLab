#define _CRT_SECURE_NO_WARNINGS  // lets MSVC accept std::getenv without a warning

#include "crow.h"
#include "database.h"
#include "physics.h"
#include "solution.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>

// Windows headers define DELETE as a number, which would break crow::HTTPMethod::DELETE below.
#ifdef DELETE
#undef DELETE
#endif

#include <map>
#include <string>
#include <vector>

// Reads a required numeric field from the JSON body.
// Returns false and fills `error` if the field is missing or not a number.
static bool readNumber(const crow::json::rvalue& body, const char* key,
                       double& out, std::string& error)
{
    if (!body.has(key)) {
        error = std::string("Missing field: ") + key;
        return false;
    }
    if (body[key].t() != crow::json::type::Number) {
        error = std::string("Field must be a number: ") + key;
        return false;
    }
    out = body[key].d();
    return true;
}

static crow::response errorResponse(int code, const std::string& message)
{
    crow::json::wvalue res;
    res["error"] = message;
    return crow::response(code, res);
}

// ---------------------------------------------------------------- database helpers

static db::Database database;

// Turns JSON text that is stored in the database back into real JSON for a response.
static crow::json::wvalue embedJson(const std::string& text)
{
    auto parsed = crow::json::load(text);
    if (!parsed) return crow::json::wvalue();
    return crow::json::wvalue(parsed);
}

// Finds the "database" folder of the project. The server may be started from
// ProjectileLab/, ProjectileLab/backend/ or ProjectileLab/backend/build/Release/.
static std::string findDatabaseDir()
{
    namespace fs = std::filesystem;
    if (const char* env = std::getenv("PROJECTILELAB_DB_DIR")) return env;
    for (const char* candidate : {"database", "../database", "../../database", "../../../database"}) {
        if (fs::is_directory(candidate)) return fs::absolute(candidate).lexically_normal().string();
    }
    return "";
}

static std::string jsonText(const crow::json::rvalue& v, const char* key)
{
    if (!v.has(key) || v[key].t() != crow::json::type::String) return "";
    return v[key].s();
}

static std::string jsonDump(const crow::json::rvalue& v, const char* key, const std::string& fallback)
{
    if (!v.has(key)) return fallback;
    return crow::json::wvalue(v[key]).dump();
}

// Reads database/seed/problems.json and adds or updates every problem in it.
// Progress is kept, so new problems can be added later without losing anything.
// Returns the number of problems loaded, or -1 if the file could not be read.
static int loadSeed(const std::string& path)
{
    std::ifstream file(path, std::ios::binary);
    if (!file) return -1;
    std::stringstream buffer;
    buffer << file.rdbuf();
    auto seed = crow::json::load(buffer.str());
    if (!seed || !seed.has("problems")) return -1;

    int count = 0;
    for (const auto& item : seed["problems"]) {
        db::ProblemRow p;
        p.code = jsonText(item, "code");
        if (p.code.empty()) continue;
        p.number = item.has("number") ? static_cast<int>(item["number"].d()) : 0;
        p.title = jsonText(item, "title");
        p.level = jsonText(item, "level");
        p.category = jsonText(item, "category");
        p.type = jsonText(item, "type");
        p.mode = jsonText(item, "mode");
        p.ready = item.has("ready") && item["ready"].t() == crow::json::type::True;
        p.summary = jsonText(item, "summary");
        p.note = jsonText(item, "note");
        p.bookText = jsonText(item, "bookText");
        p.fieldsJson = jsonDump(item, "fields", "[]");
        p.defaultsJson = jsonDump(item, "defaults", "{}");
        p.asksJson = jsonDump(item, "asks", "[]");
        p.findJson = jsonDump(item, "find", "[]");
        std::string error;
        if (database.upsertProblem(p, error)) {
            ++count;
        } else {
            CROW_LOG_ERROR << "Could not save problem " << p.code << ": " << error;
        }
    }
    return count;
}

// True when every input equals the problem's original value, which is what completes a problem.
static bool usesOriginalValues(const std::string& defaultsJson, const std::map<std::string, double>& values)
{
    auto defaults = crow::json::load(defaultsJson);
    if (!defaults) return false;
    bool any = false;
    for (const auto& item : defaults) {
        any = true;
        auto found = values.find(item.key());
        if (found == values.end()) return false;
        const double wanted = item.d();
        if (std::fabs(found->second - wanted) > 1e-9 * std::max(1.0, std::fabs(wanted))) return false;
    }
    return any;
}

int main()
{
    // Open the database and load the problem library.
    {
        const std::string dir = findDatabaseDir();
        const std::string dbPath = dir.empty() ? "projectiles.db"
                                               : (std::filesystem::path(dir) / "projectiles.db").string();
        std::string error;
        if (!database.open(dbPath, error)) {
            CROW_LOG_ERROR << "Could not open the database " << dbPath << ": " << error;
            return 1;
        }
        CROW_LOG_INFO << "Database: " << dbPath;
        const std::string seedPath = dir.empty() ? "seed/problems.json"
                                                 : (std::filesystem::path(dir) / "seed" / "problems.json").string();
        const int loaded = loadSeed(seedPath);
        if (loaded < 0) {
            CROW_LOG_WARNING << "Could not read the problem file " << seedPath << " (existing problems are kept).";
        } else {
            CROW_LOG_INFO << "Loaded " << loaded << " problems from " << seedPath;
        }
    }

    crow::SimpleApp app;

    CROW_ROUTE(app, "/api/health")
    ([]()
    {
        crow::json::wvalue res;
        res["status"] = "ok";
        res["message"] = "ProjectileLab Backend is running!";
        return crow::response(200, res);
    });

    // GET /api/problems : the list for the dashboard, with each problem's progress.
    CROW_ROUTE(app, "/api/problems")
    ([]()
    {
        crow::json::wvalue res;
        res["problems"] = crow::json::wvalue::list();
        const auto rows = database.listProblems();
        for (size_t i = 0; i < rows.size(); ++i) {
            res["problems"][i]["code"] = rows[i].code;
            res["problems"][i]["number"] = rows[i].number;
            res["problems"][i]["title"] = rows[i].title;
            res["problems"][i]["level"] = rows[i].level;
            res["problems"][i]["category"] = rows[i].category;
            res["problems"][i]["ready"] = rows[i].ready;
            res["problems"][i]["attempts"] = rows[i].attempts;
            res["problems"][i]["completed"] = rows[i].completed;
        }
        return crow::response(200, res);
    });

    // GET /api/problems/<code> : everything the problem page needs.
    CROW_ROUTE(app, "/api/problems/<string>")
    ([](const std::string& code)
    {
        db::ProblemRow p;
        if (!database.getProblem(code, p)) return errorResponse(404, "Problem not found: " + code);
        crow::json::wvalue res;
        res["code"] = p.code;
        res["number"] = p.number;
        res["title"] = p.title;
        res["level"] = p.level;
        res["category"] = p.category;
        res["type"] = p.type;
        res["mode"] = p.mode;
        res["ready"] = p.ready;
        res["summary"] = p.summary;
        res["note"] = p.note;
        res["bookText"] = p.bookText;
        res["fields"] = embedJson(p.fieldsJson);
        res["defaults"] = embedJson(p.defaultsJson);
        res["asks"] = embedJson(p.asksJson);
        res["find"] = embedJson(p.findJson);
        res["attempts"] = p.attempts;
        res["completed"] = p.completed;
        return crow::response(200, res);
    });

    // GET /api/progress : totals for the dashboard and the Progress page.
    // DELETE /api/progress : reset all progress (the problems themselves are kept).
    CROW_ROUTE(app, "/api/progress").methods(crow::HTTPMethod::GET, crow::HTTPMethod::DELETE)
    ([](const crow::request& req)
    {
        if (req.method == crow::HTTPMethod::DELETE) {
            std::string error;
            if (!database.resetProgress(error)) return errorResponse(500, "Could not reset progress: " + error);
        }
        const db::Progress prog = database.progress();
        crow::json::wvalue res;
        res["total"] = prog.total;
        res["completed"] = prog.completed;
        res["remaining"] = prog.total - prog.completed;
        res["attempts"] = prog.attempts;
        res["percent"] = prog.total > 0 ? 100.0 * prog.completed / prog.total : 0.0;
        res["problems"] = crow::json::wvalue::list();
        const auto rows = database.listProblems();
        for (size_t i = 0; i < rows.size(); ++i) {
            res["problems"][i]["code"] = rows[i].code;
            res["problems"][i]["title"] = rows[i].title;
            res["problems"][i]["ready"] = rows[i].ready;
            res["problems"][i]["attempts"] = rows[i].attempts;
            res["problems"][i]["completed"] = rows[i].completed;
        }
        return crow::response(200, res);
    });

    // POST /api/calculate
    // Body: { "v0": 20, "angle": 30, "h0": 0, "g": 9.8 }
    // "h0" and "g" are optional (defaults: 0 m and 9.80 m/s^2).
    CROW_ROUTE(app, "/api/calculate").methods(crow::HTTPMethod::POST)
    ([](const crow::request& req)
    {
        auto body = crow::json::load(req.body);
        if (!body) {
            return errorResponse(400, "Request body must be valid JSON.");
        }

        physics::ProjectileInput in;
        std::string error;

        if (!readNumber(body, "v0", in.v0, error)) return errorResponse(400, error);
        if (!readNumber(body, "angle", in.angleDeg, error)) return errorResponse(400, error);
        if (body.has("h0") && !readNumber(body, "h0", in.h0, error)) return errorResponse(400, error);
        if (body.has("g") && !readNumber(body, "g", in.g, error)) return errorResponse(400, error);

        if (!physics::validate(in, error)) {
            return errorResponse(400, error);
        }

        physics::ProjectileResult r = physics::calculate(in);

        crow::json::wvalue res;

        res["input"]["v0"] = in.v0;
        res["input"]["angle"] = in.angleDeg;
        res["input"]["h0"] = in.h0;
        res["input"]["g"] = in.g;

        res["components"]["vx"] = r.vx;
        res["components"]["vy0"] = r.vy0;

        res["results"]["timeOfFlight"] = r.timeOfFlight;
        res["results"]["timeToMaxHeight"] = r.timeToMaxHeight;
        res["results"]["maxHeight"] = r.maxHeight;
        res["results"]["range"] = r.range;

        res["landing"]["x"] = r.landingX;
        res["landing"]["y"] = r.landingY;

        res["finalVelocity"]["vx"] = r.finalVx;
        res["finalVelocity"]["vy"] = r.finalVy;
        res["finalVelocity"]["speed"] = r.finalSpeed;
        res["finalVelocity"]["angleBelowHorizontal"] = r.finalAngleDeg;

        std::vector<physics::TrajectoryPoint> pts = physics::generateTrajectory(in, r, 100);
        for (size_t i = 0; i < pts.size(); ++i) {
            res["trajectory"][i]["t"] = pts[i].t;
            res["trajectory"][i]["x"] = pts[i].x;
            res["trajectory"][i]["y"] = pts[i].y;
        }

        return crow::response(200, res);
    });


    // POST /api/solve
    // Body: { "type": "projectile",
    //         "inputs": { "v0": 30, "angle": 36.9, "h0": 0, "g": 9.8 },
    //         "find": ["range", "maxHeight"] }
    // Returns the answers, a step-by-step solution, and plot data in one response.
    CROW_ROUTE(app, "/api/solve").methods(crow::HTTPMethod::POST)
    ([](const crow::request& req)
    {
        auto body = crow::json::load(req.body);
        if (!body) {
            return errorResponse(400, "Request body must be valid JSON.");
        }

        std::string type = "projectile";
        if (body.has("type")) {
            if (body["type"].t() != crow::json::type::String) {
                return errorResponse(400, "Field must be text: type");
            }
            type = body["type"].s();
        }
        if (type != "projectile") {
            return errorResponse(400, "Unsupported problem type: " + type);
        }

        // The problem page sends the problem's code so the attempt can be saved.
        std::string problemCode;
        db::ProblemRow problem;
        if (body.has("problem")) {
            if (body["problem"].t() != crow::json::type::String) {
                return errorResponse(400, "Field must be text: problem");
            }
            problemCode = body["problem"].s();
            if (!database.getProblem(problemCode, problem)) {
                return errorResponse(404, "Problem not found: " + problemCode);
            }
        }

        std::string mode = "launch";
        if (body.has("mode")) {
            if (body["mode"].t() != crow::json::type::String) {
                return errorResponse(400, "Field must be text: mode");
            }
            mode = body["mode"].s();
        }

        if (!body.has("inputs") || body["inputs"].t() != crow::json::type::Object) {
            return errorResponse(400, "Missing field: inputs");
        }

        // Every input must be a number. The ranges are checked by the solver.
        std::map<std::string, double> values;
        crow::json::wvalue fieldErrors;
        bool hasFieldErrors = false;
        for (const auto& item : body["inputs"]) {
            if (item.t() != crow::json::type::Number) {
                fieldErrors[item.key()] = "Enter a number.";
                hasFieldErrors = true;
            } else {
                values[item.key()] = item.d();
            }
        }
        if (hasFieldErrors) {
            crow::json::wvalue res;
            res["errors"] = std::move(fieldErrors);
            return crow::response(400, res);
        }

        // Which unknowns the problem asks for (empty = everything available).
        std::vector<std::string> find;
        if (body.has("find")) {
            if (body["find"].t() != crow::json::type::List) {
                return errorResponse(400, "Field must be a list: find");
            }
            for (const auto& item : body["find"]) {
                if (item.t() != crow::json::type::String) {
                    return errorResponse(400, "Each item in find must be text.");
                }
                find.push_back(item.s());
            }
        }

        solution::SolveOutcome outcome = solution::solve(mode, values, find);
        if (!outcome.ok) {
            if (outcome.errors.empty()) {
                return errorResponse(400, outcome.error);
            }
            crow::json::wvalue res;
            for (const auto& e : outcome.errors) res["errors"][e.field] = e.message;
            return crow::response(400, res);
        }
        solution::Solution& sol = outcome.solution;
        const physics::ProjectileInput& in = sol.launch;

        auto writeItems = [](crow::json::wvalue& target, const std::vector<solution::Item>& items) {
            for (size_t i = 0; i < items.size(); ++i) {
                target[i]["key"] = items[i].key;
                target[i]["label"] = items[i].label;
                target[i]["symbol"] = items[i].symbol;
                target[i]["unit"] = items[i].unit;
                target[i]["value"] = items[i].value;
                target[i]["display"] = items[i].display;
            }
        };

        crow::json::wvalue res;
        res["type"] = type;
        res["mode"] = sol.mode;

        for (size_t i = 0; i < sol.assumptions.size(); ++i) res["assumptions"][i] = sol.assumptions[i];
        writeItems(res["given"], sol.given);
        writeItems(res["find"], sol.find);

        for (const auto& it : sol.results) {
            res["results"][it.key]["value"] = it.value;
            res["results"][it.key]["display"] = it.display;
            res["results"][it.key]["unit"] = it.unit;
            res["results"][it.key]["label"] = it.label;
        }

        for (size_t i = 0; i < sol.blocks.size(); ++i) {
            const auto& b = sol.blocks[i];
            res["blocks"][i]["key"] = b.key;
            res["blocks"][i]["title"] = b.title;
            res["blocks"][i]["requested"] = b.requested;
            for (size_t j = 0; j < b.lines.size(); ++j) {
                res["blocks"][i]["lines"][j]["kind"] = b.lines[j].kind;
                res["blocks"][i]["lines"][j]["latex"] = b.lines[j].latex;
                res["blocks"][i]["lines"][j]["text"] = b.lines[j].text;
            }
        }

        // Plot data: the path, key points, and the launch velocity components.
        for (size_t i = 0; i < sol.trajectory.size(); ++i) {
            res["plot"]["x"][i] = sol.trajectory[i].x;
            res["plot"]["y"][i] = sol.trajectory[i].y;
            res["plot"]["t"][i] = sol.trajectory[i].t;
        }
        for (size_t i = 0; i < sol.marks.size(); ++i) {
            res["plot"]["marks"][i]["label"] = sol.marks[i].label;
            res["plot"]["marks"][i]["x"] = sol.marks[i].x;
            res["plot"]["marks"][i]["y"] = sol.marks[i].y;
        }
        const auto& r = sol.raw;
        res["plot"]["launch"]["x"] = 0.0;
        res["plot"]["launch"]["y"] = in.h0;
        res["plot"]["peak"]["x"] = r.vx * r.timeToMaxHeight;
        res["plot"]["peak"]["y"] = r.maxHeight;
        res["plot"]["landing"]["x"] = sol.trajectory.back().x;
        res["plot"]["landing"]["y"] = sol.trajectory.back().y;
        res["plot"]["showPeak"] = sol.showPeak;
        res["plot"]["endLabel"] = sol.endLabel;
        res["plot"]["mainLabel"] = sol.mainLabel;
        for (size_t i = 0; i < sol.extras.size(); ++i) {
            res["plot"]["extras"][i]["label"] = sol.extras[i].label;
            for (size_t j = 0; j < sol.extras[i].x.size(); ++j) {
                res["plot"]["extras"][i]["x"][j] = sol.extras[i].x[j];
                res["plot"]["extras"][i]["y"][j] = sol.extras[i].y[j];
            }
        }
        res["plot"]["components"]["vx"] = r.vx;
        res["plot"]["components"]["vy0"] = r.vy0;
        res["plot"]["angle"] = in.angleDeg;

        // Save the attempt. A problem is completed when it is solved with its original values.
        if (!problemCode.empty()) {
            const bool original = usesOriginalValues(problem.defaultsJson, values);
            db::AttemptResult attempt;
            std::string dbError;
            if (database.recordAttempt(problemCode, crow::json::wvalue(body["inputs"]).dump(), original, attempt, dbError)) {
                res["progress"]["code"] = problemCode;
                res["progress"]["attempts"] = attempt.attempts;
                res["progress"]["completed"] = attempt.completed;
                res["progress"]["newlyCompleted"] = attempt.newlyCompleted;
                res["progress"]["original"] = original;
            } else {
                CROW_LOG_ERROR << "Could not save the attempt: " << dbError;
            }
        }

        return crow::response(200, res);
    });

    app.port(8080).multithreaded().run();
}