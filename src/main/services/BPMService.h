#pragma once
#include <cstdio>
#include <string>
#include <vector>
#include <cmath>
#include <stdexcept>
#include <nlohmann/json.hpp>
#include <soundtouch/BPMDetect.h>
#include "../dependencies/spring.h"

class BPMService {
public:
    static nlohmann::json analyzeBpm(FILE* filepointer) {
        nlohmann::json result;
        if (!filepointer) {
            result["error"] = "Invalid file pointer";
            SproutBoot::Logger::error("Received null file pointer for BPM analysis");
            return result;
        }

        // We will decode the audio file to raw PCM floats using FFmpeg via a pipe.
        // Let's use the file descriptor for safety, just like FFmpegService.h does.
        int fd = fileno(filepointer);
        
        // Command to decode the file to raw 32-bit floating point PCM, stereo (2 channels),
        // at 44100 Hz.
        int sampleRate = 44100;
        int numChannels = 2;
        
        std::string cmd = "ffmpeg -hide_banner -i /proc/self/fd/" + std::to_string(fd) +
                          " -f f32le -ac " + std::to_string(numChannels) +
                          " -ar " + std::to_string(sampleRate) + " - 2>/dev/null";

        FILE* pipe = popen(cmd.c_str(), "r");
        if (!pipe) {
            result["error"] = "Failed to launch ffmpeg for decoding";
            SproutBoot::Logger::error("Failed to launch ffmpeg for decoding");
            return result;
        }

        // Initialize BPMDetect
        soundtouch::BPMDetect bpmDetector(numChannels, sampleRate);

        // Buffer to read floating point samples. 
        // We'll read in blocks (kilosamples) as recommended by SoundTouch docs.
        const size_t BUFFER_SIZE = 4096; // 4096 float samples
        std::vector<float> sampleBuffer(BUFFER_SIZE);

        while (true) {
            size_t floatsRead = fread(sampleBuffer.data(), sizeof(float), BUFFER_SIZE, pipe);
            if (floatsRead == 0) {
                break;
            }
            
            // For BPMDetect::inputSamples, the second parameter is the number of multi-channel samples.
            // i.e., total float samples / number of channels.
            int numSamples = static_cast<int>(floatsRead / numChannels);
            if (numSamples > 0) {
                bpmDetector.inputSamples(sampleBuffer.data(), numSamples);
            }
        }
        
        pclose(pipe);

        float bpm = bpmDetector.getBpm();
        // getBpm returns 0 or a negative value if it fails or doesn't find a beat.
        if (bpm > 0) {
            result["bpm"] = static_cast<int>(std::round(bpm));
        } else {
            result["error"] = "BPM detection failed or no beat detected";
            SproutBoot::Logger::error("BPM detection failed or no beat detected");
        }

        return result;
    }
};
