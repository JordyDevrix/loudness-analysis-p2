#pragma once
#include <string>
#include <vector>
#include <map>
#include <mutex>
#include <chrono>
#include <sstream>
#include <iomanip>
#include <unistd.h>
#include <sys/resource.h>
#if defined(__APPLE__)
#include <mach/mach.h>
#endif

namespace SproutBoot {

class MetricsRegistry {
private:
    std::mutex mtx;
    std::chrono::steady_clock::time_point startTime;

    // HTTP Requests Counter
    // Key: method + "|" + path + "|" + status
    std::map<std::string, uint64_t> httpRequests;

    // HTTP Request Duration Histogram
    // Buckets: .005, .01, .025, .05, .1, .25, .5, 1, 2.5
    const std::vector<double> buckets = {0.005, 0.01, 0.025, 0.05, 0.1, 0.25, 0.5, 1.0, 2.5};
    // Key: method + "|" + path -> vector of counts matching buckets size + 1 (for +Inf)
    std::map<std::string, std::vector<uint64_t>> httpDurationBuckets;
    std::map<std::string, double> httpDurationSum;
    std::map<std::string, uint64_t> httpDurationCount;

    // Log messages counter
    // Key: LogLevel (DEBUG, INFO, WARN, ERROR)
    std::map<std::string, uint64_t> logCounts;

    // Song analysis metrics
    // Key: type (loudness, bpm, mood) + "|" + status (success, failed)
    std::map<std::string, uint64_t> songAnalysis;

    MetricsRegistry() {
        startTime = std::chrono::steady_clock::now();
        // Initialize log levels to ensure they always appear in metrics
        logCounts["DEBUG"] = 0;
        logCounts["INFO"] = 0;
        logCounts["WARN"] = 0;
        logCounts["ERROR"] = 0;
    }

public:
    static MetricsRegistry& getInstance() {
        static MetricsRegistry instance;
        return instance;
    }

    void reset() {
        std::lock_guard<std::mutex> lock(mtx);
        startTime = std::chrono::steady_clock::now();
        httpRequests.clear();
        httpDurationBuckets.clear();
        httpDurationSum.clear();
        httpDurationCount.clear();
        logCounts.clear();
        logCounts["DEBUG"] = 0;
        logCounts["INFO"] = 0;
        logCounts["WARN"] = 0;
        logCounts["ERROR"] = 0;
        songAnalysis.clear();
    }

    void recordHttpRequest(const std::string& method, const std::string& path, const std::string& status, double duration) {
        std::lock_guard<std::mutex> lock(mtx);
        
        std::string key = method + "|" + path + "|" + status;
        httpRequests[key]++;

        std::string durationKey = method + "|" + path;
        if (httpDurationBuckets.find(durationKey) == httpDurationBuckets.end()) {
            httpDurationBuckets[durationKey] = std::vector<uint64_t>(buckets.size() + 1, 0);
            httpDurationSum[durationKey] = 0.0;
            httpDurationCount[durationKey] = 0;
        }

        httpDurationCount[durationKey]++;
        httpDurationSum[durationKey] += duration;

        bool placed = false;
        for (size_t i = 0; i < buckets.size(); ++i) {
            if (duration <= buckets[i]) {
                httpDurationBuckets[durationKey][i]++;
                placed = true;
                break;
            }
        }
        if (!placed) {
            httpDurationBuckets[durationKey][buckets.size()]++; // +Inf bucket
        }
    }

    void recordLog(const std::string& level) {
        std::lock_guard<std::mutex> lock(mtx);
        logCounts[level]++;
    }

    void recordSongAnalysis(const std::string& type, const std::string& status) {
        std::lock_guard<std::mutex> lock(mtx);
        std::string key = type + "|" + status;
        songAnalysis[key]++;
    }

    uint64_t getUptime() {
        auto now = std::chrono::steady_clock::now();
        return std::chrono::duration_cast<std::chrono::seconds>(now - startTime).count();
    }

    void getMemoryUsage(uint64_t& vm_bytes, uint64_t& rss_bytes) {
        vm_bytes = 0;
        rss_bytes = 0;
        #if defined(__linux__)
        FILE* file = fopen("/proc/self/statm", "r");
        if (file) {
            long vsize_pages = 0;
            long rss_pages = 0;
            if (fscanf(file, "%ld %ld", &vsize_pages, &rss_pages) == 2) {
                long page_size = sysconf(_SC_PAGESIZE);
                vm_bytes = vsize_pages * page_size;
                rss_bytes = rss_pages * page_size;
            }
            fclose(file);
        }
        #elif defined(__APPLE__)
        struct mach_task_basic_info info;
        mach_msg_type_number_t count = MACH_TASK_BASIC_INFO_COUNT;
        if (task_info(mach_task_self(), MACH_TASK_BASIC_INFO, (task_info_t)&info, &count) == KERN_SUCCESS) {
            vm_bytes = info.virtual_size;
            rss_bytes = info.resident_size;
        }
        #endif
    }

    double getCpuSeconds() {
        struct rusage usage;
        if (getrusage(RUSAGE_SELF, &usage) == 0) {
            double user_time = usage.ru_utime.tv_sec + usage.ru_utime.tv_usec / 1000000.0;
            double sys_time = usage.ru_stime.tv_sec + usage.ru_stime.tv_usec / 1000000.0;
            return user_time + sys_time;
        }
        return 0.0;
    }

