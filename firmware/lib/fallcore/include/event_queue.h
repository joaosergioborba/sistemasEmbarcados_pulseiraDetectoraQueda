/**
 * @file event_queue.h
 * @brief Fila FIFO persistente de eventos a notificar (RF10) e armazenamento do
 *        alerta pendente (RF13). A persistência é abstraída por IKeyValueStore:
 *        NVS no ESP32 (src/nvs_store.cpp) e memória nos testes.
 *
 * Não é thread-safe: o firmware protege o acesso com um mutex.
 */
#pragma once
#include <stddef.h>
#include <stdint.h>

#include "config.h"
#include "types.h"

namespace fd {

class IKeyValueStore {
public:
    virtual ~IKeyValueStore() = default;
    virtual bool load(const char* key, void* buf, size_t len) = 0;
    virtual bool save(const char* key, const void* buf, size_t len) = 0;
    virtual bool erase(const char* key) = 0;
};

/// Implementação em memória (testes e simulador).
class MemoryStore : public IKeyValueStore {
public:
    bool load(const char* key, void* buf, size_t len) override;
    bool save(const char* key, const void* buf, size_t len) override;
    bool erase(const char* key) override;
    int saveCount() const { return saves_; }
    void corrupt(const char* key);  ///< Para testes de robustez

private:
    static constexpr int SLOTS = 8;
    static constexpr size_t MAXLEN = 512;
    struct Slot {
        char key[16];
        uint8_t data[MAXLEN];
        size_t len;
        bool used;
    };
    Slot slots_[SLOTS] = {};
    int saves_ = 0;
    Slot* find(const char* key);
};

enum class PushResult : uint8_t { OK = 0, OK_DROPPED_OLDEST, PERSIST_FAILED };

class EventQueue {
public:
    static constexpr int CAPACITY = EVENT_QUEUE_CAPACITY;
    explicit EventQueue(IKeyValueStore& store);

    /// Carrega da persistência. Blob ausente/corrompido => fila vazia. Retorna nº de eventos.
    int load();
    /// Insere no fim. Atribui seq. Se cheia, descarta o evento mais antigo de menor
    /// prioridade (LOW_BATTERY/REBOOT/SENSOR_FAULT antes de FALL/SOS).
    PushResult push(Event e);
    bool peek(Event& out) const;
    /// Atualiza o evento da frente (ex.: sent_mask após entrega parcial).
    bool updateFront(const Event& e);
    bool pop();
    void clear();
    int size() const { return count_; }
    bool empty() const { return count_ == 0; }
    bool at(int i, Event& out) const;  ///< i = 0 é o mais antigo
    uint32_t nextSeq() const { return next_seq_; }

private:
    struct Blob {
        uint32_t magic;
        uint16_t version;
        uint16_t count;
        uint32_t next_seq;
        uint32_t checksum;
        Event items[CAPACITY];
    };
    bool persist();
    static uint32_t checksumOf(const Blob& b);
    void removeAt(int i);

    IKeyValueStore& store_;
    Event items_[CAPACITY];  ///< items_[0] = mais antigo
    int count_ = 0;
    uint32_t next_seq_ = 1;
};

/// Alerta pendente (queda confirmada, janela de cancelamento em curso).
bool savePendingAlert(IKeyValueStore& store, const Event& e);
bool loadPendingAlert(IKeyValueStore& store, Event& out);
bool clearPendingAlert(IKeyValueStore& store);

}  // namespace fd
