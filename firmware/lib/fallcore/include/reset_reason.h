/**
 * @file reset_reason.h
 * @brief Classificação das causas de reinício (RF13). Os valores numéricos são
 *        idênticos a esp_reset_reason_t do ESP-IDF 4.4, permitindo conversão direta.
 */
#pragma once
#include <stdint.h>

namespace fd {

enum class ResetCause : uint8_t {
    UNKNOWN = 0,
    POWERON = 1,
    EXT = 2,
    SW = 3,
    PANIC = 4,
    INT_WDT = 5,
    TASK_WDT = 6,
    WDT = 7,
    DEEPSLEEP = 8,
    BROWNOUT = 9,
    SDIO = 10,
};

const char* resetCauseCode(ResetCause c);         ///< Ex.: "TASK_WDT" (log serial)
const char* resetCauseDescription(ResetCause c);  ///< Texto em português (mensagem ao cuidador)
bool isWatchdogCause(ResetCause c);               ///< TASK_WDT, INT_WDT ou WDT
/// Causa anormal => notificar o cuidador (watchdog, pânico, brownout, desconhecida).
bool isAbnormalCause(ResetCause c);

}  // namespace fd