    std::string toPrometheusFormat() {
        std::lock_guard<std::mutex> lock(mtx);
        std::ostringstream ss;

        // Uptime
        ss << "# HELP handyjam_loudness_uptime_seconds Service uptime in seconds.\n"
           << "# TYPE handyjam_loudness_uptime_seconds gauge\n"
           << "handyjam_loudness_uptime_seconds " << getUptime() << "\n\n";

        // Memory usage
        uint64_t vm_bytes = 0;
        uint64_t rss_bytes = 0;
        getMemoryUsage(vm_bytes, rss_bytes);

        ss << "# HELP process_virtual_memory_bytes Virtual memory size in bytes.\n"
           << "# TYPE process_virtual_memory_bytes gauge\n"
           << "process_virtual_memory_bytes " << vm_bytes << "\n\n";

        ss << "# HELP process_resident_memory_bytes Resident memory size in bytes.\n"
           << "# TYPE process_resident_memory_bytes gauge\n"
           << "process_resident_memory_bytes " << rss_bytes << "\n\n";

        // CPU Usage
        ss << "# HELP process_cpu_seconds_total Total user and system CPU time spent in seconds.\n"
           << "# TYPE process_cpu_seconds_total counter\n"
           << "process_cpu_seconds_total " << std::fixed << std::setprecision(6) << getCpuSeconds() << "\n\n";

        // Logs Counter
        ss << "# HELP handyjam_loudness_logs_total Total count of log messages by severity level.\n"
           << "# TYPE handyjam_loudness_logs_total counter\n";
        for (const auto& pair : logCounts) {
            ss << "handyjam_loudness_logs_total{level=\"" << pair.first << "\"} " << pair.second << "\n";
        }
        ss << "\n";

        // Song Analysis Counters
        ss << "# HELP handyjam_loudness_songs_analyzed_total Total songs successfully analyzed.\n"
           << "# TYPE handyjam_loudness_songs_analyzed_total counter\n";
        // Initialize explicit zeroes for categories if they haven't been run yet, to help Grafana setup
        ss << "handyjam_loudness_songs_analyzed_total{type=\"loudness\"} " << songAnalysis["loudness|success"] << "\n";
        ss << "handyjam_loudness_songs_analyzed_total{type=\"bpm\"} " << songAnalysis["bpm|success"] << "\n";
        ss << "handyjam_loudness_songs_analyzed_total{type=\"mood\"} " << songAnalysis["mood|success"] << "\n";

        ss << "\n# HELP handyjam_loudness_songs_failed_total Total songs that failed analysis.\n"
           << "# TYPE handyjam_loudness_songs_failed_total counter\n";
        ss << "handyjam_loudness_songs_failed_total{type=\"loudness\"} " << songAnalysis["loudness|failed"] << "\n";
        ss << "handyjam_loudness_songs_failed_total{type=\"bpm\"} " << songAnalysis["bpm|failed"] << "\n";
        ss << "handyjam_loudness_songs_failed_total{type=\"mood\"} " << songAnalysis["mood|failed"] << "\n";
        ss << "\n";

        // HTTP Requests
        ss << "# HELP handyjam_http_requests_total Total HTTP requests by method, path, and status code.\n"
           << "# TYPE handyjam_http_requests_total counter\n";
        for (const auto& pair : httpRequests) {
            size_t sep1 = pair.first.find('|');
            size_t sep2 = pair.first.find('|', sep1 + 1);
            if (sep1 != std::string::npos && sep2 != std::string::npos) {
                std::string method = pair.first.substr(0, sep1);
                std::string path = pair.first.substr(sep1 + 1, sep2 - sep1 - 1);
                std::string status = pair.first.substr(sep2 + 1);
                ss << "handyjam_http_requests_total{method=\"" << method << "\",path=\"" << path << "\",status=\"" << status << "\"} " << pair.second << "\n";
            }
        }
        ss << "\n";

        // HTTP Duration Histogram
        ss << "# HELP handyjam_http_request_duration_seconds HTTP request duration in seconds.\n"
           << "# TYPE handyjam_http_request_duration_seconds histogram\n";
        for (const auto& pair : httpDurationBuckets) {
            size_t sep = pair.first.find('|');
            if (sep != std::string::npos) {
                std::string method = pair.first.substr(0, sep);
                std::string path = pair.first.substr(sep + 1);

                uint64_t cumulativeCount = 0;
                for (size_t i = 0; i < buckets.size(); ++i) {
                    cumulativeCount += pair.second[i];
                    ss << "handyjam_http_request_duration_seconds_bucket{method=\"" << method << "\",path=\"" << path << "\",le=\"" << buckets[i] << "\"} " << cumulativeCount << "\n";
                }
                cumulativeCount += pair.second[buckets.size()]; // Add +Inf
                ss << "handyjam_http_request_duration_seconds_bucket{method=\"" << method << "\",path=\"" << path << "\",le=\"+Inf\"} " << cumulativeCount << "\n";
                ss << "handyjam_http_request_duration_seconds_sum{method=\"" << method << "\",path=\"" << path << "\"} " << std::fixed << std::setprecision(6) << httpDurationSum[pair.first] << "\n";
                ss << "handyjam_http_request_duration_seconds_count{method=\"" << method << "\",path=\"" << path << "\"} " << httpDurationCount[pair.first] << "\n";
            }
        }

        return ss.str();
    }
};

}
