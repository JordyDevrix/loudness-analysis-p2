#include "HomeController.h"
#include <iostream>

void HomeController::setupRoutes(httplib::Server& svr) {
    constexpr std::string baseRoute = "/api";

    svr.Get(baseRoute + "/", [](const httplib::Request&, httplib::Response& res) {
        std::cout << "got a request" << std::endl;
        res.set_content("Hello world", "text/plain");
    });

    svr.Get(baseRoute + "/users", [](const httplib::Request&, httplib::Response& res) {
        res.set_content("Users list", "text/plain");
    });
}

