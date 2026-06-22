#include <catch2/catch_test_macros.hpp>
#include "dependencies/spring.h"
#include "dependencies/MetricsRegistry.h"
#include "clients/FileClient.h"
#include "services/moodAnalysisService.h"
#include "services/FFmpegService.h"
#include "services/BPMService.h"
#include "facades/AnalysisFacade.h"
#include <vector>
#include <string>
#include <nlohmann/json.hpp>

TEST_CASE("Logger level parsing and serialization", "[logger]")
{
    using namespace SproutBoot;

    // Test level mapping
    REQUIRE(Logger::fromString("debug") == LogLevel::DEBUG);
    REQUIRE(Logger::fromString("DEBUG") == LogLevel::DEBUG);
    REQUIRE(Logger::fromString("info") == LogLevel::INFO);
    REQUIRE(Logger::fromString("INFO") == LogLevel::INFO);
    REQUIRE(Logger::fromString("warning") == LogLevel::WARN);
    REQUIRE(Logger::fromString("warn") == LogLevel::WARN);
    REQUIRE(Logger::fromString("WARNING") == LogLevel::WARN);
    REQUIRE(Logger::fromString("WARN") == LogLevel::WARN);
    REQUIRE(Logger::fromString("error") == LogLevel::ERR);
    REQUIRE(Logger::fromString("err") == LogLevel::ERR);
    REQUIRE(Logger::fromString("ERROR") == LogLevel::ERR);
    REQUIRE(Logger::fromString("ERR") == LogLevel::ERR);
    REQUIRE(Logger::fromString("invalid-level") == LogLevel::INFO);

    // Test toString
    REQUIRE(Logger::toString(LogLevel::DEBUG) == "DEBUG");
    REQUIRE(Logger::toString(LogLevel::INFO) == "INFO");
    REQUIRE(Logger::toString(LogLevel::WARN) == "WARN");
    REQUIRE(Logger::toString(LogLevel::ERR) == "ERROR");
}

TEST_CASE("ApplicationContext path building", "[context]")
{
    using namespace SproutBoot;
    auto& ctx = ApplicationContext::getInstance();

    // Test with servlet context set to "/api"
    ctx.servletContext("/api");
    REQUIRE(ctx.buildFullPath("/v1/analysis") == "/api/v1/analysis");
    REQUIRE(ctx.buildFullPath("v1/analysis") == "/apiv1/analysis");
    // Test double slashes merging
    REQUIRE(ctx.buildFullPath("//v1//analysis") == "/api/v1/analysis");

    // Test with servlet context set to empty
    ctx.servletContext("");
    REQUIRE(ctx.buildFullPath("/v1/analysis") == "/v1/analysis");
    REQUIRE(ctx.buildFullPath("") == "/");
}

TEST_CASE("MoodAnalysisService base64 encoding", "[mood]")
{
    // Two characters (requires padding)
    std::vector<unsigned char> two_chars = {'M', 'a'};
    REQUIRE(MoodAnalysisService::base64_encode(two_chars) == "TWE=");

    // Three characters (no padding)
    std::vector<unsigned char> three_chars = {'M', 'a', 'n'};
    REQUIRE(MoodAnalysisService::base64_encode(three_chars) == "TWFu");

    // Standard string encoding
    std::string hello = "hello";
    std::vector<unsigned char> hello_data(hello.begin(), hello.end());
    REQUIRE(MoodAnalysisService::base64_encode(hello_data) == "aGVsbG8=");
}

