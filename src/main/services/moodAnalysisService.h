#pragma once

#include <iostream>
#include <string>
#include <vector>
#include <stdexcept>
#include <curl/curl.h>
#include <nlohmann/json.hpp>
#include "../config/Config.h"

// Assuming these are defined elsewhere in your architecture
// #include "FileClient.h"
// #include "SproutBootLogger.h"

namespace MoodAnalysisService {

    // Helper: Fast Base64 Encoder for binary audio data
    static std::string base64_encode(const std::vector<unsigned char>& data) {
        static constexpr char sEncodingTable[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
        size_t in_len = data.size();
        size_t out_len = 4 * ((in_len + 2) / 3);
        std::string ret(out_len, '\0');
        size_t i;
        char *p = const_cast<char*>(ret.c_str());

        for (i = 0; i < in_len - 2; i += 3) {
            *p++ = sEncodingTable[(data[i] >> 2) & 0x3F];
            *p++ = sEncodingTable[((data[i] & 0x3) << 4) | ((int)(data[i + 1] & 0xF0) >> 4)];
            *p++ = sEncodingTable[((data[i + 1] & 0xF) << 2) | ((int)(data[i + 2] & 0xC0) >> 6)];
            *p++ = sEncodingTable[data[i + 2] & 0x3F];
        }
        if (i < in_len) {
            *p++ = sEncodingTable[(data[i] >> 2) & 0x3F];
            if (i == (in_len - 1)) {
                *p++ = sEncodingTable[((data[i] & 0x3) << 4)];
                *p++ = '=';
            } else {
                *p++ = sEncodingTable[((data[i] & 0x3) << 4) | ((int)(data[i + 1] & 0xF0) >> 4)];
                *p++ = sEncodingTable[((data[i + 1] & 0xF) << 2)];
            }
            *p++ = '=';
        }
        return ret;
    }

    // Helper: cURL write callback to capture the HTTP response into a std::string
    static size_t WriteCallback(void* contents, size_t size, size_t nmemb, void* userp) {
        ((std::string*)userp)->append((char*)contents, size * nmemb);
        return size * nmemb;
    }

    // Main Facade Function
    static std::string serviceMoodAnalyzeFile(const std::string& filepath) {
        FILE* fp = FileClient::getFilePointer(filepath);
        if (!fp) {
            nlohmann::json err;
            err["error"] = "Could not open file: " + filepath;
            SproutBoot::Logger::error(err.dump());
            return err.dump();
        }

        // 1. Read the audio file into memory
        fseek(fp, 0, SEEK_END);
        long fileSize = ftell(fp);
        fseek(fp, 0, SEEK_SET);

        SproutBoot::Logger::debug("filesize: " + std::to_string(fileSize));

        std::vector<unsigned char> fileBuffer(fileSize);
        fread(fileBuffer.data(), 1, fileSize, fp);
        fclose(fp); // Close the file to prevent resource leaks

        // 2. Encode to Base64
        SproutBoot::Logger::debug("Read file into memory, starting base64 encoding");
        std::string base64Audio = base64_encode(fileBuffer);

        // 3. Determine the audio format safely (defaults to mp3)
        SproutBoot::Logger::debug("Determining audio format from file extension");
        std::string format = "mp3"; 
        if (filepath.length() > 4) {
            std::string ext = filepath.substr(filepath.length() - 4);
            if (ext == ".wav") format = "wav";
            else if (ext == ".ogg") format = "ogg";
            else if (ext == "flac") format = "flac";
        }
        SproutBoot::Logger::debug("Audio encoding format: " + format);

        // 4. Construct the OpenRouter JSON Payload
        nlohmann::json payload = {
            {"model", "google/gemini-2.5-flash-lite"},
            {"response_format", { {"type", "json_object"} }}, // Force strict JSON output
            {"messages", {
                {
                    {"role", "user"},
                    {"content", {
                        {
                            {"type", "text"},
                            {"text", "Analyze this audio clip. Return a raw JSON object containing exactly three keys: 'mood' (string), 'primary_instruments' (array of strings), and 'energy_level' (integer 1 to 10)."}
                        },
                        {
                            {"type", "input_audio"},
                            {"input_audio", {
                                {"data", base64Audio},
                                {"format", format}
                            }}
                        }
                    }}
                }
            }}
        };

        std::string payloadStr = payload.dump();

        // 5. Initialize cURL and prepare the HTTP request
        CURL* curl = curl_easy_init();
        std::string responseString;

        if (curl) {
            struct curl_slist* headers = NULL;
            
            // IMPORTANT: Inject your API key securely here (e.g., via env var)
            std::string apiKey;
            try {
                apiKey = getRequiredEnvVar("OPENROUTER_API_KEY");
            } catch (const std::exception& e) {
                SproutBoot::Logger::warn(e.what());
                apiKey = "";
            }
            if (apiKey.empty()) {
                nlohmann::json err;
                err["error"] = "OPENROUTER_API_KEY environment variable is not set";
                SproutBoot::Logger::error(err.dump());
                return err.dump();
            }
            std::string authHeader = "Authorization: Bearer " + apiKey;
            
            headers = curl_slist_append(headers, authHeader.c_str());
            headers = curl_slist_append(headers, "Content-Type: application/json");
            
            // OpenRouter optional tracking headers
            headers = curl_slist_append(headers, "HTTP-Referer: https://your-site.com");
            headers = curl_slist_append(headers, "X-Title: SproutBoot API");

            curl_easy_setopt(curl, CURLOPT_URL, "https://openrouter.ai/api/v1/chat/completions");
            curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
            curl_easy_setopt(curl, CURLOPT_POSTFIELDS, payloadStr.c_str());
            curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
            curl_easy_setopt(curl, CURLOPT_WRITEDATA, &responseString);

            // Execute the network request
            SproutBoot::Logger::debug("Sending request to OpenRouter API");
            CURLcode res = curl_easy_perform(curl);
            
            // Cleanup
            SproutBoot::Logger::debug("Cleaning up cURL resources");
            curl_slist_free_all(headers);
            curl_easy_cleanup(curl);

            if (res != CURLE_OK) {
                nlohmann::json err;
                err["error"] = std::string("cURL network error: ") + curl_easy_strerror(res);
                SproutBoot::Logger::error(err.dump());
                return err.dump();
            }
        } else {
            nlohmann::json err;
            err["error"] = "Failed to initialize cURL context";
            SproutBoot::Logger::error(err.dump());
            return err.dump();
        }

        // 6. Parse and extract the AI's response
        try {
            nlohmann::json openRouterResp = nlohmann::json::parse(responseString);
            
            // Check for API errors returned by OpenRouter
            if (openRouterResp.contains("error")) {
                 SproutBoot::Logger::error(openRouterResp.dump());
                 return openRouterResp.dump();
            }

            if (openRouterResp.contains("choices") && openRouterResp["choices"].is_array() && !openRouterResp["choices"].empty()) {
                // The AI returns a JSON string embedded inside the content value
                std::string aiContent = openRouterResp["choices"][0]["message"]["content"];
                return aiContent; 
            } else {
                 return responseString; // Return the raw response if parsing the expected schema fails
            }
        } catch (const nlohmann::json::exception& e) {
            nlohmann::json err;
            err["error"] = "JSON parsing failure on OpenRouter response";
            err["details"] = e.what();
            err["raw_response"] = responseString;
            SproutBoot::Logger::error(err.dump());
            return err.dump();
        }
    }

} // namespace MoodAnalysisService