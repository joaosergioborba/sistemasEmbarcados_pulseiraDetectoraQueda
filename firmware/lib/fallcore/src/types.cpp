#include "types.h"

namespace fd {

const char* stateName(FallState s) {
    switch (s) {
        case FallState::MONITORANDO: return "MONITORANDO";
        case FallState::IMPACTO: return "IMPACTO";
        case FallState::VERIFICA_INATIVIDADE: return "VERIFICA_INATIVIDADE";
        case FallState::ALERTA_PENDENTE: return "ALERTA_PENDENTE";
        case FallState::ENVIANDO: return "ENVIANDO";
        case FallState::SOS: return "SOS";
    }
    return "?";
}

const char* eventTypeName(EventType t) {
    switch (t) {
        case EventType::FALL: return "FALL";
        case EventType::SOS: return "SOS";
        case EventType::LOW_BATTERY: return "LOW_BATTERY";
        case EventType::REBOOT: return "REBOOT";
        case EventType::SENSOR_FAULT: return "SENSOR_FAULT";
        case EventType::NONE: break;
    }
    return "NONE";
}

}  // namespace fd
