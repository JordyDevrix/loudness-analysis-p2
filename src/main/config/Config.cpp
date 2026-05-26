#include <iostream>
#include <cstdlib>
#include <string>
#include "../dependencies/spring.h"

int config() {
    // Attempt to read the secret from the environment
    const char* api_key_env = std::getenv("MY_API_KEY");

    if (api_key_env == nullptr) {
        std::cerr << "Error: MY_API_KEY environment variable is not set." << std::endl;
        return 1;
    }

    SproutBoot::String api_key(api_key_env);

    // Use the API key...
    SproutBoot::Logger::debug("Successfully read API key from environment");

    return 0;
}
