#include "heartbeat.h"

namespace fd {

int HeartbeatSupervisor::registerTask(const char* name, uint32_t deadline_ms, uint32_t now_ms) {
    if (count_ >= MAX_TASKS) return -1;
    tasks_[count_].name = name;
    tasks_[count_].deadline_ms = deadline_ms;
    tasks_[count_].last_beat_ms = now_ms;
    return count_++;
}

void HeartbeatSupervisor::beat(int id, uint32_t now_ms) {
    if (id >= 0 && id < count_) tasks_[id].last_beat_ms = now_ms;
}

uint32_t HeartbeatSupervisor::silenceMs(int id, uint32_t now_ms) const {
    if (id < 0 || id >= count_) return 0;
    return now_ms - tasks_[id].last_beat_ms;  // aritmética modular: seguro no estouro de millis()
}

int HeartbeatSupervisor::firstLate(uint32_t now_ms) const {
    for (int i = 0; i < count_; ++i)
        if (silenceMs(i, now_ms) > tasks_[i].deadline_ms) return i;
    return -1;
}

bool HeartbeatSupervisor::allAlive(uint32_t now_ms) const { return firstLate(now_ms) < 0; }

const char* HeartbeatSupervisor::name(int id) const {
    return (id >= 0 && id < count_) ? tasks_[id].name : "?";
}

}  // namespace fd
