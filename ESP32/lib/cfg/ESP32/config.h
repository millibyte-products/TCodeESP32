#pragma once
// CONFIG_IDF_TARGET_ESP32
#ifdef MODULE_CURRENT
    // Each build has exactly one target config, chosen by constants.h from
    // CONFIG_IDF_TARGET_*. Include constants.h, never a cfg/<target>/config.h.
    #error "A second target config was included"
#endif
#define MODULE_CURRENT ModuleType::WROOM32
#define MAX_PWM_RESOLUTION 16
#define MAX_TIMERS 8
#define MAX_CHANNELS (MAX_TIMERS << 1)
#define BOARD_TYPE_DEFAULT (uint8_t)BoardType::DEVKIT
#define TASK_CPU_NUM APP_CPU_NUM

