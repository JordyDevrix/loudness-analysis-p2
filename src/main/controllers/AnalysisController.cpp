#include "../dependencies/spring.h"

using namespace SproutBoot;

class AnalysisController : public RestController
{
public:
    AnalysisController() : RestController("/v1/analysis")
    {
        postMapping("/file", analyzeFilepath);
    }

    static String analyzeFilepath(const Request& req)
    {
        const String& path = req.get_param_value("filepath");
        Logger::debug("Starting analysis for file: " + path);
        return "Analysis result: " + path;
    }
};

static AnalysisController analysisController;
