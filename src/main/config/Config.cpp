#include <iostream>
#include <cstdlib>
#include <string>
#include "../dependencies/spring.h"
#include "Config.h"

using namespace SproutBoot;

String getRequiredEnvVar(const String& key) {
    const char* val = std::getenv(key.c_str());

    if (val == nullptr) {
        Logger::error("Startup Error: Missing required environment variable -> " + key);
        std::exit(EXIT_FAILURE);
    }

    return String(val);
}
