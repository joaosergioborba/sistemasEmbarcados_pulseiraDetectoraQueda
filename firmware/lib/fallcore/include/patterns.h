/**
 * @file patterns.h
 * @brief Padrões de LED, buzzer e vibração (RF05) — lógica pura, testável.
 *        A tabela de significados está no manual do usuário (Seção 4).
 */
#pragma once
#include <stdint.h>

namespace fd {

enum class UiPattern : uint8_t {
    IDLE = 0,      ///< Verde pisca 0,1 s a cada 5 s: monitorando
    BOOT_OK,       ///< Verde fixo 2 s + bipe curto: ligado e pronto
    ALARM,         ///< Vermelho pisca rápido + bipes 0,5 s + vibração 1 s: queda detectada
    SENDING,       ///< Vermelho fixo: enviando aviso
    SOS_ACK,       ///< Vermelho fixo + 3 bipes: SOS aceito
    SENT_OK,       ///< Verde fixo 2 s + 2 bipes curtos: aviso entregue
    CANCELLED,     ///< Verde fixo 1,5 s + bipe longo: alarme cancelado
    SEND_PENDING,  ///< Vermelho 2 piscadas a cada 3 s: aviso aguardando Wi-Fi
    LOW_BATTERY,   ///< Vermelho pisca 0,2 s a cada 2 s + bipe a cada 60 s
    SENSOR_FAULT,  ///< Vermelho e verde alternando: falha do sensor
};

struct UiOutputs {
    bool red, green, buzzer, vibration;
};

/// Saídas do padrão p após elapsed_ms desde o início do padrão.
UiOutputs patternOutputs(UiPattern p, uint32_t elapsed_ms);
/// Duração de um padrão transitório (0 = contínuo até nova ordem).
uint32_t patternDurationMs(UiPattern p);
/// Padrão de fundo quando não há alarme/confirmação em curso (prioridade: falha > pendente > bateria > normal).
UiPattern backgroundPattern(bool sensor_fault, bool send_pending, bool low_battery);
const char* patternName(UiPattern p);

}  // namespace fd
