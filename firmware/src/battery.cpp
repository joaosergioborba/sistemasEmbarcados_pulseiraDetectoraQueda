#include "battery.h"

#include <Arduino.h>

#include "battery_logic.h"
#include "config.h"

namespace battery {

void begin() {
    analogReadResolution(12);
    analogSetPinAttenuation(PIN_BATTERY_ADC, ADC_11db);  // faixa até ~3,1 V; usamos até 2,1 V
}

int readMv() {
    uint32_t sum = 0;
    for (int i = 0; i < BATTERY_ADC_SAMPLES; ++i) sum += analogReadMilliVolts(PIN_BATTERY_ADC);  // calibrado (eFuse)
    return fd::batteryMvFromAdcMv(static_cast<int>(sum / BATTERY_ADC_SAMPLES), BATTERY_DIVIDER_RATIO);
}

}  // namespace battery
