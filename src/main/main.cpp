#include "dependencies/spring.h"
#include "config/Config.h"

using namespace SproutBoot;

int main()
{
    // String envVar = getRequiredEnvVar("API_SECRET_KEY");

    ApplicationContext::getInstance()
        .loadConfig()
        .logLevel(LogLevel::DEBUG)
        .appVersion("v2.0.1-alpha")
        .appName("Loudness Analysis Service")
        .run();

    return 0;
}
