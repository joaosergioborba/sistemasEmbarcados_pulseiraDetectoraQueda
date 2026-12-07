/**
 * @file app.h
 * @brief Contexto compartilhado entre as tarefas: filas, event group, fila persistente.
 */
#pragma once
#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/event_groups.h>
#include <freertos/queue.h>
#include <freertos/semphr.h>

#include "event_queue.h"
#include "types.h"

/// Tarefas críticas supervisionadas pelo watchdog (a ordem define o id do heartbeat).
enum TaskId : uint8_t { TASK_ACQ = 0, TASK_DET, TASK_UI, TASK_COMM, TASK_CRITICAL_COUNT };

// Bits do event group egSystem
#define EG_EVENT_PENDING BIT0    ///< Há evento na fila persistente
#define EG_WIFI_PRECONNECT BIT1  ///< Janela de cancelamento aberta: conectar antecipadamente
#define EG_LOW_BATTERY BIT2      ///< Bateria fraca
#define EG_SENSOR_FAULT BIT3     ///< IMU com falha
#define EG_TIME_SYNCED BIT4      ///< Hora NTP válida
#define EG_SEND_FAILING BIT5     ///< Última tentativa de envio falhou

/// Comandos para a tarefa Alerta/UI.
enum class UiCmd : uint8_t { ALARM_START, ALARM_CANCELLED, SENDING, SOS_ACK, SENT_OK, SEND_FAILED, BOOT_OK };
/// Comandos dos botões para a tarefa Detecção.
enum class DetCmd : uint8_t { CANCEL, SOS };

struct AppContext {
    QueueHandle_t qSamples = nullptr;  ///< fd::ImuSample, Aquisição -> Detecção
    QueueHandle_t qUiCmd = nullptr;    ///< UiCmd, Detecção/Comunicação -> UI
    QueueHandle_t qDetCmd = nullptr;   ///< DetCmd, UI -> Detecção
    EventGroupHandle_t eg = nullptr;
    SemaphoreHandle_t eventsMutex = nullptr;
    fd::IKeyValueStore* store = nullptr;
    fd::EventQueue* events = nullptr;
    uint32_t bootId = 0;
    volatile uint8_t batteryPct = fd::BATTERY_PCT_UNKNOWN;
    volatile bool debugStream = false;
    volatile bool accelCalRequest = false;
};

extern AppContext g_app;

/// Hora UTC atual se sincronizada, senão 0.
uint32_t appEpochNow();
/// Monta um evento com hora, bateria e boot atuais.
fd::Event appMakeEvent(fd::EventType type, uint8_t flags = 0);
/// Insere na fila persistente (thread-safe) e sinaliza a Comunicação.
bool appPushEvent(const fd::Event& e);
/// Envia comando para a UI sem bloquear.
void appUi(UiCmd c);
