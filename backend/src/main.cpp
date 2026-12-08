
#include "crow.h"

int main()
{
    crow::SimpleApp app;

    CROW_ROUTE(app, "/api/health")
    ([]()
    {
        return crow::response(200, "ProjectileLab Backend is running!");
    });

    app.port(8080).multithreaded().run();
}
