#include "../dependencies/spring.h"

using namespace SproutBoot;

class AnalysisController : public RestController {
public:
    AnalysisController() : RestController("/v1/analysis") {
        postMapping("/file", analyzeFilepath);
    }

    static String analyzeFilepath(const Request& req) {
        const String &path = req.get_param_value("filepath");
        std::cout << "Analyzing file: " << path << std::endl;
        return "Analysis result: " + path;
    }
};

static AnalysisController analysisController;

