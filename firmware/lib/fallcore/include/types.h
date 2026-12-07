/**
 * @file types.h
 * @brief Tipos comuns da lógica do detector (independentes de hardware).
 */
#pragma once
#include <stdint.h>

namespace fd {

/// Amostra do IMU já convertida: aceleração em g, velocidade angular em °/s.
struct ImuSample {
    uint32_t t_ms;   ///< Instante da leitura (ms desde o boot)
    float ax, ay, az;
    float gx, gy, gz;
};

/// Estados da máquina de detecção (ver docs/diagramas/st-maquina-estados.mmd).
enum class FallState : uint8_t {
    MONITORANDO = 0,
    IMPACTO,
    VERIFICA_INATIVIDADE,
    ALERTA_PENDENTE,
    ENVIANDO,
    SOS,
};

/// Eventos produzidos pelo detector a cada atualização.
enum class DetectorEvent : uint8_t {
    NONE = 0,
    IMPACT_DETECTED,        ///< SVM ultrapassou o limiar de impacto
    FALSE_ALARM_DISCARDED,  ///< Impacto sem inatividade/orientação compatível
    FALL_CONFIRMED,         ///< Início da janela de cancelamento
    CANCELLED,              ///< Usuário cancelou dentro da janela
    ALERT_TIMEOUT_SEND,     ///< Janela esgotou: enviar notificação de queda
    SOS_TRIGGERED,          ///< Botão SOS: enviar imediatamente
};

/// Tipos de evento notificados ao cuidador.
enum class EventType : uint8_t {
    NONE = 0,
    FALL = 1,
    SOS = 2,
    LOW_BATTERY = 3,
    REBOOT = 4,
    SENSOR_FAULT = 5,
};

/// Flags de evento.
enum EventFlags : uint8_t {
    EVF_RESUMED_AFTER_RESET = 0x01,  ///< Alerta pendente retomado após reinício
    EVF_FREEFALL = 0x02,             ///< Queda livre detectada antes do impacto
};

constexpr uint8_t BATTERY_PCT_UNKNOWN = 255;

/// Evento persistido na fila (NVS). Estrutura POD de tamanho fixo.
struct Event {
    uint32_t seq;        ///< Número de sequência monotônico
    uint32_t epoch;      ///< Hora UTC (s) se conhecida no momento do evento; 0 = desconhecida
    uint32_t uptime_ms;  ///< millis() no momento do evento
    uint32_t boot_id;    ///< Contador de boots (permite reconstruir a hora no mesmo boot)
    uint16_t extra;      ///< REBOOT: nº de reinícios por watchdog
    uint8_t type;        ///< EventType
    uint8_t flags;       ///< EventFlags
    uint8_t battery_pct; ///< 0–100 ou BATTERY_PCT_UNKNOWN
    uint8_t reset_cause; ///< REBOOT: ResetCause
    uint8_t sent_mask;   ///< Bit i = já entregue ao destinatário i
    uint8_t reserved;
};
static_assert(sizeof(Event) == 24, "Event deve ter 24 bytes (formato persistido)");

const char* stateName(FallState s);
const char* eventTypeName(EventType t);

}  // namespace fd
