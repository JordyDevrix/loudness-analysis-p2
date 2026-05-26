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
#include "httplib.h"
#include "json.hpp"
#include <chrono>
#include <ctime>
#include <iomanip>
#include "toml.hpp"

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
    const std::string version = "0.0.1-alpha";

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

            String levelStr;
            switch (level)
            {
            case LogLevel::INFO: levelStr = "INFO ";
                break;
            case LogLevel::WARN: levelStr = "WARN ";
                break;
            case LogLevel::ERR: levelStr = "ERROR";
                break;
            case LogLevel::DEBUG: levelStr = "DEBUG";
                break;
            }

            const String formattedMessage = "[" + getTimestamp() + "] [" + levelStr + "] [SproutBoot] " + message;

            if (level == LogLevel::ERR)
            {
                std::cerr << formattedMessage << std::endl;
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

        ApplicationContext& loadConfig(const String& filename = "resources/application.toml")
        {
            try
            {
                // Parse the TOML file
                toml::table config = toml::parse_file(filename);

                // 1. Read Server Settings
                if (auto hostVal = config["server"]["host"].value<std::string>())
                {
                    host(*hostVal); // Calls your existing fluent method!
                }
                if (auto portVal = config["server"]["port"].value<int>())
                {
                    port(*portVal);
                }
                if (auto contextVal = config["server"]["servlet_context"].value<std::string>())
                {
                    servletContext(*contextVal);
                }

                // 2. Read Logging Settings
                if (auto levelVal = config["logging"]["level"].value<std::string>())
                {
                    String lvl = *levelVal;
                    if (lvl == "DEBUG") logLevel(LogLevel::DEBUG);
                    else if (lvl == "INFO") logLevel(LogLevel::INFO);
                    else if (lvl == "WARN") logLevel(LogLevel::WARN);
                    else if (lvl == "ERROR" || lvl == "ERR") logLevel(LogLevel::ERR);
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
            routes.push_back({method, path, handler});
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
            std::cout << asciiArt << std::endl;
            Logger::info("Starting SproutBoot version: " + version);
            httplib::Server svr;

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
                case HttpMethod::GET: svr.Get(fullPath, route.handler);
                    break;
                case HttpMethod::POST: svr.Post(fullPath, route.handler);
                    break;
                case HttpMethod::PUT: svr.Put(fullPath, route.handler);
                    break;
                case HttpMethod::DEL: svr.Delete(fullPath, route.handler);
                    break;
                }
            }

            if (!m_isConfigured)
            {
                Logger::warn("No configuration found. Auto-configuring default settings...");
            }

            Logger::info("Server started listening on http://" + m_host + ":" + std::to_string(m_port));

            if (!svr.listen(m_host.c_str(), m_port))
            {
                Logger::error("Could not start server on " + m_host + ":" + std::to_string(m_port));
            }
        }

    private:
        std::vector<Route> routes;
        String m_host = "0.0.0.0";
        String m_servletContext = "";
        int m_port = 8080;
        bool m_isConfigured = false;

        ApplicationContext() = default;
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

#endif
