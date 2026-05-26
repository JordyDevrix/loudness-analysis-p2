#include "../dependencies/spring.h"
#include "../facades/AnalysisFacade.h"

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

        String jsonResult = AnalysisFacade::analyzeFile(path);

        return jsonResult;
    }
};

static AnalysisController analysisController;
