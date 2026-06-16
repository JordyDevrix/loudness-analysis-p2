//
// Created by Jordy.
//
//    _____                        __     ____              __
//   / ___/____  _________  __  __/ /_   / __ )____  ____  / /_
//   \__ \/ __ \/ ___/ __ \/ / / / __/  / __  / __ \/ __ \/ __/
//  ___/ / /_/ / /  / /_/ / /_/ / /_   / /_/ / /_/ / /_/ / /_
// /____/ .___/_/   \____/\__,_/\__/  /_____/\____/\____/\__/
//     /_/
//
// Custom Spring Boot inspired C++ framework for building RESTful APIs with a bit more ease.
//


#ifndef SPRING_H
#define SPRING_H

#include <string>
#include <vector>
#include <functional>
#include <iostream>
#include <algorithm>
#include <cctype>
#include <httplib.h>
#include <nlohmann/json.hpp>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <toml++/toml.hpp>
#include <any>
#include <map>
#include <type_traits>
#include "MetricsRegistry.h"

// A neat helper to eliminate the 4-line TOML boilerplate
#define BIND_TOML(section, key, type, setterMethod) \
if (auto val = config[section][key].value<type>()) { this->setterMethod(*val); }

namespace SproutBoot
{
    const std::string asciiArt = R"(
        _____                        __     ____              __
       / ___/____  _________  __  __/ /_   / __ )____  ____  / /_
       \__ \/ __ \/ ___/ __ \/ / / / __/  / __  / __ \/ __ \/ __/
      ___/ / /_/ / /  / /_/ / /_/ / /_   / /_/ / /_/ / /_/ / /_
     /____/ .___/_/   \____/\__,_/\__/  /_____/\____/\____/\__/
         /_/
    )";
    using Request = httplib::Request;
    using Response = httplib::Response;
    using Handler = std::function<void(const Request&, Response&)>;
    using Json = nlohmann::json;
    using String = std::string;

    enum class HttpMethod
    {
        GET,
        POST,
        PUT,
        DEL
    };

    enum class LogLevel
    {
        DEBUG = 0,
        INFO = 1,
        WARN = 2,
        ERR = 3
    };

    class Logger
    {
    public:
        static String toString(const LogLevel level)
        {
            switch (level)
            {
            case LogLevel::INFO: return "INFO";
            case LogLevel::WARN: return "WARN";
            case LogLevel::ERR: return "ERROR";
            case LogLevel::DEBUG: return "DEBUG";
            default: return "UNKNOWN";
            }
        }

        // Convert a string (case-insensitive) to a LogLevel. Unknown values default to INFO.
        static LogLevel fromString(const String& levelStr)
        {
            String s = levelStr;
            std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c){ return std::toupper(c); });

            if (s == "DEBUG") return LogLevel::DEBUG;
            if (s == "INFO") return LogLevel::INFO;
            if (s == "WARN" || s == "WARNING") return LogLevel::WARN;
            if (s == "ERROR" || s == "ERR") return LogLevel::ERR;
            return LogLevel::INFO;
        }

    private:
        static LogLevel& getGlobalLevel()
        {
            static LogLevel level = LogLevel::INFO;
            return level;
        }

        static String getTimestamp()
        {
            const auto now = std::chrono::system_clock::now();
            const std::time_t now_c = std::chrono::system_clock::to_time_t(now);
            struct tm* timeinfo = std::localtime(&now_c);
            char buffer[80];
            std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", timeinfo);
            return String(buffer);
        }

        static void log(LogLevel level, const String& message)
        {
            if (level < getGlobalLevel())
            {
                return;
            }

            // Record log count
            MetricsRegistry::getInstance().recordLog(toString(level));

            String levelStr = toString(level);
            if (levelStr.length() == 4)
            {
                levelStr += " ";
            }

            const String formattedMessage = "[" + getTimestamp() + "] [" + levelStr + "] [SproutBoot] " + message;

            if (level == LogLevel::ERR)
            {
                std::cerr << formattedMessage << std::endl;
            }
            else if (level == LogLevel::WARN)
            {
                std::cout << "\033[33m" << formattedMessage << "\033[0m" << std::endl;
            }
            else
            {
                std::cout << formattedMessage << std::endl;
            }
        }

    public:
        static void setLevel(const LogLevel level)
        {
            getGlobalLevel() = level;
        }

        static LogLevel getLevel()
        {
            return getGlobalLevel();
        }

        static void debug(const String& message) { log(LogLevel::DEBUG, message); }
        static void info(const String& message) { log(LogLevel::INFO, message); }
        static void warn(const String& message) { log(LogLevel::WARN, message); }
        static void error(const String& message) { log(LogLevel::ERR, message); }
    };

    class ApplicationContext
    {
    public:
        struct Route
        {
            HttpMethod method;
            std::string path;
            Handler handler;
        };

        static ApplicationContext& getInstance()
        {
            static ApplicationContext instance;
            return instance;
        }

        ApplicationContext& host(const String& host)
        {
            m_host = host;
            m_isConfigured = true;
            return *this;
        }

        ApplicationContext& port(const int port)
        {
            m_port = port;
            m_isConfigured = true;
            return *this;
        }

        ApplicationContext& servletContext(const String& context)
        {
            m_servletContext = context;
            return *this;
        }

        ApplicationContext& logLevel(const LogLevel level)
        {
            Logger::setLevel(level);
            return *this;
        }

        ApplicationContext& appVersion(const String& version)
        {
            m_application_version = version;
            return *this;
        }

        ApplicationContext& appName(const String& name)
        {
            m_application_name = name;
            return *this;
        }

        ApplicationContext& appDescription(const String& description)
        {
            m_application_description = description;
            return *this;
        }

        ApplicationContext& appAuthor(const String& author)
        {
            m_application_author = author;
            return *this;
        }


        ApplicationContext& loadConfig(const String& filename = "resources/application.toml")
        {
            try
            {
                toml::table config = toml::parse_file(filename);

                BIND_TOML("server", "host", String, host);
                BIND_TOML("server", "port", int, port);
                BIND_TOML("server", "servlet_context", String, servletContext);

                BIND_TOML("app", "version", String, appVersion);
                BIND_TOML("app", "name", String, appName);
                BIND_TOML("app", "description", String, appDescription);
                BIND_TOML("app", "author", String, appAuthor);

                if (auto levelVal = config["logging"]["level"].value<String>())
                {
                    String lvl = *levelVal;
                    logLevel(Logger::fromString(lvl));
                }

                Logger::info("Loaded configuration from " + filename);
            }
            catch (const std::exception& err)
            {
                // If the file doesn't exist, we don't crash! We just politely warn them.
                Logger::warn("No " + filename + " found. Using default or manual configurations.");
            }

            return *this;
        }

        void registerRoute(const HttpMethod method, const std::string& path, Handler handler)
        {
            const Handler wrappedHandler = [method, path, handler](const Request& req, Response& res)
            {
                if (path == "/metrics" || path == "/actuator/prometheus")
                {
                    handler(req, res);
                    return;
                }

                auto start = std::chrono::high_resolution_clock::now();

                handler(req, res);

                auto end = std::chrono::high_resolution_clock::now();
                std::chrono::duration<double> diff = end - start;
                double seconds = diff.count();

                String methodStr = "GET";
                if (method == HttpMethod::POST) methodStr = "POST";
                else if (method == HttpMethod::PUT) methodStr = "PUT";
                else if (method == HttpMethod::DEL) methodStr = "DELETE";

                String statusStr = std::to_string(res.status == 0 ? 200 : res.status);

                MetricsRegistry::getInstance().recordHttpRequest(methodStr, path, statusStr, seconds);
            };
            routes.push_back({method, path, wrappedHandler});
        }

        template <typename T>
        void registerRoute(const HttpMethod method, const std::string& path, T (*handler)())
        {
            const Handler wrapper = [handler](const Request&, Response& res)
            {
                if constexpr (std::is_same_v<T, void>)
                {
                    handler();
                    res.status = 200;
                }
                else if constexpr (std::is_same_v<T, std::string>)
                {
                    res.set_content(handler(), "text/plain");
                    res.status = 200;
                }
                else if constexpr (std::is_arithmetic_v<T>)
                {
                    res.set_content(std::to_string(handler()), "text/plain");
                    res.status = 200;
                }
                else
                {
                    const Json j = handler();
                    res.set_content(j.dump(), "application/json");
                    res.status = 200;
                }
            };
            registerRoute(method, path, wrapper);
        }

        template <typename T>
        void registerRoute(const HttpMethod method, const std::string& path, T (*handler)(const Request&))
        {
            const Handler wrapper = [handler](const Request& req, Response& res)
            {
                if constexpr (std::is_same_v<T, void>)
                {
                    handler(req);
                    res.status = 200;
                }
                else if constexpr (std::is_same_v<T, std::string>)
                {
                    res.set_content(handler(req), "text/plain");
                    res.status = 200;
                }
                else if constexpr (std::is_arithmetic_v<T>)
                {
                    res.set_content(std::to_string(handler(req)), "text/plain");
                    res.status = 200;
                }
                else
                {
                    const Json j = handler(req);
                    res.set_content(j.dump(), "application/json");
                    res.status = 200;
                }
            };
            registerRoute(method, path, wrapper);
        }

        String buildFullPath(const String& routePath) const
        {
            String full = m_servletContext + routePath;
            size_t pos;
            while ((pos = full.find("//")) != String::npos)
            {
                full.replace(pos, 2, "/");
            }
            return full.empty() ? "/" : full;
        }

        void run()
        {
            // Create server instance and keep it as a member so we can stop it
            m_server = std::make_unique<httplib::Server>();

            m_server->Get("/actuator/prometheus", [](const Request& req, Response& res) {
                res.set_content(MetricsRegistry::getInstance().toPrometheusFormat(), "text/plain");
                res.status = 200;
            });
            m_server->Get("/metrics", [](const Request& req, Response& res) {
                res.set_content(MetricsRegistry::getInstance().toPrometheusFormat(), "text/plain");
                res.status = 200;
            });

            for (const Route& route : routes)
            {
                String fullPath = buildFullPath(route.path);

                String methodStr =
                    route.method == HttpMethod::GET
                        ? "GET"
                        : route.method == HttpMethod::POST
                        ? "POST"
                        : route.method == HttpMethod::PUT
                        ? "PUT"
                        : "DELETE";

                Logger::debug("Mapped [" + methodStr + "] onto " + fullPath);

                switch (route.method)
                {
                case HttpMethod::GET: m_server->Get(fullPath, route.handler);
                    break;
                case HttpMethod::POST: m_server->Post(fullPath, route.handler);
                    break;
                case HttpMethod::PUT: m_server->Put(fullPath, route.handler);
                    break;
                case HttpMethod::DEL: m_server->Delete(fullPath, route.handler);
                    break;
                }
            }

            if (!m_isConfigured)
            {
                Logger::warn("No configuration found. Auto-configuring default settings...");
            }

            Logger::info("Log level: " + Logger::toString(Logger::getLevel()));

            if (!m_application_name.empty() || !m_application_version.empty())
            {
                Logger::info(
                    (!m_application_name.empty() ? "Application: " + m_application_name : std::string("")) +
                    (!m_application_version.empty() ? " version: " + m_application_version : std::string(""))
                );
            }

            Logger::info("Server starting on http://" + m_host + ":" + std::to_string(m_port));

            // Register simple signal handlers that will notify the run loop to shut down.
            std::signal(SIGINT, [](int){ ApplicationContext::s_signal_received.store(true); });
            std::signal(SIGTERM, [](int){ ApplicationContext::s_signal_received.store(true); });

            // Start server in a background thread so we can control shutdown from this thread.
            m_server_thread = std::thread([this]() {
                if (!m_server->listen(m_host.c_str(), m_port))
                {
                    Logger::error("Could not start server on " + m_host + ":" + std::to_string(m_port));
                }
            });

            // Wait for a termination signal.
            while (!s_signal_received.load())
            {
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }

            Logger::info("Shutdown signal received. Shutting down server...");
            if (m_server)
            {
                m_server->stop();
            }

            if (m_server_thread.joinable())
            {
                m_server_thread.join();
            }

            Logger::info("Server stopped.");
        }

    private:
        std::vector<Route> routes;
        String m_host = "0.0.0.0";
        String m_servletContext = "";
        String m_sprout_version = "1.0.0";

        String m_application_version = "";
        String m_application_name = "";
        String m_application_description = "";
        String m_application_author = "";

        int m_port = 8080;
        bool m_isConfigured = false;

        // Server instance and thread for graceful shutdown handling
        std::unique_ptr<httplib::Server> m_server;
        std::thread m_server_thread;

        // Signal flag shared with the signal handler. Using inline static to
        // avoid multiple-definition issues in this header-only style library.
        inline static std::atomic<bool> s_signal_received{false};

        ApplicationContext()
        {
            std::cout << asciiArt << std::endl;
            Logger::info("Sprout Boot version: " + m_sprout_version);
        };
    };

    class RestController
    {
    protected:
        String basePath;

    public:
        RestController(const String& path = "") : basePath(path)
        {
        }

        template <typename T>
        void getMapping(const String& path, T (*handler)())
        {
            ApplicationContext::getInstance().registerRoute(HttpMethod::GET, basePath + path, handler);
        }

        template <typename T>
        void getMapping(const String& path, T (*handler)(const Request&))
        {
            ApplicationContext::getInstance().registerRoute(HttpMethod::GET, basePath + path, handler);
        }

        template <typename T>
        void postMapping(const String& path, T (*handler)())
        {
            ApplicationContext::getInstance().registerRoute(HttpMethod::POST, basePath + path, handler);
        }

        template <typename T>
        void postMapping(const String& path, T (*handler)(const Request&))
        {
            ApplicationContext::getInstance().registerRoute(HttpMethod::POST, basePath + path, handler);
        }

        template <typename T>
        void putMapping(const String& path, T (*handler)())
        {
            ApplicationContext::getInstance().registerRoute(HttpMethod::PUT, basePath + path, handler);
        }

        template <typename T>
        void putMapping(const String& path, T (*handler)(const Request&))
        {
            ApplicationContext::getInstance().registerRoute(HttpMethod::PUT, basePath + path, handler);
        }

        template <typename T>
        void deleteMapping(const String& path, T (*handler)())
        {
            ApplicationContext::getInstance().registerRoute(HttpMethod::DEL, basePath + path, handler);
        }

        template <typename T>
        void deleteMapping(const String& path, T (*handler)(const Request&))
        {
            ApplicationContext::getInstance().registerRoute(HttpMethod::DEL, basePath + path, handler);
        }
    };
}

