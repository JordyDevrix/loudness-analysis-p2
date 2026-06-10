#pragma once
#include <cstdio>
#include <string>
#include <stdexcept>
#include <nlohmann/json.hpp>

class FFmpegService {
public:
    static nlohmann::json analyzeLoudness(FILE* filepointer) {
        nlohmann::json result;
        if (!filepointer) {
            result["error"] = "Invalid file pointer";
            SproutBoot::Logger::error("Received null file pointer for analysis");
            return result;
        }

        int fd = fileno(filepointer);
        std::string cmd = "ffmpeg -hide_banner -i /proc/self/fd/" + std::to_string(fd) + " -af ebur128=peak=true -f null - 2>&1";

        FILE* pipe = popen(cmd.c_str(), "r");
        if (!pipe) {
            result["error"] = "Failed to launch ffmpeg";
            SproutBoot::Logger::error("Failed to launch ffmpeg");
            return result;
        }

        char buffer[256];
        std::string output = "";
        while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
            output += buffer;
        }
        pclose(pipe);

        size_t summary_pos = output.find("Integrated loudness:");
        if (summary_pos != std::string::npos) {
            size_t i_pos = output.find("I:", summary_pos);
            if (i_pos != std::string::npos) {
                i_pos = output.find_first_not_of(" \t", i_pos + 2);
                size_t end_pos = output.find(" ", i_pos);
                if (i_pos != std::string::npos && end_pos != std::string::npos) {
                    std::string valStr = output.substr(i_pos, end_pos - i_pos);
                    try {
                        result["input_integrated"] = std::stod(valStr);
                    } catch(...) {}
                }
            }
        }

        if (!result.contains("input_integrated")) {
            result["error"] = "Could not parse loudness from stream";
            SproutBoot::Logger::error("Could not parse loudness from stream");
            result["ffmpeg_output"] = output; // Optional debug info
            SproutBoot::Logger::debug("FFmpeg output:\n" + output);
        }

        return result;
    }
};
