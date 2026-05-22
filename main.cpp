#include "controllers/AnalysisController.h"
#include "dependencies/httplib.h"
#include "controllers/HomeController.h"

int main() {
    httplib::Server svr;

    // Setup routes from controllers
    HomeController::setupRoutes(svr);
    AnalysisController::setupRoutes(svr);

    svr.listen("localhost", 8080);
}