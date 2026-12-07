#include "message_format.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "config.h"
#include "reset_reason.h"

namespace fd {

namespace {

/// Converte dias desde 1970-01-01 em data civil (algoritmo de H. Hinnant).
void civilFromDays(int32_t z, int& y, unsigned& m, unsigned& d) {
    z += 719468;
    const int32_t era = (z >= 0 ? z : z - 146096) / 146097;
    const unsigned doe = static_cast<unsigned>(z - era * 146097);
    const unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    y = static_cast<int>(yoe) + era * 400;
    const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const unsigned mp = (5 * doy + 2) / 153;
    d = doy - (153 * mp + 2) / 5 + 1;
    m = mp < 10 ? mp + 3 : mp - 9;
    if (m <= 2) y++;
}

/// Acrescenta texto formatado ao buffer, controlando o tamanho.
struct Writer {
    Writer(char* o, size_t sz) : out(o), n(sz) {}
    char* out;
    size_t n;
    size_t len = 0;
    void add(const char* fmt, ...) __attribute__((format(printf, 2, 3)));
};

void Writer::add(const char* fmt, ...) {
    if (len >= n) return;
    va_list ap;
    va_start(ap, fmt);
    const int w = vsnprintf(out + len, n - len, fmt, ap);
    va_end(ap);
    if (w > 0) len += static_cast<size_t>(w);
    if (len >= n) len = n - 1;
}

}  // namespace

size_t formatDateTime(uint32_t epoch_utc, int32_t tz_offset_s, char* out, size_t n) {
    const int64_t local = static_cast<int64_t>(epoch_utc) + tz_offset_s;
    int32_t days = static_cast<int32_t>(local / 86400);
    int32_t secs = static_cast<int32_t>(local % 86400);
    if (secs < 0) {
        secs += 86400;
        days -= 1;
    }
    int y;
    unsigned m, d;
    civilFromDays(days, y, m, d);
    const int w = snprintf(out, n, "%02u/%02u/%04d %02d:%02d:%02d", d, m, y, secs / 3600, (secs / 60) % 60,
                           secs % 60);
    return w < 0 ? 0 : static_cast<size_t>(w);
}

uint32_t resolveEventEpoch(const Event& e, const MessageContext& ctx) {
    if (e.epoch != 0) return e.epoch;
    if (ctx.now_epoch != 0 && e.boot_id == ctx.boot_id && ctx.now_uptime_ms >= e.uptime_ms) {
        return ctx.now_epoch - (ctx.now_uptime_ms - e.uptime_ms) / 1000;
    }
    return 0;
}

const char* messageTitle(EventType t) {
    switch (t) {
        case EventType::FALL: return "🚨 ALERTA DE QUEDA";
        case EventType::SOS: return "🆘 PEDIDO DE SOCORRO (SOS)";
        case EventType::LOW_BATTERY: return "🔋 BATERIA FRACA";
        case EventType::REBOOT: return "ℹ️ DISPOSITIVO REINICIADO";
        case EventType::SENSOR_FAULT: return "⚠️ FALHA NO SENSOR";
        case EventType::NONE: break;
    }
    return "Evento";
}

size_t formatEventMessage(const Event& e, const MessageContext& ctx, char* out, size_t n) {
    if (n == 0) return 0;
    out[0] = '\0';
    Writer w{out, n};
    const char* who = (ctx.owner_name && ctx.owner_name[0]) ? ctx.owner_name : "o usuário";
    const EventType type = static_cast<EventType>(e.type);

    char when[24];
    const uint32_t ev_epoch = resolveEventEpoch(e, ctx);
    if (ev_epoch) {
        formatDateTime(ev_epoch, ctx.tz_offset_s, when, sizeof(when));
    } else {
        snprintf(when, sizeof(when), "não disponível");
    }
    char batt[24];
    if (e.battery_pct <= 100) {
        snprintf(batt, sizeof(batt), "%u%%", e.battery_pct);
    } else {
        snprintf(batt, sizeof(batt), "não disponível");
    }

    w.add("%s\n", messageTitle(type));
    switch (type) {
        case EventType::FALL:
            if (e.flags & EVF_RESUMED_AFTER_RESET) {
                w.add("%s pode ter sofrido uma queda. O dispositivo reiniciou durante o alarme e o alerta foi "
                      "enviado por segurança.\n",
                      who);
            } else {
                w.add("%s pode ter sofrido uma queda. O alarme tocou por %lu segundos e não foi cancelado.\n", who,
                      static_cast<unsigned long>(ctx.cancel_window_s));
            }
            w.add("📅 Data/hora: %s\n🔋 Bateria: %s\n", when, batt);
            w.add("👉 Procure a pessoa imediatamente. Se não conseguir contato, ligue 192 (SAMU).");
            break;
        case EventType::SOS:
            w.add("%s apertou o botão SOS e precisa de ajuda.\n", who);
            w.add("📅 Data/hora: %s\n🔋 Bateria: %s\n", when, batt);
            w.add("👉 Entre em contato ou vá até a pessoa imediatamente.");
            break;
        case EventType::LOW_BATTERY:
            w.add("A bateria do dispositivo de %s está em %s.\n", who, batt);
            w.add("📅 Data/hora: %s\n", when);
            w.add("👉 Coloque o dispositivo para carregar assim que possível. Sem bateria, ele não detecta quedas.");
            break;
        case EventType::REBOOT:
            w.add("O dispositivo de %s reiniciou automaticamente.\n", who);
            w.add("Causa: %s\n", resetCauseDescription(static_cast<ResetCause>(e.reset_cause)));
            w.add("📅 Data/hora: %s\n", when);
            w.add("🔁 Reinícios por watchdog até agora: %u\n", e.extra);
            w.add("✅ O monitoramento já foi retomado. Se esta mensagem se repetir com frequência, avise a equipe "
                  "técnica.");
            break;
        case EventType::SENSOR_FAULT:
            w.add("O sensor de movimento do dispositivo de %s não está respondendo. Quedas NÃO estão sendo "
                  "detectadas.\n",
                  who);
            w.add("📅 Data/hora: %s\n", when);
            w.add("👉 Desligue e ligue o dispositivo. Se continuar, avise a equipe técnica.");
            break;
        case EventType::NONE:
            break;
    }
    if (ev_epoch && ctx.now_epoch > ev_epoch && (ctx.now_epoch - ev_epoch) > MESSAGE_DELAY_NOTE_S) {
        w.add("\n⏱️ Mensagem enviada com atraso (sem conexão no momento do evento).");
    }
    return w.len;
}

size_t urlEncode(const char* in, char* out, size_t n) {
    static const char HEX[] = "0123456789ABCDEF";
    size_t len = 0;
    if (n == 0) return 0;
    for (const unsigned char* p = reinterpret_cast<const unsigned char*>(in); *p; ++p) {
        const unsigned char c = *p;
        const bool unreserved = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
                                c == '-' || c == '_' || c == '.' || c == '~';
        if (unreserved) {
            if (len + 1 >= n) break;
            out[len++] = static_cast<char>(c);
        } else {
            if (len + 3 >= n) break;
            out[len++] = '%';
            out[len++] = HEX[c >> 4];
            out[len++] = HEX[c & 0x0F];
        }
    }
    out[len] = '\0';
    return len;
}

size_t buildTelegramPath(const char* token, char* out, size_t n) {
    const int w = snprintf(out, n, "/bot%s/sendMessage", token);
    return w < 0 ? 0 : static_cast<size_t>(w);
}

size_t buildTelegramBody(const char* chat_id, const char* text, char* out, size_t n) {
    char id_enc[48];
    urlEncode(chat_id, id_enc, sizeof(id_enc));
    int w = snprintf(out, n, "chat_id=%s&disable_web_page_preview=true&text=", id_enc);
    if (w < 0 || static_cast<size_t>(w) >= n) return 0;
    return static_cast<size_t>(w) + urlEncode(text, out + w, n - static_cast<size_t>(w));
}

bool telegramResponseOk(const char* body) {
    if (!body) return false;
    return strstr(body, "\"ok\":true") != nullptr || strstr(body, "\"ok\": true") != nullptr;
}

int splitChatIds(const char* list, char ids[][24], int max_ids) {
    int count = 0;
    const char* p = list;
    while (p && *p && count < max_ids) {
        const char* comma = strchr(p, ',');
        size_t len = comma ? static_cast<size_t>(comma - p) : strlen(p);
        if (len > 0 && len < 24) {
            memcpy(ids[count], p, len);
            ids[count][len] = '\0';
            count++;
        }
        p = comma ? comma + 1 : nullptr;
    }
    return count;
}

}  // namespace fd
