#include "../dependencies/spring.h"
#include "../facades/AnalysisFacade.h"

using namespace SproutBoot;

class AnalysisController : public RestController
{
public:
    AnalysisController() : RestController("/v1/analysis")
    {
        postMapping("/file/loudness", analyzeLoudnessByFilepath);
        postMapping("/file/bpm", analyzeBPMByFilepath);
        postMapping("/file/mood", analyzeMoodByFilepath);
    }

    static String analyzeLoudnessByFilepath(const Request& req)
    {
        const String& path = req.get_param_value("filepath");
        Logger::debug("Starting audio analysis for file: " + path);

        String jsonResult = AnalysisFacade::loudnessAnalyzeFile(path);

        Logger::debug("Finished audio analysis for file: " + jsonResult);

        return jsonResult;
    }

    static String analyzeBPMByFilepath(const Request& req)
    {
        const String& path = req.get_param_value("filepath");
        Logger::debug("Starting BPM analysis for file: " + path);

        String jsonResult = AnalysisFacade::bpmAnalyzeFile(path);

        Logger::debug("Finished BPM analysis for file: " + jsonResult);

        return jsonResult;
    }

    static String analyzeMoodByFilepath(const Request& req)
    {
        const String& path = req.get_param_value("filepath");
        Logger::debug("Starting mood analysis for file: " + path);

        String jsonResult = AnalysisFacade::moodAnalyzeFile(path);

        Logger::debug("Finished mood analysis for file: " + jsonResult);

        return jsonResult;
    }
};

static AnalysisController analysisController;
