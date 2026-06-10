#pragma once
#include <string>
#include "../clients/FileClient.h"
#include "../services/FFmpegService.h"

class AnalysisFacade {
public:
    static std::string analyzeFile(const std::string& filepath) {
        FILE* fp = FileClient::getFilePointer(filepath);
        if (!fp) {
            nlohmann::json err;
            err["error"] = "Could not open file: " + filepath;
            SproutBoot::Logger::error(err.dump());
            return err.dump();
        }

        nlohmann::json result = FFmpegService::analyzeLoudness(fp);
        fclose(fp);

        std::string out = result.dump();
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
};
