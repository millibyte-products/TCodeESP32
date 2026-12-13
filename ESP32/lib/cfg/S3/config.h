#pragma once
// CONFIG_IDF_TARGET_ESP32S3
#ifdef MODULE_CURRENT
    // Each build has exactly one target config, chosen by constants.h from
    // CONFIG_IDF_TARGET_*. Include constants.h, never a cfg/<target>/config.h.
    #error "A second target config was included"
#endif
#define MODULE_CURRENT ModuleType::S3
#define MAX_PWM_RESOLUTION 14
#define MAX_TIMERS 4
#define MAX_CHANNELS (MAX_TIMERS << 1)
#ifdef S3_ZERO
    #define BOARD_TYPE_DEFAULT (uint8_t)BoardType::ZERO
#else
    #define BOARD_TYPE_DEFAULT (uint8_t)BoardType::N8R8
#endif

#define TASK_CPU_NUM APP_CPU_NUM
