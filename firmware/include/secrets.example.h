/**
 * @file secrets.example.h
 * @brief MODELO de credenciais. Copie para secrets.h (ignorado pelo Git) e preencha:
 *
 *     cp include/secrets.example.h include/secrets.h
 *
 * NUNCA versione o secrets.h. Veja docs/12-manual-tecnico.md, Seção 7.
 */
#pragma once

#define WIFI_SSID "NOME_DA_REDE_WIFI"
#define WIFI_PASSWORD "SENHA_DA_REDE_WIFI"

/// Token entregue pelo @BotFather (formato 123456789:ABCdef...)
#define TELEGRAM_BOT_TOKEN "000000000:TOKEN_DE_EXEMPLO_SUBSTITUA"
/// chat_id de cada cuidador, separados por vírgula, sem espaços (até MAX_RECIPIENTS)
#define TELEGRAM_CHAT_IDS "000000000"

/// Nome do usuário que aparece nas mensagens (ex.: "Dona Maria")
#define DEVICE_OWNER_NAME "Nome do Usuário"

/// Opcional: certificado raiz (PEM) para validar o servidor do Telegram.
/// Sem ele, a conexão TLS é cifrada mas o servidor NÃO é autenticado (setInsecure).
// #define TELEGRAM_ROOT_CA "-----BEGIN CERTIFICATE-----\n...\n-----END CERTIFICATE-----\n"
