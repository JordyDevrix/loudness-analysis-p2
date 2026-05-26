#include "../dependencies/spring.h"

using namespace SproutBoot;

class DevelopmentController : public RestController {
public:
    DevelopmentController() : RestController("/v1/dev") {
        getMapping("/test", testEndpoint);
        getMapping("/test/:index", testEndPoint2);
    }

    static String testEndpoint() {
        std::cout << "Received test request" << std::endl;
        return "Test endpoint is working!";
    }

    static void testEndPoint2(const Request& req) {
        if (!req.path_params.contains("index")) {
            std::cout << "Error: 'index' parameter is missing in the request path." << std::endl;
            return;
        }

        const String& indexStr = req.path_params.at("index");
        const int idx = std::stoi(indexStr);

        std::cout << "Received number: " << idx + 32 << std::endl;
    }
};

static DevelopmentController developmentController;