TEST_CASE("MetricsRegistry recording and output", "[metrics]")
{
    auto& registry = SproutBoot::MetricsRegistry::getInstance();
    registry.reset();

    // Record logs and verify they exist in prometheus output
    registry.recordLog("DEBUG");
    registry.recordLog("WARN");
    registry.recordLog("ERROR");

    std::string prometheus_out = registry.toPrometheusFormat();
    
    // Check for general metrics structures
    REQUIRE(prometheus_out.find("handyjam_loudness_uptime_seconds") != std::string::npos);
    REQUIRE(prometheus_out.find("process_virtual_memory_bytes") != std::string::npos);
    REQUIRE(prometheus_out.find("process_resident_memory_bytes") != std::string::npos);
    REQUIRE(prometheus_out.find("process_cpu_seconds_total") != std::string::npos);
    
    // Check that our log levels were incremented
    REQUIRE(prometheus_out.find("handyjam_loudness_logs_total{level=\"DEBUG\"}") != std::string::npos);
    REQUIRE(prometheus_out.find("handyjam_loudness_logs_total{level=\"WARN\"}") != std::string::npos);
    REQUIRE(prometheus_out.find("handyjam_loudness_logs_total{level=\"ERROR\"}") != std::string::npos);

    // Record HTTP Request
    registry.recordHttpRequest("POST", "/v1/analysis/file/loudness", "200", 0.045);
    prometheus_out = registry.toPrometheusFormat();

    // Verify HTTP requests counter
    REQUIRE(prometheus_out.find("handyjam_http_requests_total{method=\"POST\",path=\"/v1/analysis/file/loudness\",status=\"200\"}") != std::string::npos);
    
    // Verify duration sum and count
    REQUIRE(prometheus_out.find("handyjam_http_request_duration_seconds_sum{method=\"POST\",path=\"/v1/analysis/file/loudness\"}") != std::string::npos);
    REQUIRE(prometheus_out.find("handyjam_http_request_duration_seconds_count{method=\"POST\",path=\"/v1/analysis/file/loudness\"} 1") != std::string::npos);

    // Record Song Analysis
    registry.recordSongAnalysis("loudness", "success");
    registry.recordSongAnalysis("bpm", "failed");
    prometheus_out = registry.toPrometheusFormat();

    REQUIRE(prometheus_out.find("handyjam_loudness_songs_analyzed_total{type=\"loudness\"} 1") != std::string::npos);
    REQUIRE(prometheus_out.find("handyjam_loudness_songs_failed_total{type=\"bpm\"} 1") != std::string::npos);
}

TEST_CASE("FFmpegService null pointer handling", "[ffmpeg]")
{
    nlohmann::json result = FFmpegService::analyzeLoudness(nullptr);
    REQUIRE(result.contains("error"));
    REQUIRE(result["error"] == "Invalid file pointer");
}

TEST_CASE("BPMService null pointer handling", "[bpm]")
{
    nlohmann::json result = BPMService::analyzeBpm(nullptr);
    REQUIRE(result.contains("error"));
    REQUIRE(result["error"] == "Invalid file pointer");
}

TEST_CASE("AnalysisFacade handling of non-existent files", "[facade]")
{
    std::string fake_path = "non_existent_file_xyz_987.mp3";

    // Loudness
    std::string loudness_res = AnalysisFacade::loudnessAnalyzeFile(fake_path);
    nlohmann::json loudness_json = nlohmann::json::parse(loudness_res);
    REQUIRE(loudness_json.contains("error"));
    REQUIRE(loudness_json["error"].get<std::string>().find("Could not open file") != std::string::npos);

    // BPM
    std::string bpm_res = AnalysisFacade::bpmAnalyzeFile(fake_path);
    nlohmann::json bpm_json = nlohmann::json::parse(bpm_res);
    REQUIRE(bpm_json.contains("error"));
    REQUIRE(bpm_json["error"].get<std::string>().find("Could not open file") != std::string::npos);

    // Mood
    std::string mood_res = AnalysisFacade::moodAnalyzeFile(fake_path);
    nlohmann::json mood_json = nlohmann::json::parse(mood_res);
    REQUIRE(mood_json.contains("error"));
    REQUIRE(mood_json["error"].get<std::string>().find("Could not open file") != std::string::npos);
}