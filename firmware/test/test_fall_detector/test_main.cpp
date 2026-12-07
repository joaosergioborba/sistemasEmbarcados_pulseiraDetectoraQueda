/**
 * UT-FD — Testes do algoritmo/máquina de estados (RF02–RF08, RNF01).
 * Executar: pio test -e native -f test_fall_detector
 */
#include <unity.h>

#include "../signal_gen.h"
#include "config.h"
#include "fall_detector.h"

using namespace fd;

void setUp() {}
void tearDown() {}

// UT-FD-01: SVM calculado corretamente (RF02)
void test_svm_value() {
    FallDetector d;
    d.update({0, 0.6f, 0.0f, 0.8f, 0, 0, 0});
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.0f, d.svm());
    d.update({10, 3.0f, 4.0f, 0.0f, 0, 0, 0});
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 5.0f, d.svm());
}

// UT-FD-02: impacto acima do limiar entra em IMPACTO na mesma amostra (RF03)
void test_impact_detected_same_sample() {
    FallDetector d;
    auto s = sig::generate({sig::still(1000, 0)});
    sig::run(d, s);
    TEST_ASSERT_EQUAL(DetectorEvent::IMPACT_DETECTED, d.update({1000, IMPACT_THRESHOLD_G + 0.1f, 0, 0, 0, 0, 0}));
    TEST_ASSERT_EQUAL(FallState::IMPACTO, d.state());
}

// UT-FD-03: limiar é configurável (RF03)
void test_threshold_configurable() {
    FallDetectorConfig c = FallDetectorConfig::defaults();
    c.impact_threshold_g = 4.0f;
    FallDetector d(c);
    TEST_ASSERT_EQUAL(DetectorEvent::NONE, d.update({0, 3.5f, 0, 0, 0, 0, 0}));
    TEST_ASSERT_EQUAL(DetectorEvent::IMPACT_DETECTED, d.update({10, 4.5f, 0, 0, 0, 0, 0}));
}

// UT-FD-04: queda sintética (frente) é confirmada (RF04)
void test_synthetic_fall_confirmed() {
    FallDetector d;
    auto r = sig::run(d, sig::generate(sig::fall(3.5f, 90.0f)));
    TEST_ASSERT_EQUAL(1, r.impacts);
    TEST_ASSERT_EQUAL(1, r.confirmed);
    TEST_ASSERT_EQUAL(FallState::ALERTA_PENDENTE, d.state());
    TEST_ASSERT_TRUE(d.lastFallHadFreefall());
    TEST_ASSERT_TRUE(d.lastOrientationChange() >= ORIENTATION_CHANGE_MIN_DEG);
}

// UT-FD-04b: quedas para trás e laterais (ângulo negativo / outro eixo de rotação) também
void test_backward_fall_confirmed() {
    FallDetector d;
    auto r = sig::run(d, sig::generate(sig::fall(3.0f, -85.0f), 7));
    TEST_ASSERT_EQUAL(1, r.confirmed);
}

// UT-FD-05: atividades cotidianas não geram alarme (RF04, especificidade)
void test_adl_sit_down_no_alarm() {
    FallDetector d;
    auto r = sig::run(d, sig::generate(sig::sitDown(2.8f), 3));
    TEST_ASSERT_EQUAL(1, r.impacts);  // passa o limiar de impacto...
    TEST_ASSERT_EQUAL(0, r.confirmed);  // ...mas a orientação não muda o suficiente
    TEST_ASSERT_EQUAL(1, r.discarded);
    TEST_ASSERT_EQUAL(FallState::MONITORANDO, d.state());
}

void test_adl_lie_down_no_alarm() {
    FallDetector d;
    auto r = sig::run(d, sig::generate(sig::lieDownSlowly(), 4));
    TEST_ASSERT_EQUAL(0, r.impacts);
    TEST_ASSERT_EQUAL(0, r.confirmed);
}

