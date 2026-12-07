#include "event_queue.h"

#include <string.h>

namespace fd {

static constexpr uint32_t QUEUE_MAGIC = 0x46445131;  // "FDQ1"
static constexpr uint16_t QUEUE_VERSION = 1;
static constexpr const char* KEY_QUEUE = "evq";
static constexpr const char* KEY_PENDING = "alert_pend";
static constexpr uint32_t PENDING_MAGIC = 0x46445041;  // "FDPA"

// ------------------------------------------------------------------ MemoryStore
MemoryStore::Slot* MemoryStore::find(const char* key) {
    for (Slot& s : slots_)
        if (s.used && strncmp(s.key, key, sizeof(s.key)) == 0) return &s;
    return nullptr;
}

bool MemoryStore::load(const char* key, void* buf, size_t len) {
    Slot* s = find(key);
    if (!s || s->len != len) return false;
    memcpy(buf, s->data, len);
    return true;
}

bool MemoryStore::save(const char* key, const void* buf, size_t len) {
    if (len > MAXLEN) return false;
    Slot* s = find(key);
    if (!s) {
        for (Slot& f : slots_)
            if (!f.used) {
                s = &f;
                break;
            }
        if (!s) return false;
        strncpy(s->key, key, sizeof(s->key) - 1);
        s->key[sizeof(s->key) - 1] = '\0';
        s->used = true;
    }
    memcpy(s->data, buf, len);
    s->len = len;
    saves_++;
    return true;
}

bool MemoryStore::erase(const char* key) {
    Slot* s = find(key);
    if (s) s->used = false;
    return true;
}

void MemoryStore::corrupt(const char* key) {
    Slot* s = find(key);
    if (s && s->len > 20) s->data[20] ^= 0xFF;
}

// ------------------------------------------------------------------ EventQueue
EventQueue::EventQueue(IKeyValueStore& store) : store_(store) { memset(items_, 0, sizeof(items_)); }

uint32_t EventQueue::checksumOf(const Blob& b) {
    // FNV-1a sobre os eventos válidos
    uint32_t h = 2166136261u;
    const uint8_t* p = reinterpret_cast<const uint8_t*>(b.items);
    const size_t n = static_cast<size_t>(b.count) * sizeof(Event);
    for (size_t i = 0; i < n; ++i) {
        h ^= p[i];
        h *= 16777619u;
    }
    return h ^ b.count ^ b.next_seq;
}

int EventQueue::load() {
    static Blob b;  // estático: evita ~400 B na pilha
    count_ = 0;
    if (!store_.load(KEY_QUEUE, &b, sizeof(b))) return 0;
    if (b.magic != QUEUE_MAGIC || b.version != QUEUE_VERSION || b.count > CAPACITY) return 0;
    if (checksumOf(b) != b.checksum) return 0;
    count_ = b.count;
    next_seq_ = b.next_seq;
    memcpy(items_, b.items, sizeof(Event) * count_);
    return count_;
}

bool EventQueue::persist() {
    static Blob b;
    memset(&b, 0, sizeof(b));
    b.magic = QUEUE_MAGIC;
    b.version = QUEUE_VERSION;
    b.count = static_cast<uint16_t>(count_);
    b.next_seq = next_seq_;
    memcpy(b.items, items_, sizeof(Event) * count_);
    b.checksum = checksumOf(b);
    return store_.save(KEY_QUEUE, &b, sizeof(b));
}

void EventQueue::removeAt(int i) {
    for (int k = i; k < count_ - 1; ++k) items_[k] = items_[k + 1];
    count_--;
}

PushResult EventQueue::push(Event e) {
    bool dropped = false;
    if (count_ >= CAPACITY) {
        int victim = 0;  // padrão: o mais antigo
        for (int i = 0; i < count_; ++i) {
            const EventType t = static_cast<EventType>(items_[i].type);
            if (t != EventType::FALL && t != EventType::SOS) {
                victim = i;
                break;
            }
        }
        removeAt(victim);
        dropped = true;
    }
    e.seq = next_seq_++;
    items_[count_++] = e;
    if (!persist()) return PushResult::PERSIST_FAILED;
    return dropped ? PushResult::OK_DROPPED_OLDEST : PushResult::OK;
}

bool EventQueue::peek(Event& out) const {
    if (count_ == 0) return false;
    out = items_[0];
    return true;
}

bool EventQueue::at(int i, Event& out) const {
    if (i < 0 || i >= count_) return false;
    out = items_[i];
    return true;
}

bool EventQueue::updateFront(const Event& e) {
    if (count_ == 0 || items_[0].seq != e.seq) return false;
    items_[0] = e;
    return persist();
}

bool EventQueue::pop() {
    if (count_ == 0) return false;
    removeAt(0);
    return persist();
}

void EventQueue::clear() {
    count_ = 0;
    persist();
}

// ------------------------------------------------------------------ Alerta pendente
namespace {
struct PendingBlob {
    uint32_t magic;
    Event e;
};
}  // namespace

bool savePendingAlert(IKeyValueStore& store, const Event& e) {
    PendingBlob b{PENDING_MAGIC, e};
    return store.save(KEY_PENDING, &b, sizeof(b));
}

bool loadPendingAlert(IKeyValueStore& store, Event& out) {
    PendingBlob b;
    if (!store.load(KEY_PENDING, &b, sizeof(b)) || b.magic != PENDING_MAGIC) return false;
    out = b.e;
    return true;
}

bool clearPendingAlert(IKeyValueStore& store) { return store.erase(KEY_PENDING); }

}  // namespace fd
