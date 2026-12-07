/**
 * @file heartbeat.h
 * @brief Supervisão por heartbeat das tarefas críticas (RF12).
 *
 * Cada tarefa crítica chama beat() ao concluir um ciclo válido. A tarefa
 * supervisora só alimenta o watchdog global se allAlive() for verdadeiro.
 * Lógica pura (sem FreeRTOS) para ser testável no PC. Leituras/escritas de
 * uint32_t alinhado são atômicas no ESP32 (Xtensa 32 bits).
 */
#pragma once
#include <stdint.h>

namespace fd {

class HeartbeatSupervisor {
public:
    static constexpr int MAX_TASKS = 8;

    /// Registra uma tarefa. Retorna o id (>= 0) ou -1 se não houver espaço.
    int registerTask(const char* name, uint32_t deadline_ms, uint32_t now_ms);
    void beat(int id, uint32_t now_ms);
    /// true se todas as tarefas registradas deram sinal dentro do prazo.
    bool allAlive(uint32_t now_ms) const;
    /// Id da primeira tarefa atrasada, ou -1.
    int firstLate(uint32_t now_ms) const;
    /// Tempo desde o último heartbeat da tarefa.
    uint32_t silenceMs(int id, uint32_t now_ms) const;
    const char* name(int id) const;
    int count() const { return count_; }
    /// Decisão de alimentar o watchdog global (= allAlive). Separada para clareza nos testes.
    bool shouldFeedWatchdog(uint32_t now_ms) const { return allAlive(now_ms); }

private:
    struct Entry {
        const char* name;
        uint32_t deadline_ms;
        volatile uint32_t last_beat_ms;
    };
    Entry tasks_[MAX_TASKS] = {};
    int count_ = 0;
};

}  // namespace fd
