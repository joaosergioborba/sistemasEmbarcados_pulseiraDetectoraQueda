/** UT-DB — Debounce e pressão longa (RF06, RF08). */
#include <unity.h>

#include "config.h"
#include "debounce.h"

using namespace fd;
void setUp() {}
void tearDown() {}

/// Alimenta o debouncer com nível constante de t0 a t1 (passo 1 ms) e conta eventos.
static int feed(Debouncer& d, bool level, uint32_t t0, uint32_t t1, ButtonEvent want, uint32_t* at = nullptr) {
    int n = 0;
    for (uint32_t t = t0; t < t1; ++t) {
        if (d.update(level, t) == want) {
            n++;
            if (at) *at = t;
        }
    }
    return n;
}

void test_bounce_is_filtered() {
    Debouncer d(BUTTON_DEBOUNCE_MS, SOS_HOLD_MS);
    // Repique: alterna a cada 2 ms por 20 ms (menos que o debounce) -> nenhuma pressão
    int presses = 0;
    for (uint32_t t = 0; t < 20; ++t)
        if (d.update((t / 2) % 2 == 0, t) == ButtonEvent::PRESSED) presses++;
    presses += feed(d, false, 20, 100, ButtonEvent::PRESSED);
    TEST_ASSERT_EQUAL(0, presses);
}

void test_press_confirmed_after_debounce() {
    Debouncer d(BUTTON_DEBOUNCE_MS, SOS_HOLD_MS);
    uint32_t at = 0;
    TEST_ASSERT_EQUAL(1, feed(d, true, 100, 200, ButtonEvent::PRESSED, &at));
    TEST_ASSERT_EQUAL_UINT32(100 + BUTTON_DEBOUNCE_MS, at);
}

void test_short_press_release() {
    Debouncer d(BUTTON_DEBOUNCE_MS, SOS_HOLD_MS);
    feed(d, true, 0, 300, ButtonEvent::NONE);
    TEST_ASSERT_EQUAL(1, feed(d, false, 300, 400, ButtonEvent::RELEASED_SHORT));
}

void test_long_press_fires_once() {
    Debouncer d(BUTTON_DEBOUNCE_MS, SOS_HOLD_MS);
    uint32_t at = 0;
    TEST_ASSERT_EQUAL(1, feed(d, true, 0, 5000, ButtonEvent::LONG_PRESS, &at));
    TEST_ASSERT_EQUAL_UINT32(BUTTON_DEBOUNCE_MS + SOS_HOLD_MS, at);
    TEST_ASSERT_EQUAL(1, feed(d, false, 5000, 5100, ButtonEvent::RELEASED_LONG));
}

void test_sos_short_tap_does_not_fire() {
    Debouncer d(BUTTON_DEBOUNCE_MS, SOS_HOLD_MS);
    TEST_ASSERT_EQUAL(0, feed(d, true, 0, SOS_HOLD_MS / 2, ButtonEvent::LONG_PRESS));
    TEST_ASSERT_EQUAL(0, feed(d, false, SOS_HOLD_MS / 2, 3000, ButtonEvent::LONG_PRESS));
}

void test_millis_wraparound() {
    Debouncer d(BUTTON_DEBOUNCE_MS, SOS_HOLD_MS);
    const uint32_t t0 = 0xFFFFFFF0u;
    int presses = 0;
    for (uint32_t i = 0; i < 100; ++i)
        if (d.update(true, t0 + i) == ButtonEvent::PRESSED) presses++;
    TEST_ASSERT_EQUAL(1, presses);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_bounce_is_filtered);
    RUN_TEST(test_press_confirmed_after_debounce);
    RUN_TEST(test_short_press_release);
    RUN_TEST(test_long_press_fires_once);
    RUN_TEST(test_sos_short_tap_does_not_fire);
    RUN_TEST(test_millis_wraparound);
    return UNITY_END();
}
