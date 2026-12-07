#include "backoff.h"

namespace fd {

uint32_t Backoff::nextDelayMs() {
    uint32_t d = base_;
    for (uint32_t i = 0; i < attempts_ && d < max_; ++i) d = (d > max_ / 2) ? max_ : d * 2;
    if (d > max_) d = max_;
    attempts_++;
    return d;
}

}  // namespace fd
