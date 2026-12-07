#include "debounce.h"

namespace fd {

Debouncer::Debouncer(uint32_t debounce_ms, uint32_t long_ms) : debounce_ms_(debounce_ms), long_ms_(long_ms) {}

ButtonEvent Debouncer::update(bool raw, uint32_t now) {
    if (raw != last_raw_) {
        last_raw_ = raw;
        raw_change_ms_ = now;
    }
    // Nível bruto estável por debounce_ms e diferente do estado confirmado
    if (raw != stable_ && (now - raw_change_ms_) >= debounce_ms_) {
        stable_ = raw;
        if (stable_) {
            press_start_ms_ = now;
            long_fired_ = false;
            return ButtonEvent::PRESSED;
        }
        return long_fired_ ? ButtonEvent::RELEASED_LONG : ButtonEvent::RELEASED_SHORT;
    }
    if (stable_ && !long_fired_ && (now - press_start_ms_) >= long_ms_) {
        long_fired_ = true;
        return ButtonEvent::LONG_PRESS;
    }
    return ButtonEvent::NONE;
}

}  // namespace fd
