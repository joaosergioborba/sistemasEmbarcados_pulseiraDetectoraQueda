/**
 * @file notifier.cpp
 * @brief Tarefa de Comunicação (RF07, RF10, RNF02, RNF03).
 *
 * Estratégia de energia: o Wi-Fi fica DESLIGADO por padrão e é ligado quando
 *  - há evento na fila persistente;
 *  - uma queda foi confirmada (pré-conexão durante a janela de 20 s, para que
 *    o envio ocorra logo após a janela — RNF02);
 *  - é preciso sincronizar a hora (NTP) no boot ou a cada 6 h.
 * Após WIFI_IDLE_OFF_MS sem atividade, é desligado. Trade-off: economia de
 * energia (RNF03) contra alguns segundos a mais de latência em um SOS.
 *
 * Toda espera é feita em fatias (WIFI_WAIT_SLICE_MS) com alimentação do
 * watchdog entre elas; as chamadas HTTP/TLS têm timeouts curtos cuja soma é
 * verificada em config.h para caber no prazo do heartbeat (RF12).
 */
#include "notifier.h"

#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <time.h>

#include "app.h"
#include "backoff.h"
#include "config.h"
#include "log_codes.h"
#include "message_format.h"
#include "watchdog_manager.h"

#if __has_include("secrets.h")
#include "secrets.h"
#define SECRETS_FROM_EXAMPLE 0
#else
#include "secrets.example.h"
#define SECRETS_FROM_EXAMPLE 1
#endif

namespace notifier {

namespace {
constexpr uint32_t VALID_EPOCH = 1700000000UL;  // nov/2023: abaixo disso a hora não foi sincronizada
constexpr int HTTP_OK = 200;

fd::Backoff g_backoff(RETRY_BASE_MS, RETRY_MAX_MS);
char g_ids[MAX_RECIPIENTS][24];
int g_nIds = 0;
char g_path[128];
char g_text[1024];
char g_body[3200];  // texto codificado pode triplicar de tamanho
bool g_wifiOn = false;
bool g_failing = false;
bool g_ntpTried = false;
uint32_t g_nextAttemptMs = 0;
uint32_t g_lastActivityMs = 0;
uint32_t g_lastNtpAttemptMs = 0;
uint32_t g_lastNtpSyncMs = 0;

void beat() { wdt::feed(TASK_COMM); }

bool timeSynced() { return xEventGroupGetBits(g_app.eg) & EG_TIME_SYNCED; }

bool ensureWifi() {
    if (WiFi.status() == WL_CONNECTED) return true;
    if (!g_wifiOn) {
        WiFi.mode(WIFI_STA);
        WiFi.setSleep(true);  // modem sleep entre beacons
        WiFi.setAutoReconnect(true);
        g_wifiOn = true;
    } else {
        WiFi.disconnect();
    }
    LOGI("Wi-Fi: conectando a \"%s\"...", WIFI_SSID);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    const uint32_t t0 = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < WIFI_CONNECT_TIMEOUT_MS) {
        vTaskDelay(pdMS_TO_TICKS(WIFI_WAIT_SLICE_MS));
        beat();
    }
    if (WiFi.status() == WL_CONNECTED) {
        LOGI("Wi-Fi conectado em %lu ms, IP %s, RSSI %d dBm", (unsigned long)(millis() - t0),
             WiFi.localIP().toString().c_str(), WiFi.RSSI());
        return true;
    }
    LOGE(E03_WIFI_TIMEOUT, "Wi-Fi nao conectou em %d ms (status=%d)", WIFI_CONNECT_TIMEOUT_MS, (int)WiFi.status());
    return false;
}

void wifiOff() {
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    g_wifiOn = false;
    LOGI("Wi-Fi desligado (ocioso por %d ms)", WIFI_IDLE_OFF_MS);
}

bool syncTime() {
    g_ntpTried = true;
    g_lastNtpAttemptMs = millis();
    configTime(0, 0, NTP_SERVER_1, NTP_SERVER_2);  // UTC; o fuso é aplicado na formatação
    const uint32_t t0 = millis();
    while (static_cast<uint32_t>(time(nullptr)) < VALID_EPOCH && millis() - t0 < NTP_SYNC_TIMEOUT_MS) {
        vTaskDelay(pdMS_TO_TICKS(WIFI_WAIT_SLICE_MS));
        beat();
    }
    if (static_cast<uint32_t>(time(nullptr)) >= VALID_EPOCH) {
        xEventGroupSetBits(g_app.eg, EG_TIME_SYNCED);
        g_lastNtpSyncMs = millis();
        char buf[24];
        fd::formatDateTime(time(nullptr), TZ_OFFSET_S, buf, sizeof(buf));
        LOGI("Hora sincronizada (NTP): %s", buf);
        return true;
    }
    LOGE(E06_NTP_TIMEOUT, "NTP sem resposta em %d ms", NTP_SYNC_TIMEOUT_MS);
    return false;
}

bool timeNeeded(uint32_t now) {
    if (!timeSynced()) return !g_ntpTried || now - g_lastNtpAttemptMs >= NTP_RETRY_INTERVAL_MS;
    return now - g_lastNtpSyncMs >= NTP_RESYNC_INTERVAL_MS;
}

/// Envia g_body a um destinatário. 0 = ok, -1 = falha de rede/HTTP, -2 = recusado pela API.
int postTelegram(size_t body_len) {
    WiFiClientSecure client;
#ifdef TELEGRAM_ROOT_CA
    client.setCACert(TELEGRAM_ROOT_CA);
#else
    client.setInsecure();  // ver limitação em docs/10-conclusao.md
#endif
    client.setHandshakeTimeout(TLS_HANDSHAKE_TIMEOUT_S);
    HTTPClient http;
    http.setConnectTimeout(HTTP_CONNECT_TIMEOUT_MS);
    http.setTimeout(HTTP_READ_TIMEOUT_MS);
    http.setReuse(false);
    String url = String("https://") + TELEGRAM_HOST + g_path;
    if (!http.begin(client, url)) {
        LOGE(E04_HTTP_FAIL, "http.begin falhou");
        return -1;
    }
    http.addHeader("Content-Type", "application/x-www-form-urlencoded");
    const int code = http.POST(reinterpret_cast<uint8_t*>(g_body), body_len);
    beat();
    String resp = code > 0 ? http.getString() : String();
    http.end();
    beat();
    if (code == HTTP_OK && fd::telegramResponseOk(resp.c_str())) return 0;
    if (code > 0) {
        LOGE(E05_TELEGRAM_REFUSED, "Telegram HTTP %d: %.120s", code, resp.c_str());
        return -2;
    }
    LOGE(E04_HTTP_FAIL, "HTTP falhou: %s", HTTPClient::errorToString(code).c_str());
    return -1;
}

/// Tenta entregar o evento da frente da fila a todos os destinatários.
bool sendFront(fd::Event& e) {
    const fd::MessageContext ctx{DEVICE_OWNER_NAME, appEpochNow(), millis(), g_app.bootId, TZ_OFFSET_S,
                                 CANCEL_WINDOW_MS / 1000};
    fd::formatEventMessage(e, ctx, g_text, sizeof(g_text));
    bool all = true;
    for (int i = 0; i < g_nIds; ++i) {
        const uint8_t bit = static_cast<uint8_t>(1u << i);
        if (e.sent_mask & bit) continue;
        const size_t len = fd::buildTelegramBody(g_ids[i], g_text, g_body, sizeof(g_body));
        const uint32_t t0 = millis();
        if (postTelegram(len) == 0) {
            e.sent_mask |= bit;
            LOGI("Evento #%lu (%s) entregue ao destinatario %d em %lu ms", (unsigned long)e.seq,
                 fd::eventTypeName(static_cast<fd::EventType>(e.type)), i, (unsigned long)(millis() - t0));
        } else {
            all = false;
        }
        beat();
    }
    xSemaphoreTake(g_app.eventsMutex, portMAX_DELAY);
    if (all) {
        g_app.events->pop();
    } else {
        g_app.events->updateFront(e);  // lembra quem já recebeu (persistido)
    }
    xSemaphoreGive(g_app.eventsMutex);
    return all;
}

bool isUrgent(const fd::Event& e) {
    const auto t = static_cast<fd::EventType>(e.type);
    return t == fd::EventType::FALL || t == fd::EventType::SOS;
}

void onSendFailure(const fd::Event& e) {
    const uint32_t d = g_backoff.nextDelayMs();
    g_nextAttemptMs = millis() + d;
    xEventGroupSetBits(g_app.eg, EG_SEND_FAILING);
    if (!g_failing && isUrgent(e)) appUi(UiCmd::SEND_FAILED);
    g_failing = true;
    LOGI("Envio adiado: nova tentativa em %lu ms (tentativa %lu)", (unsigned long)d,
         (unsigned long)g_backoff.attempts());
}

}  // namespace