void test_adl_walk_no_alarm() {
    FallDetector d;
    auto r = sig::run(d, sig::generate(sig::walk(20000), 5));
    TEST_ASSERT_EQUAL(0, r.confirmed);
}

void test_adl_jump_no_alarm() {
    FallDetector d;
    auto r = sig::run(d, sig::generate(sig::jump(), 6));
    TEST_ASSERT_EQUAL(0, r.confirmed);
}

void test_adl_squat_no_alarm() {
    // Agachar: inclinação moderada do tronco (~35°), sem impacto relevante
    FallDetector d;
    auto r = sig::run(d, sig::generate({sig::still(2000, 0),
                                        {1200, 35.0f, [](uint32_t t) { return 1.0f + 0.25f * sinf(t * 0.005f); }},
                                        sig::still(3000, 35.0f),
                                        {1200, 0.0f, sig::constMag(1.1f)},
                                        sig::still(2000, 0)},
                                       8));
    TEST_ASSERT_EQUAL(0, r.confirmed);
}

// UT-FD-06: queda seguida de movimento (levantou) é descartada (RF04)
void test_fall_then_get_up_discarded() {
    FallDetector d;
    auto r = sig::run(d, sig::generate(sig::fallAndGetUp(), 9));
    TEST_ASSERT_EQUAL(0, r.confirmed);
    TEST_ASSERT_EQUAL(FallState::MONITORANDO, d.state());
}

// UT-FD-07: confirmação ocorre após settle + janela de inatividade (RF04)
void test_confirmation_timing() {
    FallDetector d;
    auto samples = sig::generate(sig::fall());
    uint32_t impact_t = 0;
    uint32_t confirm_t = 0;
    for (auto& s : samples) {
        auto ev = d.update(s);
        if (ev == DetectorEvent::IMPACT_DETECTED) impact_t = s.t_ms;
        if (ev == DetectorEvent::FALL_CONFIRMED) confirm_t = s.t_ms;
    }
    const uint32_t expected = POST_IMPACT_SETTLE_MS + INACTIVITY_WINDOW_MS;
    TEST_ASSERT_UINT32_WITHIN(2 * sig::DT_MS, expected, confirm_t - impact_t);
}

// UT-FD-08: janela de cancelamento expira em CANCEL_WINDOW_MS e o alerta é emitido na
// própria amostra da confirmação (latência algorítmica zero; RF05, RNF01)
void test_cancel_window_timeout() {
    FallDetector d;
    auto r = sig::run(d, sig::generate(sig::fall(3.5f, 90.0f, 4000)));
    TEST_ASSERT_EQUAL(1, r.confirmed);
    TEST_ASSERT_TRUE(d.cancelRemainingMs(r.last_t) > 0);
    // Continua deitado até o fim da janela
    auto more = sig::generate({sig::still(CANCEL_WINDOW_MS + 500, 90.0f)}, 11, 0.02f, 0.5f, 90.0f, r.last_t + 10);
    auto r2 = sig::run(d, more);
    TEST_ASSERT_EQUAL(1, r2.timeouts);
    TEST_ASSERT_UINT32_WITHIN(sig::DT_MS, CANCEL_WINDOW_MS, r2.timeout_t - r.confirm_t);
    TEST_ASSERT_EQUAL(FallState::ENVIANDO, d.state());
    d.notifySent();
    TEST_ASSERT_EQUAL(FallState::MONITORANDO, d.state());
}

// UT-FD-08b: o temporizador funciona mesmo sem amostras (sensor parou) via tick()
void test_cancel_window_tick_without_samples() {
    FallDetector d;
    auto r = sig::run(d, sig::generate(sig::fall(3.5f, 90.0f, 4000)));
    TEST_ASSERT_EQUAL(DetectorEvent::NONE, d.tick(r.confirm_t + CANCEL_WINDOW_MS - 1));
    TEST_ASSERT_EQUAL(DetectorEvent::ALERT_TIMEOUT_SEND, d.tick(r.confirm_t + CANCEL_WINDOW_MS));
}

