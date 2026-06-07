#include <catch2/catch_test_macros.hpp>

#include "dependencies/spring.h"

TEST_CASE("Logger::fromString parses expected levels", "[logger]")
{
    using namespace SproutBoot;

    REQUIRE(Logger::fromString("debug") == LogLevel::DEBUG);
    REQUIRE(Logger::fromString("INFO") == LogLevel::INFO);
    REQUIRE(Logger::fromString("warning") == LogLevel::WARN);
    REQUIRE(Logger::fromString("err") == LogLevel::ERR);
    REQUIRE(Logger::fromString("anything-else") == LogLevel::INFO);
}