bool secretsConfigured() { return !SECRETS_FROM_EXAMPLE; }

void commTask(void*) {
    wdt::subscribeCurrentTask(TASK_COMM);
    g_nIds = fd::splitChatIds(TELEGRAM_CHAT_IDS, g_ids, MAX_RECIPIENTS);
    fd::buildTelegramPath(TELEGRAM_BOT_TOKEN, g_path, sizeof(g_path));
    WiFi.mode(WIFI_OFF);
    LOGI("Comunicacao ativa: %d destinatario(s)", g_nIds);

    for (;;) {
        wdt::selftestCheck(TASK_COMM);
        const EventBits_t bits = xEventGroupWaitBits(g_app.eg, EG_EVENT_PENDING | EG_WIFI_PRECONNECT, pdFALSE,
                                                     pdFALSE, pdMS_TO_TICKS(WDT_SUPERVISOR_PERIOD_MS));
        beat();
        const uint32_t now = millis();

        fd::Event front;
        xSemaphoreTake(g_app.eventsMutex, portMAX_DELAY);
        const bool hasEvent = g_app.events->peek(front);
        xSemaphoreGive(g_app.eventsMutex);
        if (!hasEvent) xEventGroupClearBits(g_app.eg, EG_EVENT_PENDING);

        const bool preconnect = bits & EG_WIFI_PRECONNECT;
        const bool needTime = timeNeeded(now);

        if (hasEvent && static_cast<int32_t>(now - g_nextAttemptMs) >= 0) {
            g_lastActivityMs = now;
            if (!ensureWifi()) {
                onSendFailure(front);
            } else {
                if (needTime) syncTime();
                if (sendFront(front)) {
                    g_backoff.reset();
                    g_nextAttemptMs = millis();
                    if (g_failing) xEventGroupClearBits(g_app.eg, EG_SEND_FAILING);
                    g_failing = false;
                    if (isUrgent(front)) appUi(UiCmd::SENT_OK);
                } else {
                    onSendFailure(front);
                }
            }
            g_lastActivityMs = millis();
        } else if (preconnect || needTime || WIFI_ALWAYS_ON) {
            if (needTime) g_lastNtpAttemptMs = now;  // evita insistir se o Wi-Fi falhar
            if (ensureWifi() && needTime) syncTime();
            g_lastActivityMs = millis();
        }

        if (g_wifiOn && !WIFI_ALWAYS_ON && !hasEvent && !preconnect &&
            millis() - g_lastActivityMs > WIFI_IDLE_OFF_MS) {
            wifiOff();
        }
    }
}

}  // namespace notifier
