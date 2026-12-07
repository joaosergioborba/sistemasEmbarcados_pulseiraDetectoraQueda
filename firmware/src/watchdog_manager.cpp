/**
 * @file watchdog_manager.cpp
 * @brief Watchdog em duas camadas (RF12, RNF11):
 *
 *  1. Task Watchdog Timer (TWDT) do ESP-IDF, com panic=true (reinicia o chip).
 *     Cada tarefa crítica está inscrita e chama esp_task_wdt_reset() somente
 *     ao concluir um ciclo válido. Se travar, o TWDT dispara em WDT_TIMEOUT_S.
 *  2. Heartbeats: a tarefa supervisora (também inscrita no TWDT) só se alimenta
 *     se TODAS as tarefas críticas deram sinal dentro do seu prazo. Isso detecta
 *     tarefas "vivas, mas atrasadas" (ex.: presas em retentativas) e garante
 *     que um único ponto (supervisora) concentre a decisão.
 *
 * Nenhum timer/ISR alimenta o watchdog: um travamento real sempre é detectado.
 */
#include "watchdog_manager.h"

#include <esp_system.h>
#include <esp_task_wdt.h>

#include "config.h"
#include "heartbeat.h"
#include "log_codes.h"

void appServiceSerial();  // definido em main.cpp (comandos de depuração)

namespace wdt {

namespace {
fd::HeartbeatSupervisor g_hb;
int g_hbId[TASK_CRITICAL_COUNT] = {-1, -1, -1, -1};
constexpr uint32_t DEADLINES_MS[TASK_CRITICAL_COUNT] = {HB_DEADLINE_ACQ_MS, HB_DEADLINE_DET_MS, HB_DEADLINE_UI_MS,
                                                         HB_DEADLINE_COMM_MS};
constexpr uint32_t BOOT_MAGIC = 0x46444243;  // "FDBC"
constexpr const char* KEY_BOOT = "bootcnt";

struct BootCounters {
    uint32_t magic;
    uint32_t boots;
    uint32_t wdt;
    uint32_t brownout;
    uint32_t panic;
};
}  // namespace

const char* taskName(TaskId id) {
    static const char* const NAMES[TASK_CRITICAL_COUNT] = {"Aquisicao", "Deteccao", "AlertaUI", "Comunicacao"};
    return id < TASK_CRITICAL_COUNT ? NAMES[id] : "?";
}

BootInfo handleBoot(fd::IKeyValueStore& store) {
    const fd::ResetCause cause = static_cast<fd::ResetCause>(esp_reset_reason());
    BootCounters bc;
    if (!store.load(KEY_BOOT, &bc, sizeof(bc)) || bc.magic != BOOT_MAGIC) bc = {BOOT_MAGIC, 0, 0, 0, 0};
    bc.boots++;
    if (fd::isWatchdogCause(cause)) bc.wdt++;
    if (cause == fd::ResetCause::BROWNOUT) bc.brownout++;
    if (cause == fd::ResetCause::PANIC) bc.panic++;
    if (!store.save(KEY_BOOT, &bc, sizeof(bc))) LOGE(E08_NVS_FAIL, "falha ao gravar contadores de boot");
    LOGI("[BOOT] causa=%s (%s) boots=%lu wdt=%lu brownout=%lu panic=%lu", fd::resetCauseCode(cause),
         fd::resetCauseDescription(cause), (unsigned long)bc.boots, (unsigned long)bc.wdt,
         (unsigned long)bc.brownout, (unsigned long)bc.panic);
    return {cause, bc.boots, bc.wdt, bc.brownout, bc.panic};
}

bool begin() {
    // No ESP-IDF 4.4, se o TWDT já estiver ativo (padrão do Arduino), esta chamada
    // apenas atualiza o timeout e a ação de pânico.
    const esp_err_t err = esp_task_wdt_init(WDT_TIMEOUT_S, true);
    const uint32_t now = millis();
    for (int i = 0; i < TASK_CRITICAL_COUNT; ++i)
        g_hbId[i] = g_hb.registerTask(taskName(static_cast<TaskId>(i)), DEADLINES_MS[i], now);
    LOGI("Watchdog: TWDT %d s (panic/reset), supervisor a cada %d ms, prazos HB acq=%d det=%d ui=%d comm=%d ms",
         WDT_TIMEOUT_S, WDT_SUPERVISOR_PERIOD_MS, HB_DEADLINE_ACQ_MS, HB_DEADLINE_DET_MS, HB_DEADLINE_UI_MS,
         HB_DEADLINE_COMM_MS);
    return err == ESP_OK;
}

void subscribeCurrentTask(TaskId id) {
    esp_task_wdt_add(nullptr);
    feed(id);
}

void feed(TaskId id) {
    esp_task_wdt_reset();
    g_hb.beat(g_hbId[id], millis());
}

void supervisorTask(void*) {
    esp_task_wdt_add(nullptr);
    bool reported = false;
    TickType_t last = xTaskGetTickCount();
    for (;;) {
        const uint32_t now = millis();
        const int late = g_hb.firstLate(now);
        if (late < 0) {
            esp_task_wdt_reset();  // todas vivas: alimenta
            reported = false;
        } else if (!reported) {
            LOGE(E10_HEARTBEAT_LATE, "tarefa %s sem heartbeat ha %lu ms (prazo %lu ms): supervisor parou de alimentar o watchdog",
                 g_hb.name(late), (unsigned long)g_hb.silenceMs(late, now), (unsigned long)DEADLINES_MS[late]);
            reported = true;
        }
        appServiceSerial();
        vTaskDelayUntil(&last, pdMS_TO_TICKS(WDT_SUPERVISOR_PERIOD_MS));
    }
}

void selftestCheck(TaskId id) {
#ifdef WDT_SELFTEST
    if (static_cast<int>(id) == (WDT_SELFTEST) && millis() > WDT_SELFTEST_DELAY_MS) {
        LOGI("[WDT_SELFTEST] travando tarefa %s em t=%lu ms (reset esperado em <= %d ms)", taskName(id),
             (unsigned long)millis(), RNF11_MAX_RESET_MS);
        Serial.flush();
        for (;;) {
            vTaskDelay(pdMS_TO_TICKS(100));  // simula deadlock: nunca mais alimenta TWDT nem heartbeat
        }
    }
#else
    (void)id;
#endif
}

}  // namespace wdt
