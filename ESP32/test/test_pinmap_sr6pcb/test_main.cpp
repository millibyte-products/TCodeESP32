// SR6PCB pin map checks. The board is fixed hardware, so a wrong GPIO here is
// a dead output or two outputs fighting over one pin, and nothing at compile
// time catches it.
//
// test_documented_pinout mirrors the table above PinMapSR6PCB in lib/pinMap.h.
// If the board changes, update the table, the pin map and this test together.

#define CONFIG_IDF_TARGET_ESP32S3 1
#define MOTOR_TYPE_SERVO

#include <unity.h>
#include <set>
#include <string>
#include <vector>
#include "pinMap.h"

struct NamedPin {
    const char* name;
    int pin;
};

static PinMapSR6PCB* pins()
{
    PinMapSR6PCB* map = PinMapSR6PCB::getInstance();
    map->overideDefaults();
    return map;
}

// Every GPIO the firmware drives or reads on this board, -1 entries included.
static std::vector<NamedPin> allPins(PinMapSR6PCB* m)
{
    return {
        {"leftServo", m->leftServo()},
        {"rightServo", m->rightServo()},
        {"leftUpperServo", m->leftUpperServo()},
        {"rightUpperServo", m->rightUpperServo()},
        {"pitchLeft", m->pitchLeft()},
        {"pitchRight", m->pitchRight()},
        {"twist", m->twist()},
        {"valve", m->valve()},
        {"squeeze", m->squeeze()},
        {"vibe0", m->vibe0()},
        {"vibe1", m->vibe1()},
        {"vibe2", m->vibe2()},
        {"vibe3", m->vibe3()},
        {"lubeButton", m->lubeButton()},
        {"caseFan", m->caseFan()},
        {"heater", m->heater()},
        {"sleeveTemp", m->sleeveTemp()},
        {"internalTemp", m->internalTemp()},
        {"twistFeedBack", m->twistFeedBack()},
        {"displayReset", m->displayReset()},
        {"i2cSda", m->i2cSda()},
        {"i2cScl", m->i2cScl()},
        {"VMOTOR_ENABLE_PIN", PinMapSR6PCB::VMOTOR_ENABLE_PIN},
        {"SENSE_3V3_PIN", PinMapSR6PCB::SENSE_3V3_PIN},
        {"SENSE_5V_PIN", PinMapSR6PCB::SENSE_5V_PIN},
        {"SENSE_VBUS_PIN", PinMapSR6PCB::SENSE_VBUS_PIN},
        {"SENSE_VMOTOR_PIN", PinMapSR6PCB::SENSE_VMOTOR_PIN},
    };
}

void setUp() {}
void tearDown() {}

void test_instance_is_sr6_on_sr6pcb()
{
    PinMapSR6PCB* m = pins();
    TEST_ASSERT_EQUAL_INT((int)DeviceType::SR6, (int)m->deviceType());
    TEST_ASSERT_EQUAL_INT((int)BoardType::SR6PCB, (int)m->boardType());
}

void test_documented_pinout()
{
    PinMapSR6PCB* m = pins();
    TEST_ASSERT_EQUAL_INT_MESSAGE(38, m->leftServo(), "leftServo");
    TEST_ASSERT_EQUAL_INT_MESSAGE(35, m->rightServo(), "rightServo");
    TEST_ASSERT_EQUAL_INT_MESSAGE(37, m->leftUpperServo(), "leftUpperServo");
    TEST_ASSERT_EQUAL_INT_MESSAGE(48, m->rightUpperServo(), "rightUpperServo");
    TEST_ASSERT_EQUAL_INT_MESSAGE(36, m->pitchLeft(), "pitchLeft");
    TEST_ASSERT_EQUAL_INT_MESSAGE(47, m->pitchRight(), "pitchRight");
    TEST_ASSERT_EQUAL_INT_MESSAGE(14, m->twist(), "twist");
    TEST_ASSERT_EQUAL_INT_MESSAGE(21, m->valve(), "valve");
    TEST_ASSERT_EQUAL_INT_MESSAGE(8, m->vibe1(), "vibe1");
    TEST_ASSERT_EQUAL_INT_MESSAGE(18, m->vibe3(), "vibe3");
    TEST_ASSERT_EQUAL_INT_MESSAGE(13, m->lubeButton(), "lubeButton");
    TEST_ASSERT_EQUAL_INT_MESSAGE(2, m->i2cSda(), "i2cSda");
    TEST_ASSERT_EQUAL_INT_MESSAGE(1, m->i2cScl(), "i2cScl");
    TEST_ASSERT_EQUAL_INT_MESSAGE(15, PinMapSR6PCB::VMOTOR_ENABLE_PIN, "VMOTOR_ENABLE_PIN");
}

