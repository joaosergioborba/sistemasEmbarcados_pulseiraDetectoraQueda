/**
 * @file config.h
 * @brief Parâmetros de configuração do detector de quedas (fonte única).
 *
 * Todos os pinos, limiares, janelas, taxas e tempos limite do sistema ficam
 * aqui. Este arquivo NÃO depende do Arduino: é incluído também pelos testes
 * nativos no PC e pelo simulador (tools/), garantindo que firmware, testes e
 * simulação usem exatamente os mesmos valores.
 *
 * Unidades no sufixo do nome: _MS milissegundos, _S segundos, _G gravidades,
 * _DEG graus, _MV milivolts, _HZ hertz.
 *
 * Rastreabilidade: os IDs de requisito (RFxx/RNFxx) estão em docs/03-requisitos.md.
 */
#pragma once

#include <stdint.h>

// ============================================================================
// Pinagem (ver hardware/pinout.md; verificada por tools/check_pinout.py)
// ============================================================================
#define PIN_I2C_SDA 21      ///< I2C SDA do MPU6050
#define PIN_I2C_SCL 22      ///< I2C SCL do MPU6050
#define PIN_BUZZER 25       ///< Base de Q1 (buzzer ativo), nível alto = liga
#define PIN_LED_RED 26      ///< LED vermelho (220 Ω)
#define PIN_LED_GREEN 27    ///< LED verde (220 Ω)
#define PIN_VIBRATION 23    ///< Base de Q2 (vibracall), nível alto = liga
#define PIN_BTN_CANCEL 32   ///< Botão "Estou bem" (INPUT_PULLUP, ativo baixo)
#define PIN_BTN_SOS 33      ///< Botão SOS (INPUT_PULLUP, ativo baixo)
#define PIN_BATTERY_ADC 34  ///< ADC1_CH6, recebe VBAT/2

// ============================================================================
// Sistema
// ============================================================================
#define SERIAL_BAUD 115200
#define CPU_FREQ_MHZ 80  ///< 80 MHz reduz consumo e ainda permite Wi-Fi/TLS (RNF03)
#ifndef DEBUG_STREAM_DEFAULT
#define DEBUG_STREAM_DEFAULT 0  ///< 1 = inicia com stream CSV ligado (RF11)
#endif
#define FIRMWARE_VERSION "1.0.0"

// ============================================================================
// IMU — MPU6050 (RF01)
// ============================================================================
#define I2C_CLOCK_HZ 400000
#define I2C_TIMEOUT_MS 20           ///< Evita bloqueio indefinido do barramento
#define MPU6050_I2C_ADDR 0x68       ///< AD0 = GND
#define IMU_SAMPLE_RATE_HZ 100      ///< RF01: >= 50 Hz
#define IMU_SAMPLE_PERIOD_MS (1000 / IMU_SAMPLE_RATE_HZ)
#define IMU_ACCEL_RANGE_G 8         ///< ±8 g: impactos de queda podem passar de 4 g
#define IMU_GYRO_RANGE_DPS 500      ///< ±500 °/s
#define IMU_ACCEL_LSB_PER_G 4096.0f ///< Sensibilidade para ±8 g (datasheet)
#define IMU_GYRO_LSB_PER_DPS 65.5f  ///< Sensibilidade para ±500 °/s (datasheet)
#define IMU_DLPF_CFG 3              ///< Filtro passa-baixas interno ~44 Hz
#define IMU_INIT_ATTEMPTS 3         ///< Tentativas de inicialização no boot
#define IMU_REINIT_AFTER_ERRORS 10  ///< Erros seguidos de leitura até reinicializar
#define IMU_RETRY_INTERVAL_MS 2000  ///< Intervalo entre tentativas em modo de falha
#define IMU_GYRO_CAL_SAMPLES 100    ///< Amostras (1 s) para offset do giroscópio no boot (RF13: boot < 5 s)
#define IMU_GYRO_CAL_MAX_STD_DPS 2.0f ///< Só calibra se o dispositivo estiver parado
#define IMU_ACCEL_CAL_SAMPLES 200   ///< Amostras da calibração manual do acelerômetro

// ============================================================================
// Filtros (RF02)
// ============================================================================
#define COMPLEMENTARY_ALPHA 0.98f   ///< Peso do giroscópio no filtro complementar
#define REFERENCE_TAU_MS 2000       ///< Constante de tempo da gravidade de referência
#define BATTERY_AVG_LEN 6           ///< Média móvel das leituras de bateria (6 x 10 s = 1 min)

