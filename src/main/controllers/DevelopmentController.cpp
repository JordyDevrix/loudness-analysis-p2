#include "../dependencies/spring.h"

using namespace SproutBoot;

class DevelopmentController : public RestController
{
public:
    DevelopmentController() : RestController("/v1/dev")
    {
        getMapping("/test", testEndpoint);
        getMapping("/test/:index", testEndPoint2);
    }

    static String testEndpoint()
    {
        Logger::info("Received test request");
        return "Test endpoint is working!";
    }

    static void testEndPoint2(const Request& req)
    {
        if (!req.path_params.contains("index"))
        {
            Logger::error("Missing path parameter: index");
            return;
        }

        const String& indexStr = req.path_params.at("index");
        const int idx = std::stoi(indexStr);

        Logger::info("Received test request with index: " + std::to_string(idx));
    }
};

static DevelopmentController developmentController;
