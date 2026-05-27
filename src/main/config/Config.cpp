#include <iostream>
#include <cstdlib>
#include <string>
#include "../dependencies/spring.h"
#include "Config.h"

using namespace SproutBoot;

String getRequiredEnvVar(const String& key) {
    const char* val = std::getenv(key.c_str());

    if (val == nullptr) {
        throw std::runtime_error("Error: Environment variable '" + key + "' is not set.");
    }

    return String(val);
}
