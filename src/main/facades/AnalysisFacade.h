#pragma once
#include <string>
#include "../clients/FileClient.h"
#include "../services/FFmpegService.h"
#include "../services/moodAnalysisService.h"
#include "../services/BPMService.h"
#include "../dependencies/MetricsRegistry.h"

class AnalysisFacade {
public:
    static std::string loudnessAnalyzeFile(const std::string& filepath) {
        FILE* fp = FileClient::getFilePointer(filepath);
        if (!fp) {
            nlohmann::json err;
            err["error"] = "Could not open file: " + filepath;
            SproutBoot::Logger::error(err.dump());
            SproutBoot::MetricsRegistry::getInstance().recordSongAnalysis("loudness", "failed");
            return err.dump();
        }

        nlohmann::json result = FFmpegService::analyzeLoudness(fp);
        fclose(fp);

        std::string out = result.dump();
        if (result.contains("error")) {
            SproutBoot::MetricsRegistry::getInstance().recordSongAnalysis("loudness", "failed");
        } else {
            SproutBoot::MetricsRegistry::getInstance().recordSongAnalysis("loudness", "success");
        }

        if (result.contains("input_integrated") && result["input_integrated"].is_number()) {
            double val = result["input_integrated"];
            char buf[64];
            snprintf(buf, sizeof(buf), "\"input_integrated\":%.2f", val);

            size_t pos = out.find("\"input_integrated\":");
            if (pos != std::string::npos) {
                size_t end_pos = out.find(",", pos);
                if (end_pos == std::string::npos) {
                    end_pos = out.find("}", pos);
                }
                if (end_pos != std::string::npos) {
                    out.replace(pos, end_pos - pos, buf);
                }
            }
        }

        return out;
    }

    static std::string bpmAnalyzeFile(const std::string& filepath) {
        FILE* fp = FileClient::getFilePointer(filepath);
        if (!fp) {
            nlohmann::json err;
            err["error"] = "Could not open file: " + filepath;
            SproutBoot::Logger::error(err.dump());
            SproutBoot::MetricsRegistry::getInstance().recordSongAnalysis("bpm", "failed");
            return err.dump();
        }

        nlohmann::json result = BPMService::analyzeBpm(fp);
        fclose(fp);

        std::string out = result.dump();
        if (result.contains("error")) {
            SproutBoot::MetricsRegistry::getInstance().recordSongAnalysis("bpm", "failed");
        } else {
            SproutBoot::MetricsRegistry::getInstance().recordSongAnalysis("bpm", "success");
        }

        return out;
    }

    static std::string moodAnalyzeFile(const std::string& filepath) {
        SproutBoot::Logger::debug("Starting mood analysis for file: " + filepath);

        SproutBoot::String result = MoodAnalysisService::serviceMoodAnalyzeFile(filepath);

        SproutBoot::Logger::debug("Finished mood analysis for file: " + filepath + " Result: " + result);

        if (result.find("\"error\"") != std::string::npos || result.find("error") != std::string::npos) {
            SproutBoot::MetricsRegistry::getInstance().recordSongAnalysis("mood", "failed");
        } else {
            SproutBoot::MetricsRegistry::getInstance().recordSongAnalysis("mood", "success");
        }

        return result;
    }
};
