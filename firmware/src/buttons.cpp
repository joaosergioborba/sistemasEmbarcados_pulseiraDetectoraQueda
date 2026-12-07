#include "buttons.h"

#include <Arduino.h>

#include "config.h"

namespace buttons {

namespace {
// CANCELAR age já na pressão confirmada; a pressão longa não é usada.
fd::Debouncer g_cancel(BUTTON_DEBOUNCE_MS, SOS_HOLD_MS);
// SOS exige segurar por SOS_HOLD_MS (evento LONG_PRESS).
fd::Debouncer g_sos(BUTTON_DEBOUNCE_MS, SOS_HOLD_MS);
}  // namespace

void begin() {
    pinMode(PIN_BTN_CANCEL, INPUT_PULLUP);
    pinMode(PIN_BTN_SOS, INPUT_PULLUP);
}

void poll(uint32_t now_ms, fd::ButtonEvent& cancel_ev, fd::ButtonEvent& sos_ev) {
    // Ativo em nível baixo (pull-up interno, botão para o GND)
    cancel_ev = g_cancel.update(digitalRead(PIN_BTN_CANCEL) == LOW, now_ms);
    sos_ev = g_sos.update(digitalRead(PIN_BTN_SOS) == LOW, now_ms);
}

}  // namespace buttons
