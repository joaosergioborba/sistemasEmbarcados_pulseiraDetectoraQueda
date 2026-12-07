#include "alert.h"

#include <Arduino.h>

#include "config.h"

namespace alert {

void begin() {
    const uint8_t outs[] = {PIN_LED_RED, PIN_LED_GREEN, PIN_BUZZER, PIN_VIBRATION};
    for (uint8_t p : outs) {
        pinMode(p, OUTPUT);
        digitalWrite(p, LOW);
    }
}

void apply(const fd::UiOutputs& o) {
    digitalWrite(PIN_LED_RED, o.red ? HIGH : LOW);
    digitalWrite(PIN_LED_GREEN, o.green ? HIGH : LOW);
    digitalWrite(PIN_BUZZER, o.buzzer ? HIGH : LOW);
    digitalWrite(PIN_VIBRATION, o.vibration ? HIGH : LOW);
}

}  // namespace alert
