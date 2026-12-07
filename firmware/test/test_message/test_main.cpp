/** UT-MS — Mensagens ao cuidador e requisição do Telegram (RF07, RF13). */
#include <string.h>
#include <unity.h>

#include "config.h"
#include "message_format.h"
#include "reset_reason.h"

using namespace fd;
void setUp() {}
void tearDown() {}

// 17/11/2026 14:32:05 em Brasília = 17:32:05 UTC
static constexpr uint32_t EPOCH = 1794936725u;

static MessageContext ctx(uint32_t now_epoch = EPOCH, uint32_t uptime = 100000) {
    return {"Dona Maria", now_epoch, uptime, 7, TZ_OFFSET_S, CANCEL_WINDOW_MS / 1000};
}

static Event ev(EventType t) {
    Event e{};
    e.type = static_cast<uint8_t>(t);
    e.epoch = EPOCH;
    e.boot_id = 7;
    e.battery_pct = 78;
    return e;
}

// UT-MS-01: data/hora no fuso de Brasília
void test_format_datetime() {
    char b[32];
    formatDateTime(EPOCH, TZ_OFFSET_S, b, sizeof(b));
    TEST_ASSERT_EQUAL_STRING("17/11/2026 14:32:05", b);
    formatDateTime(0, 0, b, sizeof(b));
    TEST_ASSERT_EQUAL_STRING("01/01/1970 00:00:00", b);
    formatDateTime(951782400u, 0, b, sizeof(b));  // 29/02/2000 (bissexto)
    TEST_ASSERT_EQUAL_STRING("29/02/2000 00:00:00", b);
    formatDateTime(10000, TZ_OFFSET_S, b, sizeof(b));  // fuso cruzando o dia anterior
    TEST_ASSERT_EQUAL_STRING("31/12/1969 23:46:40", b);
}

// UT-MS-02: mensagem de queda completa (texto idêntico ao manual)
void test_fall_message() {
    char b[1024];
    formatEventMessage(ev(EventType::FALL), ctx(), b, sizeof(b));
    const char* expected =
        "🚨 ALERTA DE QUEDA\n"
        "Dona Maria pode ter sofrido uma queda. O alarme tocou por 20 segundos e não foi cancelado.\n"
        "📅 Data/hora: 17/11/2026 14:32:05\n"
        "🔋 Bateria: 78%\n"
        "👉 Procure a pessoa imediatamente. Se não conseguir contato, ligue 192 (SAMU).";
    TEST_ASSERT_EQUAL_STRING(expected, b);
}

void test_sos_and_low_battery_messages() {
    char b[1024];
    formatEventMessage(ev(EventType::SOS), ctx(), b, sizeof(b));
    TEST_ASSERT_NOT_NULL(strstr(b, "🆘 PEDIDO DE SOCORRO (SOS)\nDona Maria apertou o botão SOS e precisa de ajuda."));
    Event lb = ev(EventType::LOW_BATTERY);
    lb.battery_pct = 12;
    formatEventMessage(lb, ctx(), b, sizeof(b));
    TEST_ASSERT_NOT_NULL(strstr(b, "🔋 BATERIA FRACA\nA bateria do dispositivo de Dona Maria está em 12%."));
}

// UT-MS-04: mensagem de reinício por watchdog (RF13)
void test_reboot_message() {
    char b[1024];
    Event r = ev(EventType::REBOOT);
    r.reset_cause = static_cast<uint8_t>(ResetCause::TASK_WDT);
    r.extra = 3;
    formatEventMessage(r, ctx(), b, sizeof(b));
    TEST_ASSERT_NOT_NULL(strstr(b, "ℹ️ DISPOSITIVO REINICIADO"));
    TEST_ASSERT_NOT_NULL(strstr(b, "Causa: travamento de tarefa detectado pelo watchdog"));
    TEST_ASSERT_NOT_NULL(strstr(b, "Reinícios por watchdog até agora: 3"));
}

void test_resumed_fall_message() {
    char b[1024];
    Event e = ev(EventType::FALL);
    e.flags = EVF_RESUMED_AFTER_RESET;
    formatEventMessage(e, ctx(), b, sizeof(b));
    TEST_ASSERT_NOT_NULL(strstr(b, "reiniciou durante o alarme"));
}

