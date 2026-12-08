#include "crow.h"
#include "physics.h"
#include "solution.h"

#include <string>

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

int main()
{
    crow::SimpleApp app;

    CROW_ROUTE(app, "/api/health")
    ([]()
    {
        crow::json::wvalue res;
        res["status"] = "ok";
        res["message"] = "ProjectileLab Backend is running!";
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

        if (!body.has("inputs") || body["inputs"].t() != crow::json::type::Object) {
            return errorResponse(400, "Missing field: inputs");
        }
        const auto& inputs = body["inputs"];

        // Collect a message for every field that is missing or not a number.
        physics::ProjectileInput in;
        crow::json::wvalue fieldErrors;
        bool hasFieldErrors = false;
        auto readField = [&](const char* key, double& out, bool required) {
            if (!inputs.has(key)) {
                if (required) {
                    fieldErrors[key] = "This value is required.";
                    hasFieldErrors = true;
                }
                return;
            }
            if (inputs[key].t() != crow::json::type::Number) {
                fieldErrors[key] = "Enter a number.";
                hasFieldErrors = true;
                return;
            }
            out = inputs[key].d();
        };
        readField("v0", in.v0, true);
        readField("angle", in.angleDeg, true);
        readField("h0", in.h0, false);
        readField("g", in.g, false);

        if (!hasFieldErrors) {
            for (const auto& e : physics::validateFields(in)) {
                fieldErrors[e.field] = e.message;
                hasFieldErrors = true;
            }
        }
        if (hasFieldErrors) {
            crow::json::wvalue res;
            res["errors"] = std::move(fieldErrors);
            return crow::response(400, res);
        }

        // Which unknowns the problem asks for (default: all of them).
        std::vector<std::string> find;
        if (body.has("find")) {
            if (body["find"].t() != crow::json::type::List) {
                return errorResponse(400, "Field must be a list: find");
            }
            for (const auto& item : body["find"]) {
                if (item.t() != crow::json::type::String || !solution::isKnownUnknown(item.s())) {
                    return errorResponse(400, "Unknown quantity in find.");
                }
                find.push_back(item.s());
            }
        }
        if (find.empty()) find = solution::allUnknownKeys();

        solution::Solution sol = solution::solveProjectile(in, find);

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
        const auto& r = sol.raw;
        res["plot"]["launch"]["x"] = 0.0;
        res["plot"]["launch"]["y"] = in.h0;
        res["plot"]["peak"]["x"] = r.vx * r.timeToMaxHeight;
        res["plot"]["peak"]["y"] = r.maxHeight;
        res["plot"]["landing"]["x"] = r.range;
        res["plot"]["landing"]["y"] = 0.0;
        res["plot"]["components"]["vx"] = r.vx;
        res["plot"]["components"]["vy0"] = r.vy0;
        res["plot"]["angle"] = in.angleDeg;

        return crow::response(200, res);
    });

    app.port(8080).multithreaded().run();
}