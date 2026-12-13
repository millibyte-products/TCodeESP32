#pragma once
// CONFIG_IDF_TARGET_ESP32C6
#ifdef MODULE_CURRENT
    // Each build has exactly one target config, chosen by constants.h from
    // CONFIG_IDF_TARGET_*. Include constants.h, never a cfg/<target>/config.h.
    #error "A second target config was included"
#endif
#define MODULE_CURRENT ModuleType::C6
#define MAX_PWM_RESOLUTION 14
#define MAX_TIMERS 6
#define MAX_CHANNELS 6
#define BOARD_TYPE_DEFAULT (uint8_t)BoardType::DEVKIT_C6
#define TASK_CPU_NUM PRO_CPU_NUM