// UT-FD-09: cancelamento dentro da janela (RF06)
void test_cancel_within_window() {
    FallDetector d;
    auto r = sig::run(d, sig::generate(sig::fall(3.5f, 90.0f, 4000)));
    TEST_ASSERT_EQUAL(FallState::ALERTA_PENDENTE, d.state());
    TEST_ASSERT_TRUE(d.cancel(r.confirm_t + 5000));
    TEST_ASSERT_EQUAL(FallState::MONITORANDO, d.state());
    // Nenhum envio depois, mesmo passando o tempo da janela
    auto more = sig::generate({sig::still(CANCEL_WINDOW_MS + 1000, 90.0f)}, 12, 0.02f, 0.5f, 90.0f, r.last_t + 10);
    auto r2 = sig::run(d, more);
    TEST_ASSERT_EQUAL(0, r2.timeouts);
    TEST_ASSERT_EQUAL(0, r2.confirmed);  // deitado e imóvel, sem novo impacto: não realarma
}

void test_cancel_outside_window_ignored() {
    FallDetector d;
    TEST_ASSERT_FALSE(d.cancel(100));
    TEST_ASSERT_EQUAL(FallState::MONITORANDO, d.state());
}

// UT-FD-10: SOS a partir de qualquer estado, inclusive durante o alerta (RF08)
void test_sos_from_monitoring() {
    FallDetector d;
    TEST_ASSERT_TRUE(d.triggerSos(10));
    TEST_ASSERT_EQUAL(FallState::SOS, d.state());
    TEST_ASSERT_FALSE(d.triggerSos(20));  // repetido não duplica
    d.notifySent();
    TEST_ASSERT_EQUAL(FallState::MONITORANDO, d.state());
}

void test_sos_during_alert() {
    FallDetector d;
    sig::run(d, sig::generate(sig::fall(3.5f, 90.0f, 4000)));
    TEST_ASSERT_EQUAL(FallState::ALERTA_PENDENTE, d.state());
    TEST_ASSERT_TRUE(d.triggerSos(99999));
    TEST_ASSERT_EQUAL(FallState::SOS, d.state());
    TEST_ASSERT_EQUAL(0u, d.cancelRemainingMs(99999));
}

// Exigência opcional de queda livre
void test_require_freefall_option() {
    FallDetectorConfig c = FallDetectorConfig::defaults();
    c.require_freefall = true;
    FallDetector d(c);
    auto r = sig::run(d, sig::generate(sig::sitDown(3.0f), 13));  // sem queda livre
    TEST_ASSERT_EQUAL(0, r.impacts);
    FallDetector d2(c);
    auto r2 = sig::run(d2, sig::generate(sig::fall()));
    TEST_ASSERT_EQUAL(1, r2.confirmed);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_svm_value);
    RUN_TEST(test_impact_detected_same_sample);
    RUN_TEST(test_threshold_configurable);
    RUN_TEST(test_synthetic_fall_confirmed);
    RUN_TEST(test_backward_fall_confirmed);
    RUN_TEST(test_adl_sit_down_no_alarm);
    RUN_TEST(test_adl_lie_down_no_alarm);
    RUN_TEST(test_adl_walk_no_alarm);
    RUN_TEST(test_adl_jump_no_alarm);
    RUN_TEST(test_adl_squat_no_alarm);
    RUN_TEST(test_fall_then_get_up_discarded);
    RUN_TEST(test_confirmation_timing);
    RUN_TEST(test_cancel_window_timeout);
    RUN_TEST(test_cancel_window_tick_without_samples);
    RUN_TEST(test_cancel_within_window);
    RUN_TEST(test_cancel_outside_window_ignored);
    RUN_TEST(test_sos_from_monitoring);
    RUN_TEST(test_sos_during_alert);
    RUN_TEST(test_require_freefall_option);
    return UNITY_END();
}
