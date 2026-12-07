/**
 * @file buttons.h
 * @brief Leitura dos botões por varredura (polling) com debounce (RF06, RF08).
 *
 * Polling a cada UI_TASK_PERIOD_MS em vez de interrupção: o debounce fica
 * determinístico, não há ISR para depurar e o custo de CPU é desprezível.
 */
#pragma once
#include "debounce.h"

namespace buttons {
void begin();
/// Atualiza o debounce; retorna os eventos de cada botão.
void poll(uint32_t now_ms, fd::ButtonEvent& cancel_ev, fd::ButtonEvent& sos_ev);
}  // namespace buttons
