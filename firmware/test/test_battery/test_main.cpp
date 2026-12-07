/** UT-BA — Conversão de bateria e aviso de bateria fraca (RF09). */
#include <unity.h>

#include "battery_logic.h"
#include "config.h"

using namespace fd;
void setUp() {}
void tearDown() {}

void test_adc_to_battery_mv() {
    TEST_ASSERT_EQUAL(4200, batteryMvFromAdcMv(2100, BATTERY_DIVIDER_RATIO));
    TEST_ASSERT_EQUAL(3700, batteryMvFromAdcMv(1850, BATTERY_DIVIDER_RATIO));
    TEST_ASSERT_EQUAL(0, batteryMvFromAdcMv(-5, BATTERY_DIVIDER_RATIO));
}

void test_max_adc_voltage_below_3v3() {
    // Divisor 100k/100k: 4,2 V -> 2,1 V no ADC (< 3,3 V)
    TEST_ASSERT_TRUE(4200 / BATTERY_DIVIDER_RATIO < 3300);
}

void test_percent_curve() {
    TEST_ASSERT_EQUAL(100, batteryPercentFromMv(4250));
    TEST_ASSERT_EQUAL(100, batteryPercentFromMv(4200));
    TEST_ASSERT_EQUAL(50, batteryPercentFromMv(3830));
    TEST_ASSERT_EQUAL(0, batteryPercentFromMv(3300));
    TEST_ASSERT_EQUAL(0, batteryPercentFromMv(3000));
    // Interpolação e monotonicidade
    int prev = 0;
    for (int mv = 3000; mv <= 4300; mv += 10) {
        const int p = batteryPercentFromMv(mv);
        TEST_ASSERT_TRUE(p >= prev);
        TEST_ASSERT_TRUE(p >= 0 && p <= 100);
        prev = p;
    }
}

void test_low_battery_needs_confirmation() {
    BatteryMonitor m(BATTERY_LOW_MV, BATTERY_LOW_CLEAR_MV, BATTERY_LOW_CONFIRM_READS);
    TEST_ASSERT_EQUAL(BatteryTransition::NONE, m.update(3500));  // pico isolado
    TEST_ASSERT_EQUAL(BatteryTransition::NONE, m.update(3800));  // zera contagem
    for (int i = 0; i < BATTERY_LOW_CONFIRM_READS - 1; ++i) TEST_ASSERT_EQUAL(BatteryTransition::NONE, m.update(3500));
    TEST_ASSERT_EQUAL(BatteryTransition::BECAME_LOW, m.update(3500));
    TEST_ASSERT_TRUE(m.isLow());
}

void test_low_battery_hysteresis_single_notification() {
    BatteryMonitor m(BATTERY_LOW_MV, BATTERY_LOW_CLEAR_MV, 1);
    int lows = 0;
    // Oscila em torno do limiar: só uma transição para fraca
    const int seq[] = {3600, 3540, 3560, 3540, 3600, 3650, 3540};
    for (int v : seq)
        if (m.update(v) == BatteryTransition::BECAME_LOW) lows++;
    TEST_ASSERT_EQUAL(1, lows);
    TEST_ASSERT_EQUAL(BatteryTransition::RECOVERED, m.update(BATTERY_LOW_CLEAR_MV));
    TEST_ASSERT_FALSE(m.isLow());
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_adc_to_battery_mv);
    RUN_TEST(test_max_adc_voltage_below_3v3);
    RUN_TEST(test_percent_curve);
    RUN_TEST(test_low_battery_needs_confirmation);
    RUN_TEST(test_low_battery_hysteresis_single_notification);
    return UNITY_END();
}
