#include "dependencies/spring.h"
#include "config/Config.h"

using namespace SproutBoot;

int main()
{
    const String appVersion = APP_VERSION;

    ApplicationContext::getInstance()
            .loadConfig()
            .logLevel(LogLevel::DEBUG)
            .appVersion(appVersion)
            .appName("Loudness Analysis Service")
            .run();

    return 0;
}
