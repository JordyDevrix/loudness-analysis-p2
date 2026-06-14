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

        Logger::debug("Finished analysis for file: " + jsonResult);

        return jsonResult;
    }
};

static AnalysisController analysisController;
