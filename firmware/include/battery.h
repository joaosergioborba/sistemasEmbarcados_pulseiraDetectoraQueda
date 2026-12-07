/**
 * @file battery.h
 * @brief Leitura da tensão da bateria pelo ADC1 (RF09).
 */
#pragma once

namespace battery {
void begin();
int readMv();  ///< Média de BATTERY_ADC_SAMPLES leituras, já multiplicada pelo divisor
}  // namespace battery
