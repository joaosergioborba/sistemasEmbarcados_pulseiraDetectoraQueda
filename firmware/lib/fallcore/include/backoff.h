/**
 * @file backoff.h
 * @brief Backoff exponencial para reenvio de mensagens (RF10).
 */
#pragma once
#include <stdint.h>

namespace fd {

class Backoff {
public:
    Backoff(uint32_t base_ms, uint32_t max_ms) : base_(base_ms), max_(max_ms) {}
    /// Retorna o próximo intervalo de espera e dobra o seguinte (até max).
    uint32_t nextDelayMs();
    void reset() { attempts_ = 0; }
    uint32_t attempts() const { return attempts_; }

private:
    uint32_t base_, max_;
    uint32_t attempts_ = 0;
};

}  // namespace fd
