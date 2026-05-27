#include "dependencies/spring.h"
#include "config/Config.h"

using namespace SproutBoot;

int main()
{
    try {
        String envVar = getRequiredEnvVar("API_SECRET_KEY");
    } catch (std::exception &e) {
        Logger::warn(e.what());
    }

    ApplicationContext::getInstance()
            .loadConfig()
            .logLevel(LogLevel::DEBUG)
            .appVersion("v2.0.1-alpha")
            .appName("Loudness Analysis Service")
            .run();

    return 0;
}
