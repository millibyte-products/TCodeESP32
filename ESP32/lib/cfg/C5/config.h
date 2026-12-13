#pragma once
// CONFIG_IDF_TARGET_ESP32C5
#ifdef MODULE_CURRENT
    // Each build has exactly one target config, chosen by constants.h from
    // CONFIG_IDF_TARGET_*. Include constants.h, never a cfg/<target>/config.h.
    #error "A second target config was included"
#endif
#define MODULE_CURRENT ModuleType::C5
#define MAX_PWM_RESOLUTION 16
#define MAX_TIMERS 4
#define MAX_CHANNELS 6
#define BOARD_TYPE_DEFAULT (uint8_t)BoardType::DEVKIT_C5
#define TASK_CPU_NUM PRO_CPU_NUM
// #define CONFIG_PREFIX ="C5"