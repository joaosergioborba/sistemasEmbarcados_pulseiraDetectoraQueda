/** UT-WD — Supervisão por heartbeat e classificação da causa de reset (RF12, RF13, RNF11). */
#include <unity.h>

#include "config.h"
#include "heartbeat.h"
#include "reset_reason.h"

using namespace fd;
void setUp() {}
void tearDown() {}

static HeartbeatSupervisor makeSup(uint32_t now, int ids[4]) {
    HeartbeatSupervisor s;
    ids[0] = s.registerTask("Aquisicao", HB_DEADLINE_ACQ_MS, now);
    ids[1] = s.registerTask("Deteccao", HB_DEADLINE_DET_MS, now);
    ids[2] = s.registerTask("AlertaUI", HB_DEADLINE_UI_MS, now);
    ids[3] = s.registerTask("Comunicacao", HB_DEADLINE_COMM_MS, now);
    return s;
}

void test_all_alive_feeds() {
    int id[4];
    HeartbeatSupervisor s = makeSup(0, id);
    // Simula 60 s de operação normal: cada tarefa dá sinal no seu ritmo
    for (uint32_t t = 0; t <= 60000; t += 10) {
        s.beat(id[0], t);                     // 100 Hz
        if (t % 100 == 0) s.beat(id[1], t);   // detecção
        if (t % 20 == 0) s.beat(id[2], t);    // UI
        if (t % 5000 == 0) s.beat(id[3], t);  // comunicação bloqueada até 5 s
        if (t % WDT_SUPERVISOR_PERIOD_MS == 0) TEST_ASSERT_TRUE(s.shouldFeedWatchdog(t));
    }
}

void test_hung_task_stops_feeding() {
    int id[4];
    HeartbeatSupervisor s = makeSup(0, id);
    for (int i = 0; i < 4; ++i) s.beat(id[i], 1000);
    // Detecção trava em t=1000; as outras continuam
    uint32_t stopped_at = 0;
    for (uint32_t t = 1000; t <= 10000; t += 10) {
        s.beat(id[0], t);
        s.beat(id[2], t);
        s.beat(id[3], t);
        if (!s.shouldFeedWatchdog(t) && !stopped_at) stopped_at = t;
    }
    TEST_ASSERT_EQUAL(id[1], s.firstLate(10000));
    TEST_ASSERT_EQUAL_STRING("Deteccao", s.name(s.firstLate(10000)));
    // Parou de alimentar logo após o prazo da tarefa
    TEST_ASSERT_UINT32_WITHIN(10, 1000 + HB_DEADLINE_DET_MS + 10, stopped_at);
    // Pior caso até o reset: prazo + período do supervisor + timeout do TWDT <= RNF11 (TWDT
    // da própria tarefa travada também dispara em WDT_TIMEOUT_S, o que for primeiro)
    TEST_ASSERT_TRUE(WDT_TIMEOUT_S * 1000 + WDT_SUPERVISOR_PERIOD_MS <= RNF11_MAX_RESET_MS);
}

void test_each_critical_task_is_detected() {
    for (int hung = 0; hung < 4; ++hung) {
        int id[4];
        HeartbeatSupervisor s = makeSup(0, id);
        for (uint32_t t = 0; t <= 9000; t += 10)
            for (int k = 0; k < 4; ++k)
                if (k != hung) s.beat(id[k], t);
        TEST_ASSERT_FALSE(s.allAlive(9000));
        TEST_ASSERT_EQUAL(id[hung], s.firstLate(9000));
    }
}

void test_comm_long_block_within_deadline_ok() {
    int id[4];
    HeartbeatSupervisor s = makeSup(0, id);
    // Comunicação fica bloqueada no pior caso de rede (connect + TLS + leitura)
    const uint32_t block = HTTP_CONNECT_TIMEOUT_MS + TLS_HANDSHAKE_TIMEOUT_S * 1000 + HTTP_READ_TIMEOUT_MS;
    for (uint32_t t = 0; t <= block; t += 10) {
        s.beat(id[0], t);
        s.beat(id[1], t);
        s.beat(id[2], t);
    }
    TEST_ASSERT_TRUE(s.allAlive(block));
}

void test_millis_wraparound() {
    int id[4];
    const uint32_t t0 = 0xFFFFFF00u;
    HeartbeatSupervisor s = makeSup(t0, id);
    for (int i = 0; i < 4; ++i) s.beat(id[i], t0 + 400);  // passa por zero
    TEST_ASSERT_TRUE(s.allAlive(t0 + 450));
    TEST_ASSERT_EQUAL_UINT32(50, s.silenceMs(id[0], t0 + 450));
}

void test_register_limit() {
    HeartbeatSupervisor s;
    for (int i = 0; i < HeartbeatSupervisor::MAX_TASKS; ++i) TEST_ASSERT_EQUAL(i, s.registerTask("t", 100, 0));
    TEST_ASSERT_EQUAL(-1, s.registerTask("x", 100, 0));
}

void test_reset_cause_classification() {
    TEST_ASSERT_TRUE(isWatchdogCause(ResetCause::TASK_WDT));
    TEST_ASSERT_TRUE(isWatchdogCause(ResetCause::INT_WDT));
    TEST_ASSERT_TRUE(isWatchdogCause(ResetCause::WDT));
    TEST_ASSERT_FALSE(isWatchdogCause(ResetCause::BROWNOUT));
    TEST_ASSERT_TRUE(isAbnormalCause(ResetCause::BROWNOUT));
    TEST_ASSERT_TRUE(isAbnormalCause(ResetCause::PANIC));
    TEST_ASSERT_FALSE(isAbnormalCause(ResetCause::POWERON));
    TEST_ASSERT_FALSE(isAbnormalCause(ResetCause::SW));
    TEST_ASSERT_EQUAL_STRING("TASK_WDT", resetCauseCode(ResetCause::TASK_WDT));
    // Valores idênticos a esp_reset_reason_t (ESP-IDF 4.4)
    TEST_ASSERT_EQUAL(6, static_cast<int>(ResetCause::TASK_WDT));
    TEST_ASSERT_EQUAL(9, static_cast<int>(ResetCause::BROWNOUT));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_all_alive_feeds);
    RUN_TEST(test_hung_task_stops_feeding);
    RUN_TEST(test_each_critical_task_is_detected);
    RUN_TEST(test_comm_long_block_within_deadline_ok);
    RUN_TEST(test_millis_wraparound);
    RUN_TEST(test_register_limit);
    RUN_TEST(test_reset_cause_classification);
    return UNITY_END();
}
