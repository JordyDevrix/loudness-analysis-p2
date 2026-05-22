#include "AnalysisController.h"

void AnalysisController::setupRoutes(httplib::Server& svr) {
    constexpr std::string baseRoute = "/api";

    svr.Post(baseRoute + "/analyze", [](const httplib::Request& req, httplib::Response& res) {
        const std::string filepath = req.get_param_value("filepath");
        std::cout << "filepath: " + filepath << std::endl;
        res.set_content("Received file: " + filepath, "text/plain");
    });
}