// Macros for Spring Boot style annotation processing
#define COMBINE_IMPL(x, y) x##y
#define COMBINE(x, y) COMBINE_IMPL(x, y)

#define SPROUT_GET_MAPPING(path, handler) \
    static bool COMBINE(reg_get_, __LINE__) = [](){ \
        SproutBoot::ApplicationContext::getInstance().registerRoute(SproutBoot::HttpMethod::GET, path, handler); \
        return true; \
    }();

#define SPROUT_POST_MAPPING(path, handler) \
    static bool COMBINE(reg_post_, __LINE__) = [](){ \
        SproutBoot::ApplicationContext::getInstance().registerRoute(SproutBoot::HttpMethod::POST, path, handler); \
        return true; \
    }();

#define SPROUT_PUT_MAPPING(path, handler) \
    static bool COMBINE(reg_put_, __LINE__) = [](){ \
        SproutBoot::ApplicationContext::getInstance().registerRoute(SproutBoot::HttpMethod::PUT, path, handler); \
        return true; \
    }();

#define SPROUT_DELETE_MAPPING(path, handler) \
    static bool COMBINE(reg_delete_, __LINE__) = [](){ \
        SproutBoot::ApplicationContext::getInstance().registerRoute(SproutBoot::HttpMethod::DEL, path, handler); \
        return true; \
    }();

#define BIND_TOML(section, key, type, setterMethod) \
if (auto val = config[section][key].value<type>()) { this->setterMethod(*val); }

#endif
