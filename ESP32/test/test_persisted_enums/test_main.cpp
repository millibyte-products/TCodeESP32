// Pins the numeric value of every enum that is written to settings JSON as an
// integer. Devices in the field keep these numbers across firmware updates, so
// inserting or reordering a member silently changes what a saved setting means
// (e.g. adding a board in the middle of BoardType shifts every board after it,
// and an existing device boots with the wrong pinout).
//
// If one of these fails: append the new member, or give it an explicit value.
// Never renumber an existing member.

#include <unity.h>
#include "enum.h"

#define ASSERT_ENUM(expected, member) \
    TEST_ASSERT_EQUAL_INT_MESSAGE((expected), static_cast<int>(member), #member)

void setUp() {}
void tearDown() {}

// settingConstants.h: BOARD_TYPE_SETTING "boardType"
void test_board_type_values_are_stable()
{
    ASSERT_ENUM(0, BoardType::DEVKIT);
    ASSERT_ENUM(1, BoardType::ZERO);
    ASSERT_ENUM(2, BoardType::N8R8);
    ASSERT_ENUM(3, BoardType::CRIMZZON);
    ASSERT_ENUM(4, BoardType::ISAAC);
    ASSERT_ENUM(5, BoardType::SSR1PCB);
    ASSERT_ENUM(6, BoardType::DEVKIT_C5);
    ASSERT_ENUM(7, BoardType::DEVKIT_C6);
    ASSERT_ENUM(8, BoardType::DEVKIT_E22);
    ASSERT_ENUM(10, BoardType::SSR1PCB_V2);
    ASSERT_ENUM(11, BoardType::SR6PCB);
}

// settingConstants.h: DEVICE_TYPE "deviceType"
void test_device_type_values_are_stable()
{
    ASSERT_ENUM(0, DeviceType::NONE);
    ASSERT_ENUM(1, DeviceType::OSR);
    ASSERT_ENUM(2, DeviceType::SR6);
    ASSERT_ENUM(3, DeviceType::SSR1);
    ASSERT_ENUM(4, DeviceType::SSR2);
    ASSERT_ENUM(5, DeviceType::TVIBE);
}

// settingConstants.h: MOTOR_TYPE_SETTING "motorType"
void test_motor_type_values_are_stable()
{
    ASSERT_ENUM(0, MotorType::Servo);
    ASSERT_ENUM(1, MotorType::BLDC);
}

// settingConstants.h: TCODE_VERSION_SETTING "TCodeVersion"
void test_tcode_version_values_are_stable()
{
    ASSERT_ENUM(0, TCodeVersion::v0_3);
    ASSERT_ENUM(1, TCodeVersion::v0_4);
}

// settingConstants.h: LOG_LEVEL_SETTING "logLevel"
void test_log_level_values_are_stable()
{
    ASSERT_ENUM(0, LogLevel::NONE);
    ASSERT_ENUM(1, LogLevel::ERROR);
    ASSERT_ENUM(2, LogLevel::WARNING);
    ASSERT_ENUM(3, LogLevel::INFO);
    ASSERT_ENUM(4, LogLevel::DEBUG);
    ASSERT_ENUM(5, LogLevel::VERBOSE);
}

// settingConstants.h: WIFI_BAND_SETTING "wifiBand"
void test_wifi_band_values_are_stable()
{
    ASSERT_ENUM(0, WifiBand::AUTO);
    ASSERT_ENUM(1, WifiBand::MODE24ghz);
    ASSERT_ENUM(2, WifiBand::MODE5ghz);
    ASSERT_ENUM(3, WifiBand::MODE6ghz);
}

// settingConstants.h: BLE_DEVICE_TYPE "bleDeviceType", BLE_LOVE_DEVICE_TYPE "bleLoveDeviceType"
void test_ble_device_type_values_are_stable()
{
    ASSERT_ENUM(0, BLEDeviceType::TCODE);
    ASSERT_ENUM(1, BLEDeviceType::LOVE);
    ASSERT_ENUM(2, BLEDeviceType::HC);
    ASSERT_ENUM(0, BLELoveDeviceType::EDGE);
}

// settingConstants.h: BLDC_MOTORA_ENCODER "BLDC_Encoder"
void test_bldc_encoder_type_values_are_stable()
{
    ASSERT_ENUM(0, BLDCEncoderType::NONE);
    ASSERT_ENUM(1, BLDCEncoderType::MT6701);
    ASSERT_ENUM(2, BLDCEncoderType::SPI);
    ASSERT_ENUM(3, BLDCEncoderType::PWM);
}

int main(int, char **)
{
    UNITY_BEGIN();
    RUN_TEST(test_board_type_values_are_stable);
    RUN_TEST(test_device_type_values_are_stable);
    RUN_TEST(test_motor_type_values_are_stable);
    RUN_TEST(test_tcode_version_values_are_stable);
    RUN_TEST(test_log_level_values_are_stable);
    RUN_TEST(test_wifi_band_values_are_stable);
    RUN_TEST(test_ble_device_type_values_are_stable);
    RUN_TEST(test_bldc_encoder_type_values_are_stable);
    return UNITY_END();
}
