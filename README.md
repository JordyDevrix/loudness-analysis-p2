# Loudness Analysis

![Banner](assets/banner.png)

This repository contains the code for the loudness analysis of audiofiles.

## Table of Contents
- [Install & Usage](#install--usage)
- [Application configuration](#application-configuration)
- [Docker](#docker)

## Install & Usage

Pre-requisites:
- CMake 3.20 or higher
- Git
- C++23 compatible compiler
- [vcpkg](https://learn.microsoft.com/en-us/vcpkg/get_started/get-started) for dependency management
- pkg-config for finding the dependencies (should be installed with vcpkg)

Development recommendations:
- [CLion IDE](https://www.jetbrains.com/clion/promo) for development and debugging (other IDEs have not been tested)
- Have vcpkg added to your PATH for easier usage
- Apple Silicon Macbook or Linux (Red Hat) machine for development (Windows has not been tested, but should work with WSL or by using similar commands in PowerShell)

Clone the repository with ssh:

```bash
git clone git@gitlab.inf-hsleiden.nl:org/st/inf/software-engineering-2/25-26-bpset/groep-02/loudness-analysis.git
cd loudness-analysis
```

Make sure the cmake toolchain is exported to the environment variables:

```bash
export CMAKE_TOOLCHAIN_FILE=$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake
```


Install the dependencies with vcpkg:
```bash
vcpkg install
```

Create build directories for the debug and release builds:

```bash
cmake --preset debug && 
cmake --preset release
```

Build the executables for both debug and release builds:

```bash
cmake --build --preset debug &&
cmake --build --preset release
```

Execute the debug build...:

```bash
./build/debug/loudness-analysis
```

...or execute the release build:

```bash
./build/release/loudness-analysis
```

## Application configuration

### Toml and fluent configuration

The `application.toml` file contains the configuration for the application.
It will be automatically loaded in if it is pressent in the resources folder, and the application context has been initialized with `loadConfig()`

```c++
ApplicationContext::getInstance()
    .loadConfig()
```

For the application context, the last value that has been set will be used in the fluent configuration.
This means that if the application context loads toml configuration first but it is overridden by other configuration with fluent configuration, 
the last fluent configurations will be used and override.

```c++
ApplicationContext::getInstance()
    .loadConfig()
    .logLevel(LogLevel::DEBUG)
    .appVersion("v2.0.1-alpha")
    .appName("Loudness Analysis Service")
    .run();
```

### Environment variables

Environment variables can also be used to read environment specific configuration.
The ENV variables are being read in the `Config.cpp` file.

```c++
String envVar = getRequiredEnvVar("API_SECRET_KEY");
```

## Docker

To build the docker image and run it locallly, you can use the following commands:

```bash
docker build -t loudness-analysis:latest .
```

Then after, run the docker container with a port exposed:

```bash
docker run -p 8080:8080 loudness-analysis:latest
```

During startup, the application will create an application context with the necessary configuration, and then start the application. 
The application will be available at `http://localhost:8080` after startup.
When ran from a terminal, the application will log the startup process and any errors that occur during startup as follows:

```terminaloutput
jordy@mac-1 loudness-analysis % ./build/debug/loudness-analysis                                                                            

        _____                        __     ____              __
       / ___/____  _________  __  __/ /_   / __ )____  ____  / /_
       \__ \/ __ \/ ___/ __ \/ / / / __/  / __  / __ \/ __ \/ __/
      ___/ / /_/ / /  / /_/ / /_/ / /_   / /_/ / /_/ / /_/ / /_
     /____/ .___/_/   \____/\__,_/\__/  /_____/\____/\____/\__/
         /_/
    
[2026-06-02 15:37:56] [INFO ] [SproutBoot] Sprout Boot version: 1.0.0
[2026-06-02 15:37:56] [WARN ] [SproutBoot] Error: Environment variable 'LOG_LEVEL' is not set.
[2026-06-02 15:37:56] [WARN ] [SproutBoot] No resources/application.toml found. Using default or manual configurations.
[2026-06-02 15:37:56] [DEBUG] [SproutBoot] Mapped [POST] onto /v1/analysis/file
[2026-06-02 15:37:56] [DEBUG] [SproutBoot] Mapped [GET] onto /v1/dev/test
[2026-06-02 15:37:56] [DEBUG] [SproutBoot] Mapped [GET] onto /v1/dev/test/:index
[2026-06-02 15:37:56] [INFO ] [SproutBoot] Log level: DEBUG
[2026-06-02 15:37:56] [INFO ] [SproutBoot] Application: Loudness Analysis Service version: v1.4.1-3-g3a3f3da
[2026-06-02 15:37:56] [INFO ] [SproutBoot] Server starting on http://0.0.0.0:8080
```