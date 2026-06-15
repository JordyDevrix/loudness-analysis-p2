#include "dependencies/spring.h"
#include "config/Config.h"

using namespace SproutBoot;

int main()
{
    // const String appVersion = APP_VERSION;

    String logLevel;
    try {
        logLevel = getRequiredEnvVar("LOG_LEVEL");
    } catch (const std::exception& e) {
        Logger::warn(e.what());
        logLevel = "DEBUG";
    }

    ApplicationContext::getInstance()
            .port(8080)
            .loadConfig()
            .servletContext("/api")
            .logLevel(Logger::fromString(logLevel))
            .appVersion(APP_VERSION)
            .appName("Loudness Analysis Service")
            .run();

    return 0;
}