// ============================================================================
// Algoritmo de detecção (RF03, RF04, RF05)
// ============================================================================
#define FREEFALL_THRESHOLD_G 0.6f     ///< SVM abaixo disso = queda livre
#define FREEFALL_MIN_DURATION_MS 50   ///< Duração mínima para contar queda livre
#define FREEFALL_LOOKBACK_MS 1000     ///< Queda livre deve preceder o impacto neste prazo
#define REQUIRE_FREEFALL 0            ///< 1 = exige queda livre antes do impacto
#define IMPACT_THRESHOLD_G 2.5f       ///< RF03: limiar de impacto
#define POST_IMPACT_SETTLE_MS 1000    ///< Espera após o impacto (corpo se acomodando)
#define INACTIVITY_WINDOW_MS 2500     ///< RF04: janela de verificação de inatividade
#define INACTIVITY_SVM_STD_MAX_G 0.10f  ///< Desvio padrão máximo do SVM para "inativo"
#define INACTIVITY_SVM_MEAN_TOL_G 0.20f ///< |média(SVM) - 1 g| máximo para "inativo"
#define ORIENTATION_CHANGE_MIN_DEG 60.0f ///< RF04: mudança mínima de orientação
#define CANCEL_WINDOW_MS 20000        ///< RF05: janela de cancelamento (20 s)

// ============================================================================
// Botões (RF06, RF08)
// ============================================================================
#define BUTTON_DEBOUNCE_MS 30   ///< Tempo de estabilização do contato
#define SOS_HOLD_MS 1000        ///< SOS exige segurar 1 s (evita acionamento acidental)
#define UI_TASK_PERIOD_MS 20    ///< Período de varredura dos botões e LEDs

// ============================================================================
// Bateria (RF09) — divisor 100k/100k
// ============================================================================
#define BATTERY_DIVIDER_RATIO 2.0f
#define BATTERY_ADC_SAMPLES 16
#define BATTERY_READ_PERIOD_MS 10000
#define BATTERY_LOW_MV 3550         ///< Abaixo: bateria fraca (~10–15%)
#define BATTERY_LOW_CLEAR_MV 3700   ///< Acima: sai do estado fraco (histerese)
#define BATTERY_LOW_CONFIRM_READS 3 ///< Leituras seguidas para confirmar (picos de carga)

// ============================================================================
// Comunicação: Wi-Fi, NTP e Telegram (RF07, RF10, RNF02)
// ============================================================================
#define WIFI_CONNECT_TIMEOUT_MS 15000  ///< Espera total por conexão (em fatias)
#define WIFI_WAIT_SLICE_MS 250         ///< Fatia de espera entre alimentações do WDT
#define WIFI_IDLE_OFF_MS 30000         ///< Desliga o Wi-Fi após este tempo ocioso
#define WIFI_ALWAYS_ON 0               ///< 1 = Wi-Fi sempre ligado (menor latência, mais consumo)
#define HTTP_CONNECT_TIMEOUT_MS 2000
#define TLS_HANDSHAKE_TIMEOUT_S 2
#define HTTP_READ_TIMEOUT_MS 2500
#define TELEGRAM_HOST "api.telegram.org"
#define RETRY_BASE_MS 5000             ///< Primeiro intervalo de reenvio
#define RETRY_MAX_MS 300000            ///< Intervalo máximo de reenvio (5 min)
#define NTP_SERVER_1 "a.st1.ntp.br"
#define NTP_SERVER_2 "pool.ntp.org"
#define TZ_OFFSET_S (-3 * 3600)        ///< Horário de Brasília (UTC-3, sem horário de verão)
#define NTP_SYNC_TIMEOUT_MS 5000
#define NTP_RETRY_INTERVAL_MS (10UL * 60UL * 1000UL)      ///< Nova tentativa se não sincronizou
#define NTP_RESYNC_INTERVAL_MS (6UL * 3600UL * 1000UL)    ///< Ressincronização periódica
#define MESSAGE_DELAY_NOTE_S 120       ///< Acima disso a mensagem informa "enviada com atraso"
#define MAX_RECIPIENTS 4               ///< Máximo de chat_ids (cuidadores)

// ============================================================================
// Fila persistente de eventos (RF10)
// ============================================================================
#define EVENT_QUEUE_CAPACITY 16
#define NVS_NAMESPACE "falldet"

