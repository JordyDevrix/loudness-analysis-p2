#include "dependencies/spring.h"


int main() {
    SproutBoot::ApplicationContext::getInstance()
        .loadConfig()
        .run();

    return 0;
}