/**
 * @file log_codes.h
 * @brief Códigos de erro do log serial (tabela no manual técnico, Seção 10).
 *
 * Formato das linhas: "[<millis>][<nível>] <mensagem>" onde nível = INF, E01..E12.
 */
#pragma once
#include <Arduino.h>

enum LogCode : uint8_t {
    E01_IMU_NOT_FOUND = 1,   ///< MPU6050 não responde no boot
    E02_IMU_READ_FAIL = 2,   ///< Erros seguidos de leitura; reinicializando
    E03_WIFI_TIMEOUT = 3,    ///< Wi-Fi não conectou no prazo
    E04_HTTP_FAIL = 4,       ///< Falha HTTP/TLS (código < 0 ou != 200)
    E05_TELEGRAM_REFUSED = 5,///< API respondeu ok:false (token/chat_id inválido)
    E06_NTP_TIMEOUT = 6,     ///< Hora não sincronizada no prazo
    E07_QUEUE_DROP = 7,      ///< Fila cheia: evento antigo descartado
    E08_NVS_FAIL = 8,        ///< Falha ao gravar na NVS
    E09_SAMPLE_OVERFLOW = 9, ///< Fila de amostras cheia (Detecção atrasada)
    E10_HEARTBEAT_LATE = 10, ///< Tarefa sem heartbeat: watchdog vai reiniciar
    E11_IMU_CAL_SKIPPED = 11,///< Calibração do giroscópio ignorada (em movimento)
    E12_SECRETS_EXAMPLE = 12,///< Compilado sem secrets.h
};

#define LOGI(fmt, ...) Serial.printf("[%lu][INF] " fmt "\n", (unsigned long)millis(), ##__VA_ARGS__)
#define LOGE(code, fmt, ...) \
    Serial.printf("[%lu][E%02u] " fmt "\n", (unsigned long)millis(), (unsigned)(code), ##__VA_ARGS__)
