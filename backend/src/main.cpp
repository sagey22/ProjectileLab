#include "crow.h"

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

    app.port(8080).multithreaded().run();
}