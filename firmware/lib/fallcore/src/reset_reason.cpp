#include "reset_reason.h"

namespace fd {

const char* resetCauseCode(ResetCause c) {
    switch (c) {
        case ResetCause::POWERON: return "POWERON";
        case ResetCause::EXT: return "EXT";
        case ResetCause::SW: return "SW";
        case ResetCause::PANIC: return "PANIC";
        case ResetCause::INT_WDT: return "INT_WDT";
        case ResetCause::TASK_WDT: return "TASK_WDT";
        case ResetCause::WDT: return "WDT";
        case ResetCause::DEEPSLEEP: return "DEEPSLEEP";
        case ResetCause::BROWNOUT: return "BROWNOUT";
        case ResetCause::SDIO: return "SDIO";
        case ResetCause::UNKNOWN: break;
    }
    return "UNKNOWN";
}

const char* resetCauseDescription(ResetCause c) {
    switch (c) {
        case ResetCause::POWERON: return "dispositivo ligado";
        case ResetCause::EXT: return "reinício externo";
        case ResetCause::SW: return "reinício por software";
        case ResetCause::PANIC: return "erro interno de software";
        case ResetCause::INT_WDT: return "travamento detectado pelo watchdog (interrupção)";
        case ResetCause::TASK_WDT: return "travamento de tarefa detectado pelo watchdog";
        case ResetCause::WDT: return "travamento detectado pelo watchdog";
        case ResetCause::DEEPSLEEP: return "retorno do modo de economia";
        case ResetCause::BROWNOUT: return "queda de tensão (bateria fraca ou mau contato)";
        case ResetCause::SDIO: return "reinício SDIO";
        case ResetCause::UNKNOWN: break;
    }
    return "causa desconhecida";
}

bool isWatchdogCause(ResetCause c) {
    return c == ResetCause::TASK_WDT || c == ResetCause::INT_WDT || c == ResetCause::WDT;
}

bool isAbnormalCause(ResetCause c) {
    return isWatchdogCause(c) || c == ResetCause::PANIC || c == ResetCause::BROWNOUT ||
           c == ResetCause::UNKNOWN;
}

}  // namespace fd