// ============================================================================
// Watchdog (RF12, RF13, RNF11)
// ============================================================================
#define WDT_TIMEOUT_S 8                ///< Timeout do Task Watchdog Timer (panic -> reset)
#define WDT_SUPERVISOR_PERIOD_MS 1000  ///< Período da tarefa supervisora
#define RNF11_MAX_RESET_MS 10000       ///< Meta do RNF11: travamento -> reinício <= 10 s
#define RF13_MAX_RESUME_MS 5000        ///< Meta do RF13: boot -> monitorando <= 5 s
/// Prazos de heartbeat por tarefa crítica (tempo máximo sem sinal de vida)
#define HB_DEADLINE_ACQ_MS 500    ///< Aquisição: ciclo de 10 ms
#define HB_DEADLINE_DET_MS 1000   ///< Detecção: espera amostra por até 100 ms
#define HB_DEADLINE_UI_MS 1000    ///< Alerta/UI: ciclo de 20 ms
#define HB_DEADLINE_COMM_MS 7000  ///< Comunicação: maior bloqueio permitido (HTTP)
#ifndef WDT_SELFTEST_DELAY_MS
#define WDT_SELFTEST_DELAY_MS 30000 ///< Atraso até o travamento proposital (WDT_SELFTEST)
#endif

// ============================================================================
// Tarefas FreeRTOS: prioridade, pilha (bytes), núcleo (RNF09)
// ============================================================================
#define TASK_ACQ_PRIO 5
#define TASK_ACQ_STACK 4096
#define TASK_ACQ_CORE 1
#define TASK_DET_PRIO 4
#define TASK_DET_STACK 4096
#define TASK_DET_CORE 1
#define TASK_UI_PRIO 3
#define TASK_UI_STACK 3072
#define TASK_UI_CORE 1
#define TASK_COMM_PRIO 2
#define TASK_COMM_STACK 10240  ///< TLS (mbedTLS) exige pilha maior
#define TASK_COMM_CORE 0
#define TASK_BATT_PRIO 1
#define TASK_BATT_STACK 3072
#define TASK_BATT_CORE 0
#define TASK_SUP_PRIO 6
#define TASK_SUP_STACK 3072
#define TASK_SUP_CORE 0
#define SAMPLE_QUEUE_LEN 32
#define UI_QUEUE_LEN 8
#define DET_CMD_QUEUE_LEN 8

// ============================================================================
// Verificações em tempo de compilação
// ============================================================================
static_assert(IMU_SAMPLE_RATE_HZ >= 50, "RF01: taxa de amostragem deve ser >= 50 Hz");
static_assert(1000 % IMU_SAMPLE_RATE_HZ == 0, "Período de amostragem deve ser inteiro em ms");
static_assert(WDT_TIMEOUT_S * 1000 + WDT_SUPERVISOR_PERIOD_MS <= RNF11_MAX_RESET_MS,
              "RNF11: timeout do watchdog + período do supervisor deve ser <= 10 s");
static_assert(HTTP_CONNECT_TIMEOUT_MS + TLS_HANDSHAKE_TIMEOUT_S * 1000 + HTTP_READ_TIMEOUT_MS
                  < HB_DEADLINE_COMM_MS,
              "Maior bloqueio de rede deve caber no prazo de heartbeat da Comunicação");
static_assert(HB_DEADLINE_COMM_MS < WDT_TIMEOUT_S * 1000,
              "Prazo de heartbeat deve ser menor que o timeout do watchdog");
static_assert(HB_DEADLINE_ACQ_MS < WDT_TIMEOUT_S * 1000 && HB_DEADLINE_DET_MS < WDT_TIMEOUT_S * 1000 &&
                  HB_DEADLINE_UI_MS < WDT_TIMEOUT_S * 1000,
              "Prazos de heartbeat devem ser menores que o timeout do watchdog");
static_assert(WIFI_WAIT_SLICE_MS < HB_DEADLINE_COMM_MS, "Fatia de espera deve caber no prazo");
static_assert(BATTERY_LOW_CLEAR_MV > BATTERY_LOW_MV, "Histerese da bateria invertida");
static_assert(4200 / BATTERY_DIVIDER_RATIO < 3300, "Tensão no ADC deve ficar abaixo de 3,3 V");
static_assert(CANCEL_WINDOW_MS >= 5000, "Janela de cancelamento curta demais para idosos");
static_assert(EVENT_QUEUE_CAPACITY >= 4 && EVENT_QUEUE_CAPACITY <= 64, "Capacidade da fila");
static_assert(MAX_RECIPIENTS <= 8, "sent_mask do evento tem 8 bits");
