/**
 * @file message_format.h
 * @brief Texto das mensagens ao cuidador e montagem da requisição do Telegram (RF07, RF13).
 *
 * Os textos aqui são a referência para o manual do usuário (docs/11-manual-usuario.md).
 * Qualquer mudança deve ser replicada lá (o teste UT-MS confere os títulos).
 */
#pragma once
#include <stddef.h>
#include <stdint.h>

#include "types.h"

namespace fd {

/// Contexto do momento do envio.
struct MessageContext {
    const char* owner_name;    ///< Nome do usuário (secrets.h)
    uint32_t now_epoch;        ///< Hora UTC atual (0 = desconhecida)
    uint32_t now_uptime_ms;    ///< millis() atual
    uint32_t boot_id;          ///< Boot atual
    int32_t tz_offset_s;       ///< Fuso (ex.: -10800)
    uint32_t cancel_window_s;  ///< Duração da janela (texto da queda)
};

/// "dd/mm/aaaa HH:MM:SS" a partir de hora UTC + fuso. Retorna o nº de caracteres.
size_t formatDateTime(uint32_t epoch_utc, int32_t tz_offset_s, char* out, size_t n);
/// Hora UTC do evento: própria, reconstruída (mesmo boot) ou 0 se impossível.
uint32_t resolveEventEpoch(const Event& e, const MessageContext& ctx);
/// Texto completo da mensagem. Retorna o nº de caracteres (truncado se n for pequeno).
size_t formatEventMessage(const Event& e, const MessageContext& ctx, char* out, size_t n);
/// Título (primeira linha) da mensagem de cada tipo.
const char* messageTitle(EventType t);

/// Codificação application/x-www-form-urlencoded (RFC 3986, espaço = %20).
size_t urlEncode(const char* in, char* out, size_t n);
/// "/bot<token>/sendMessage"
size_t buildTelegramPath(const char* token, char* out, size_t n);
/// "chat_id=<id>&text=<texto codificado>&disable_web_page_preview=true"
size_t buildTelegramBody(const char* chat_id, const char* text, char* out, size_t n);
/// true se a resposta JSON da API indica sucesso ("ok":true).
bool telegramResponseOk(const char* body);
/// Separa a lista "id1,id2" (sem espaços). Retorna quantos ids foram copiados.
int splitChatIds(const char* list, char ids[][24], int max_ids);

}  // namespace fd
