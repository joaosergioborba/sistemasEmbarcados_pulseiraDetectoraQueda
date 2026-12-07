/**
 * @file alert.h
 * @brief Acionamento físico de LEDs, buzzer e vibracall (RF05).
 */
#pragma once
#include "patterns.h"

namespace alert {
void begin();                          ///< Configura saídas em nível baixo
void apply(const fd::UiOutputs& o);    ///< Escreve as saídas
}  // namespace alert