// Hora desconhecida no evento: reconstruída se for o mesmo boot; senão "não disponível"
void test_event_time_resolution() {
    Event e = ev(EventType::SOS);
    e.epoch = 0;
    e.uptime_ms = 40000;  // 60 s antes de now_uptime=100000
    TEST_ASSERT_EQUAL_UINT32(EPOCH - 60, resolveEventEpoch(e, ctx()));
    e.boot_id = 6;  // boot anterior
    TEST_ASSERT_EQUAL_UINT32(0, resolveEventEpoch(e, ctx()));
    char b[1024];
    formatEventMessage(e, ctx(), b, sizeof(b));
    TEST_ASSERT_NOT_NULL(strstr(b, "Data/hora: não disponível"));
}

void test_delayed_note() {
    char b[1024];
    formatEventMessage(ev(EventType::FALL), ctx(EPOCH + 3600), b, sizeof(b));
    TEST_ASSERT_NOT_NULL(strstr(b, "Mensagem enviada com atraso"));
    formatEventMessage(ev(EventType::FALL), ctx(EPOCH + 30), b, sizeof(b));
    TEST_ASSERT_NULL(strstr(b, "atraso"));
}

void test_truncation_safe() {
    char b[32];
    const size_t n = formatEventMessage(ev(EventType::FALL), ctx(), b, sizeof(b));
    TEST_ASSERT_TRUE(n < sizeof(b));
    TEST_ASSERT_EQUAL('\0', b[sizeof(b) - 1] == '\0' ? '\0' : b[n]);
}

void test_url_encode() {
    char b[64];
    urlEncode("a b&c=d/ã", b, sizeof(b));
    TEST_ASSERT_EQUAL_STRING("a%20b%26c%3Dd%2F%C3%A3", b);
    urlEncode("-_.~AZaz09", b, sizeof(b));
    TEST_ASSERT_EQUAL_STRING("-_.~AZaz09", b);
}

void test_telegram_request() {
    char path[64], body[256];
    buildTelegramPath("123:ABC", path, sizeof(path));
    TEST_ASSERT_EQUAL_STRING("/bot123:ABC/sendMessage", path);
    buildTelegramBody("-100200", "Oi mundo", body, sizeof(body));
    TEST_ASSERT_EQUAL_STRING("chat_id=-100200&disable_web_page_preview=true&text=Oi%20mundo", body);
    TEST_ASSERT_TRUE(telegramResponseOk("{\"ok\":true,\"result\":{}}"));
    TEST_ASSERT_FALSE(telegramResponseOk("{\"ok\":false,\"error_code\":401}"));
    TEST_ASSERT_FALSE(telegramResponseOk(nullptr));
}

void test_split_chat_ids() {
    char ids[4][24];
    TEST_ASSERT_EQUAL(3, splitChatIds("111,-222,333", ids, 4));
    TEST_ASSERT_EQUAL_STRING("-222", ids[1]);
    TEST_ASSERT_EQUAL(2, splitChatIds("1,2,3", ids, 2));
    TEST_ASSERT_EQUAL(0, splitChatIds("", ids, 4));
}

void test_titles_match_manual() {
    // Os títulos abaixo aparecem no manual do usuário (Seção 7) — não alterar sem atualizar o manual.
    TEST_ASSERT_EQUAL_STRING("🚨 ALERTA DE QUEDA", messageTitle(EventType::FALL));
    TEST_ASSERT_EQUAL_STRING("🆘 PEDIDO DE SOCORRO (SOS)", messageTitle(EventType::SOS));
    TEST_ASSERT_EQUAL_STRING("🔋 BATERIA FRACA", messageTitle(EventType::LOW_BATTERY));
    TEST_ASSERT_EQUAL_STRING("ℹ️ DISPOSITIVO REINICIADO", messageTitle(EventType::REBOOT));
    TEST_ASSERT_EQUAL_STRING("⚠️ FALHA NO SENSOR", messageTitle(EventType::SENSOR_FAULT));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_format_datetime);
    RUN_TEST(test_fall_message);
    RUN_TEST(test_sos_and_low_battery_messages);
    RUN_TEST(test_reboot_message);
    RUN_TEST(test_resumed_fall_message);
    RUN_TEST(test_event_time_resolution);
    RUN_TEST(test_delayed_note);
    RUN_TEST(test_truncation_safe);
    RUN_TEST(test_url_encode);
    RUN_TEST(test_telegram_request);
    RUN_TEST(test_split_chat_ids);
    RUN_TEST(test_titles_match_manual);
    return UNITY_END();
}
