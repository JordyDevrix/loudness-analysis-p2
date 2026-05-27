# Loudness Analysis

This repository contains the code for the loudness analysis of audiofiles.

## Install & Usage

To run and develop this API locally, you have to make sure CMake and git is installed on your system.

Clone the repository with ssh:

```bash
git clone git@gitlab.inf-hsleiden.nl:org/st/inf/software-engineering-2/25-26-bpset/groep-02/loudness-analysis.git
cd loudness-analysis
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
./build/debug/loudness_analysis
```

...or execute the release build:

```bash
./build/release/loudness_analysis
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

