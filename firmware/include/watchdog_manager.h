/**
 * @file watchdog_manager.h
 * @brief Watchdog: TWDT do ESP-IDF + supervisão por heartbeat + registro da
 *        causa de reinício (RF12, RF13, RNF11).
 */
#pragma once
#include <stdint.h>

#include "app.h"
#include "reset_reason.h"

namespace wdt {

struct BootInfo {
    fd::ResetCause cause;
    uint32_t bootCount;
    uint32_t wdtCount;
    uint32_t brownoutCount;
    uint32_t panicCount;
};

/// Lê esp_reset_reason(), atualiza contadores na NVS e registra no log.
BootInfo handleBoot(fd::IKeyValueStore& store);
/// Configura o TWDT (WDT_TIMEOUT_S, panic=true) e registra os heartbeats.
bool begin();
/// Inscreve a tarefa chamadora no TWDT (chamar no início de cada tarefa crítica).
void subscribeCurrentTask(TaskId id);
/// Sinal de vida: alimenta o TWDT da tarefa e marca o heartbeat. Chamar SOMENTE
/// ao final de um ciclo válido de trabalho.
void feed(TaskId id);
/// Tarefa supervisora (alimenta o TWDT só se todas as críticas estiverem vivas).
void supervisorTask(void* arg);
/// Modo de teste (-DWDT_SELFTEST=<id>): trava a tarefa indicada após WDT_SELFTEST_DELAY_MS.
void selftestCheck(TaskId id);
const char* taskName(TaskId id);

}  // namespace wdt