void test_unfitted_outputs_are_disabled()
{
    PinMapSR6PCB* m = pins();
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, m->squeeze(), "squeeze");
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, m->vibe0(), "vibe0");
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, m->vibe2(), "vibe2");
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, m->caseFan(), "caseFan");
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, m->heater(), "heater");
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, m->sleeveTemp(), "sleeveTemp");
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, m->internalTemp(), "internalTemp");
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, m->twistFeedBack(), "twistFeedBack");
}

void test_no_gpio_is_used_twice()
{
    std::set<int> seen;
    for (const NamedPin& p : allPins(pins())) {
        if (p.pin < 0)
            continue;
        std::string msg = std::string(p.name) + " reuses GPIO" + std::to_string(p.pin);
        TEST_ASSERT_TRUE_MESSAGE(seen.insert(p.pin).second, msg.c_str());
    }
}

// ESP32-S3: GPIO0-21 and GPIO26-48 exist. GPIO26-32 are the SPI flash bus on
// every module, so they are never usable. GPIO33-37 are octal PSRAM on R8
// modules; SR6PCB has no PSRAM, so they are free here. GPIO0, 3, 45 and 46 are
// strapping pins: a load on them can change how the chip boots.
void test_every_gpio_is_usable_on_s3_without_psram()
{
    const std::set<int> strapping = {0, 3, 45, 46};
    for (const NamedPin& p : allPins(pins())) {
        if (p.pin < 0)
            continue;
        std::string msg = std::string(p.name) + " on GPIO" + std::to_string(p.pin);
        const bool exists = (p.pin <= 21) || (p.pin >= 33 && p.pin <= 48);
        TEST_ASSERT_TRUE_MESSAGE(exists, (msg + " is not a usable S3 GPIO").c_str());
        TEST_ASSERT_TRUE_MESSAGE(strapping.count(p.pin) == 0, (msg + " is a strapping pin").c_str());
    }
}

// The rail sense dividers are read through ADC1 (GPIO1-10 on the S3); ADC2 is
// unavailable while Wi-Fi is running.
void test_sense_pins_are_on_adc1()
{
    const int sense[] = {
        PinMapSR6PCB::SENSE_3V3_PIN,
        PinMapSR6PCB::SENSE_5V_PIN,
        PinMapSR6PCB::SENSE_VBUS_PIN,
        PinMapSR6PCB::SENSE_VMOTOR_PIN,
    };
    for (int pin : sense) {
        TEST_ASSERT_TRUE_MESSAGE(pin >= 1 && pin <= 10, ("GPIO" + std::to_string(pin) + " is not ADC1").c_str());
    }
}

int main(int, char**)
{
    UNITY_BEGIN();
    RUN_TEST(test_instance_is_sr6_on_sr6pcb);
    RUN_TEST(test_documented_pinout);
    RUN_TEST(test_unfitted_outputs_are_disabled);
    RUN_TEST(test_no_gpio_is_used_twice);
    RUN_TEST(test_every_gpio_is_usable_on_s3_without_psram);
    RUN_TEST(test_sense_pins_are_on_adc1);
    return UNITY_END();
}
