/** UT-EQ — Fila persistente de eventos e alerta pendente (RF10, RF13). */
#include <unity.h>

#include "event_queue.h"

using namespace fd;
void setUp() {}
void tearDown() {}

static Event ev(EventType t, uint32_t up = 0) {
    Event e{};
    e.type = static_cast<uint8_t>(t);
    e.uptime_ms = up;
    return e;
}

void test_fifo_order_and_seq() {
    MemoryStore st;
    EventQueue q(st);
    q.push(ev(EventType::FALL, 1));
    q.push(ev(EventType::SOS, 2));
    Event e;
    TEST_ASSERT_TRUE(q.peek(e));
    TEST_ASSERT_EQUAL(EventType::FALL, static_cast<EventType>(e.type));
    TEST_ASSERT_EQUAL_UINT32(1, e.seq);
    TEST_ASSERT_TRUE(q.pop());
    TEST_ASSERT_TRUE(q.peek(e));
    TEST_ASSERT_EQUAL(EventType::SOS, static_cast<EventType>(e.type));
    TEST_ASSERT_EQUAL_UINT32(2, e.seq);
    TEST_ASSERT_TRUE(q.pop());
    TEST_ASSERT_FALSE(q.pop());
    TEST_ASSERT_TRUE(q.empty());
}

// Fila offline sobrevive a "reinício" (nova instância lendo o mesmo armazenamento)
void test_persistence_across_reboot() {
    MemoryStore st;
    {
        EventQueue q(st);
        q.push(ev(EventType::FALL, 10));
        q.push(ev(EventType::LOW_BATTERY, 20));
        q.push(ev(EventType::SOS, 30));
        q.pop();
    }
    EventQueue q2(st);
    TEST_ASSERT_EQUAL(2, q2.load());
    Event e;
    q2.peek(e);
    TEST_ASSERT_EQUAL(EventType::LOW_BATTERY, static_cast<EventType>(e.type));
    q2.push(ev(EventType::REBOOT));
    q2.at(2, e);
    TEST_ASSERT_EQUAL_UINT32(4, e.seq);  // sequência continua após o reinício
}

void test_corrupted_blob_gives_empty_queue() {
    MemoryStore st;
    {
        EventQueue q(st);
        q.push(ev(EventType::FALL));
    }
    st.corrupt("evq");
    EventQueue q2(st);
    TEST_ASSERT_EQUAL(0, q2.load());
}

// Fila cheia: descarta primeiro eventos não urgentes; quedas/SOS são preservados
void test_overflow_drops_low_priority_first() {
    MemoryStore st;
    EventQueue q(st);
    q.push(ev(EventType::LOW_BATTERY));
    for (int i = 0; i < EventQueue::CAPACITY - 1; ++i) q.push(ev(EventType::FALL));
    TEST_ASSERT_EQUAL(EventQueue::CAPACITY, q.size());
    TEST_ASSERT_EQUAL(PushResult::OK_DROPPED_OLDEST, q.push(ev(EventType::SOS)));
    TEST_ASSERT_EQUAL(EventQueue::CAPACITY, q.size());
    for (int i = 0; i < q.size(); ++i) {
        Event e;
        q.at(i, e);
        TEST_ASSERT_NOT_EQUAL(static_cast<int>(EventType::LOW_BATTERY), e.type);
    }
    // Só urgentes: descarta o mais antigo
    Event first;
    q.peek(first);
    q.push(ev(EventType::FALL));
    Event nf;
    q.peek(nf);
    TEST_ASSERT_TRUE(nf.seq > first.seq);
}

void test_update_front_partial_delivery() {
    MemoryStore st;
    EventQueue q(st);
    q.push(ev(EventType::FALL));
    Event e;
    q.peek(e);
    e.sent_mask = 0x01;
    TEST_ASSERT_TRUE(q.updateFront(e));
    EventQueue q2(st);
    q2.load();
    q2.peek(e);
    TEST_ASSERT_EQUAL_UINT8(0x01, e.sent_mask);
}

void test_pending_alert_store() {
    MemoryStore st;
    Event out;
    TEST_ASSERT_FALSE(loadPendingAlert(st, out));
    Event p = ev(EventType::FALL, 1234);
    TEST_ASSERT_TRUE(savePendingAlert(st, p));
    TEST_ASSERT_TRUE(loadPendingAlert(st, out));
    TEST_ASSERT_EQUAL_UINT32(1234, out.uptime_ms);
    clearPendingAlert(st);
    TEST_ASSERT_FALSE(loadPendingAlert(st, out));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_fifo_order_and_seq);
    RUN_TEST(test_persistence_across_reboot);
    RUN_TEST(test_corrupted_blob_gives_empty_queue);
    RUN_TEST(test_overflow_drops_low_priority_first);
    RUN_TEST(test_update_front_partial_delivery);
    RUN_TEST(test_pending_alert_store);
    return UNITY_END();
}
