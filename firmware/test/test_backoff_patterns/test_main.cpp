/** UT-BO — Backoff de reenvio (RF10); UT-PT — padrões de alerta (RF05). */
#include <unity.h>

#include "backoff.h"
#include "config.h"
#include "patterns.h"

using namespace fd;
void setUp() {}
void tearDown() {}

void test_backoff_doubles_until_max() {
    Backoff b(RETRY_BASE_MS, RETRY_MAX_MS);
    TEST_ASSERT_EQUAL_UINT32(5000, b.nextDelayMs());
    TEST_ASSERT_EQUAL_UINT32(10000, b.nextDelayMs());
    TEST_ASSERT_EQUAL_UINT32(20000, b.nextDelayMs());
    for (int i = 0; i < 50; ++i) TEST_ASSERT_TRUE(b.nextDelayMs() <= RETRY_MAX_MS);
    TEST_ASSERT_EQUAL_UINT32(RETRY_MAX_MS, b.nextDelayMs());
    b.reset();
    TEST_ASSERT_EQUAL_UINT32(RETRY_BASE_MS, b.nextDelayMs());
}

// Durante toda a janela de cancelamento, buzzer, LED vermelho e vibração são acionados (RF05)
void test_alarm_uses_all_outputs() {
    uint32_t buz = 0, red = 0, vib = 0, steps = 0;
    for (uint32_t t = 0; t < CANCEL_WINDOW_MS; t += 10, ++steps) {
        UiOutputs o = patternOutputs(UiPattern::ALARM, t);
        buz += o.buzzer;
        red += o.red;
        vib += o.vibration;
        TEST_ASSERT_FALSE(o.green);
    }
    // Ciclo de trabalho ~50% em cada saída e ativação em todo segundo da janela
    TEST_ASSERT_UINT32_WITHIN(steps / 10, steps / 2, buz);
    TEST_ASSERT_UINT32_WITHIN(steps / 10, steps / 2, red);
    TEST_ASSERT_UINT32_WITHIN(steps / 10, steps / 2, vib);
    for (uint32_t s = 0; s < CANCEL_WINDOW_MS / 1000; ++s)
        TEST_ASSERT_TRUE(patternOutputs(UiPattern::ALARM, s * 1000).buzzer);
    TEST_ASSERT_EQUAL_UINT32(0, patternDurationMs(UiPattern::ALARM));  // contínuo até cancelar/enviar
}

void test_alarm_starts_immediately() {
    // RNF01: no primeiro instante do padrão o alarme já está ativo
    UiOutputs o = patternOutputs(UiPattern::ALARM, 0);
    TEST_ASSERT_TRUE(o.buzzer && o.red && o.vibration);
}

void test_idle_blink() {
    TEST_ASSERT_TRUE(patternOutputs(UiPattern::IDLE, 50).green);
    TEST_ASSERT_FALSE(patternOutputs(UiPattern::IDLE, 500).green);
    TEST_ASSERT_TRUE(patternOutputs(UiPattern::IDLE, 5050).green);
    TEST_ASSERT_FALSE(patternOutputs(UiPattern::IDLE, 50).buzzer);
}

void test_transient_durations() {
    TEST_ASSERT_EQUAL_UINT32(2000, patternDurationMs(UiPattern::SENT_OK));
    TEST_ASSERT_EQUAL_UINT32(1500, patternDurationMs(UiPattern::CANCELLED));
    TEST_ASSERT_EQUAL_UINT32(3000, patternDurationMs(UiPattern::SOS_ACK));
}

void test_background_priority() {
    TEST_ASSERT_EQUAL(UiPattern::SENSOR_FAULT, backgroundPattern(true, true, true));
    TEST_ASSERT_EQUAL(UiPattern::SEND_PENDING, backgroundPattern(false, true, true));
    TEST_ASSERT_EQUAL(UiPattern::LOW_BATTERY, backgroundPattern(false, false, true));
    TEST_ASSERT_EQUAL(UiPattern::IDLE, backgroundPattern(false, false, false));
}

void test_low_battery_beep_period() {
    int beeps = 0;
    bool prev = false;
    for (uint32_t t = 0; t < 180000; t += 10) {
        bool b = patternOutputs(UiPattern::LOW_BATTERY, t).buzzer;
        if (b && !prev) beeps++;
        prev = b;
    }
    TEST_ASSERT_EQUAL(3, beeps);  // um bipe por minuto
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_backoff_doubles_until_max);
    RUN_TEST(test_alarm_uses_all_outputs);
    RUN_TEST(test_alarm_starts_immediately);
    RUN_TEST(test_idle_blink);
    RUN_TEST(test_transient_durations);
    RUN_TEST(test_background_priority);
    RUN_TEST(test_low_battery_beep_period);
    return UNITY_END();
}
