#pragma once
// Stand-in for src/logging/LogHandler.h (which pulls in Arduino, LittleFS and
// FreeRTOS). Log calls in code under test compile to no-ops.
#include <cstddef>

class LogHandler {
public:
    static size_t info(const char*, const char*, ...) { return 0; }
    static size_t warning(const char*, const char*, ...) { return 0; }
    static size_t error(const char*, const char*, ...) { return 0; }
    static size_t debug(const char*, const char*, ...) { return 0; }
    static size_t verbose(const char*, const char*, ...) { return 0; }
};
