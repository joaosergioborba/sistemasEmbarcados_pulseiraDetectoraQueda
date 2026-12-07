/**
 * @file debounce.h
 * @brief Debounce lógico de botão com detecção de pressão longa (RF06, RF08).
 */
#pragma once
#include <stdint.h>

namespace fd {

enum class ButtonEvent : uint8_t {
    NONE = 0,
    PRESSED,        ///< Pressão estável confirmada (borda de descida após debounce)
    LONG_PRESS,     ///< Mantido por >= long_ms (gerado uma única vez por pressão)
    RELEASED_SHORT, ///< Solto antes de long_ms
    RELEASED_LONG,  ///< Solto após LONG_PRESS
};

class Debouncer {
public:
    Debouncer(uint32_t debounce_ms, uint32_t long_ms);
    /// raw_pressed: leitura instantânea já convertida (true = pressionado).
    ButtonEvent update(bool raw_pressed, uint32_t now_ms);
    bool isPressed() const { return stable_; }

private:
    uint32_t debounce_ms_, long_ms_;
    bool stable_ = false;
    bool last_raw_ = false;
    uint32_t raw_change_ms_ = 0;
    uint32_t press_start_ms_ = 0;
    bool long_fired_ = false;
};

}  // namespace fd
