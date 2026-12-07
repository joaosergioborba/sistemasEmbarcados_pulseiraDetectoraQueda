/**
 * @file main.cpp
 * @brief Inicialização e tarefas FreeRTOS do detector de quedas.
 *
 * Tarefas (prioridade, pilha e núcleo em config.h; diagrama em
 * docs/diagramas/arq-software.mmd):
 *   Aquisição   — lê o MPU6050 a 100 Hz (vTaskDelayUntil) e publica em qSamples.   [crítica]
 *   Detecção    — roda o FallDetector, trata botões, gera eventos, CSV de debug.   [crítica]
 *   Alerta/UI   — varre botões (20 ms) e aciona LEDs/buzzer/vibracall.             [crítica]
 *   Comunicação — Wi-Fi, NTP, Telegram, fila persistente (notifier.cpp).          [crítica]
 *   Bateria     — mede a tensão a cada 10 s e avisa bateria fraca.
 *   Supervisora — alimenta o watchdog só se todas as críticas estiverem vivas.
 */
#include <Arduino.h>
#include <time.h>

#include "alert.h"
#include "app.h"
#include "battery.h"
#include "battery_logic.h"
#include "buttons.h"
#include "config.h"
#include "fall_detector.h"
#include "filter.h"
#include "imu.h"
#include "log_codes.h"
#include "notifier.h"
#include "nvs_store.h"
#include "patterns.h"
#include "reset_reason.h"
#include "watchdog_manager.h"

AppContext g_app;

namespace {
NvsStore g_store;
fd::EventQueue g_events(g_store);
Imu g_imu;
fd::FallDetector g_detector;

constexpr uint32_t VALID_EPOCH = 1700000000UL;
constexpr uint32_t IMU_CAL_MAGIC = 0x46444943;  // "FDIC"
constexpr const char* KEY_IMU_CAL = "imu_cal";
constexpr uint32_t DET_QUEUE_WAIT_MS = 100;     ///< Espera máxima por amostra na Detecção
constexpr uint32_t OVERFLOW_LOG_PERIOD_MS = 1000;
constexpr uint32_t BOOT_IMU_RETRY_DELAY_MS = 100;

struct ImuCalBlob {
    uint32_t magic;
    ImuOffsets off;
};

void saveImuOffsets() {
    ImuCalBlob b{IMU_CAL_MAGIC, g_imu.offsets()};
    if (!g_store.save(KEY_IMU_CAL, &b, sizeof(b))) LOGE(E08_NVS_FAIL, "falha ao gravar calibracao do IMU");
}

// ============================================================================ Tarefa Aquisição
void acquisitionTask(void*) {
    wdt::subscribeCurrentTask(TASK_ACQ);
    const TickType_t period = pdMS_TO_TICKS(IMU_SAMPLE_PERIOD_MS);
    TickType_t last = xTaskGetTickCount();
    bool fault = xEventGroupGetBits(g_app.eg) & EG_SENSOR_FAULT;
    bool faultReported = fault;  // falha no boot já gerou evento em setup()
    int errors = 0;
    uint32_t lastRetry = millis(), overflow = 0, lastOverflowLog = millis();
    // Calibração manual do acelerômetro (comando serial 'c')
    int calN = 0;
    double calSum[3] = {0, 0, 0};

    LOGI("Aquisicao ativa: monitorando %lu ms apos o boot (meta RF13 <= %d ms)", (unsigned long)millis(),
         RF13_MAX_RESUME_MS);
    for (;;) {
        vTaskDelayUntil(&last, period);
        wdt::selftestCheck(TASK_ACQ);
        const uint32_t now = millis();
        if (!fault) {
            fd::ImuSample s;
            if (g_imu.read(s, now)) {
                errors = 0;
                if (g_app.accelCalRequest) {
                    const ImuOffsets& o = g_imu.offsets();
                    calSum[0] += s.ax + o.ax;
                    calSum[1] += s.ay + o.ay;
                    calSum[2] += s.az + o.az;
                    if (++calN >= IMU_ACCEL_CAL_SAMPLES) {
                        ImuOffsets n = o;
                        n.ax = calSum[0] / calN - 1.0f;  // posição de referência: eixo X para cima (+1 g)
                        n.ay = calSum[1] / calN;
                        n.az = calSum[2] / calN;
                        g_imu.setOffsets(n);
                        saveImuOffsets();
                        LOGI("Calibracao do acelerometro: offsets ax=%.4f ay=%.4f az=%.4f g", n.ax, n.ay, n.az);
                        g_app.accelCalRequest = false;
                        calN = 0;
                        calSum[0] = calSum[1] = calSum[2] = 0;
                    }
                }
                if (xQueueSend(g_app.qSamples, &s, 0) != pdTRUE) overflow++;
            } else if (++errors >= IMU_REINIT_AFTER_ERRORS) {
                LOGE(E02_IMU_READ_FAIL, "%d erros seguidos de leitura do IMU: reinicializando", errors);
                errors = 0;
                lastRetry = now;
                if (!g_imu.begin()) {
                    fault = true;
                    xEventGroupSetBits(g_app.eg, EG_SENSOR_FAULT);
                    if (!faultReported) {
                        appPushEvent(appMakeEvent(fd::EventType::SENSOR_FAULT));
                        faultReported = true;
                    }
                }
                last = xTaskGetTickCount();
            }
        } else if (now - lastRetry >= IMU_RETRY_INTERVAL_MS) {
            lastRetry = now;
            if (g_imu.begin()) {
                fault = false;
                faultReported = false;
                xEventGroupClearBits(g_app.eg, EG_SENSOR_FAULT);
                LOGI("IMU recuperado (WHO_AM_I=0x%02X)", g_imu.whoAmI());
            }
            last = xTaskGetTickCount();
        }
        if (overflow && now - lastOverflowLog >= OVERFLOW_LOG_PERIOD_MS) {
            LOGE(E09_SAMPLE_OVERFLOW, "%lu amostras descartadas (fila cheia)", (unsigned long)overflow);
            overflow = 0;
            lastOverflowLog = now;
        }
        wdt::feed(TASK_ACQ);  // ciclo válido concluído
    }
}

// ============================================================================ Tarefa Detecção
void printDebugCsv(const fd::ImuSample& s) {
    Serial.printf("%lu,%.3f,%.3f,%.3f,%.2f,%.2f,%.2f,%.3f,%s\n", (unsigned long)s.t_ms, s.ax, s.ay, s.az, s.gx, s.gy,
                  s.gz, g_detector.svm(), fd::stateName(g_detector.state()));
}

void detectionTask(void*) {
    wdt::subscribeCurrentTask(TASK_DET);
    fd::Event pending{};  // evento da queda em janela de cancelamento
    for (;;) {
        wdt::selftestCheck(TASK_DET);
        fd::ImuSample s;
        fd::DetectorEvent ev;
        if (xQueueReceive(g_app.qSamples, &s, pdMS_TO_TICKS(DET_QUEUE_WAIT_MS)) == pdTRUE) {
            ev = g_detector.update(s);
            if (g_app.debugStream) printDebugCsv(s);
        } else {
            ev = g_detector.tick(millis());  // sem amostras (sensor falhou): a janela continua correndo
        }

        // Comandos dos botões
        DetCmd cmd;
        while (xQueueReceive(g_app.qDetCmd, &cmd, 0) == pdTRUE) {
            const uint32_t now = millis();
            if (cmd == DetCmd::CANCEL && g_detector.cancel(now)) {
                ev = fd::DetectorEvent::CANCELLED;
            } else if (cmd == DetCmd::SOS && g_detector.triggerSos(now)) {
                ev = fd::DetectorEvent::SOS_TRIGGERED;
            }
        }

        switch (ev) {
            case fd::DetectorEvent::IMPACT_DETECTED:
                LOGI("Impacto: pico %.2f g (queda livre: %s)", g_detector.lastImpactPeakG(),
                     g_detector.lastFallHadFreefall() ? "sim" : "nao");
                break;
            case fd::DetectorEvent::FALSE_ALARM_DISCARDED:
                LOGI("Impacto descartado: std=%.3f g media=%.3f g orientacao=%.1f graus",
                     g_detector.lastInactivityStd(), g_detector.lastInactivityMean(),
                     g_detector.lastOrientationChange());
                break;
            case fd::DetectorEvent::FALL_CONFIRMED:
                pending = appMakeEvent(fd::EventType::FALL,
                                       g_detector.lastFallHadFreefall() ? fd::EVF_FREEFALL : 0);
                if (!fd::savePendingAlert(*g_app.store, pending)) LOGE(E08_NVS_FAIL, "falha ao gravar alerta pendente");
                appUi(UiCmd::ALARM_START);
                xEventGroupSetBits(g_app.eg, EG_WIFI_PRECONNECT);
                LOGI("QUEDA CONFIRMADA (std=%.3f g, orientacao=%.1f graus): janela de %d ms",
                     g_detector.lastInactivityStd(), g_detector.lastOrientationChange(), CANCEL_WINDOW_MS);
                break;
            case fd::DetectorEvent::CANCELLED:
                fd::clearPendingAlert(*g_app.store);
                xEventGroupClearBits(g_app.eg, EG_WIFI_PRECONNECT);
                appUi(UiCmd::ALARM_CANCELLED);
                LOGI("Alerta cancelado pelo usuario");
                break;
            case fd::DetectorEvent::ALERT_TIMEOUT_SEND:
                appUi(UiCmd::SENDING);
                appPushEvent(pending);
                fd::clearPendingAlert(*g_app.store);
                xEventGroupClearBits(g_app.eg, EG_WIFI_PRECONNECT);
                g_detector.notifySent();
                LOGI("Janela esgotada: evento de queda enfileirado");
                break;
            case fd::DetectorEvent::SOS_TRIGGERED:
                appUi(UiCmd::SOS_ACK);
                appPushEvent(appMakeEvent(fd::EventType::SOS));
                fd::clearPendingAlert(*g_app.store);  // SOS substitui um alerta de queda em curso
                xEventGroupClearBits(g_app.eg, EG_WIFI_PRECONNECT);
                g_detector.notifySent();
                LOGI("SOS acionado: evento enfileirado");
                break;
            case fd::DetectorEvent::NONE:
                break;
        }
        wdt::feed(TASK_DET);
    }
}

// ============================================================================ Tarefa Alerta/UI
void uiTask(void*) {
    wdt::subscribeCurrentTask(TASK_UI);
    TickType_t last = xTaskGetTickCount();
    fd::UiPattern fg = fd::UiPattern::BOOT_OK, bg = fd::UiPattern::IDLE;
    bool fgActive = false;
    uint32_t fgStart = millis(), bgStart = millis();
    for (;;) {
        vTaskDelayUntil(&last, pdMS_TO_TICKS(UI_TASK_PERIOD_MS));
        wdt::selftestCheck(TASK_UI);
        const uint32_t now = millis();

        fd::ButtonEvent bc, bs;
        buttons::poll(now, bc, bs);
        if (bc == fd::ButtonEvent::PRESSED) {
            const DetCmd c = DetCmd::CANCEL;
            xQueueSend(g_app.qDetCmd, &c, 0);
        }
        if (bs == fd::ButtonEvent::LONG_PRESS) {
            const DetCmd c = DetCmd::SOS;
            xQueueSend(g_app.qDetCmd, &c, 0);
        }

        UiCmd cmd;
        while (xQueueReceive(g_app.qUiCmd, &cmd, 0) == pdTRUE) {
            fd::UiPattern p = fd::UiPattern::IDLE;
            bool show = true;
            switch (cmd) {
                case UiCmd::BOOT_OK: p = fd::UiPattern::BOOT_OK; break;
                case UiCmd::ALARM_START: p = fd::UiPattern::ALARM; break;
                case UiCmd::ALARM_CANCELLED: p = fd::UiPattern::CANCELLED; break;
                case UiCmd::SENDING: p = fd::UiPattern::SENDING; break;
                case UiCmd::SOS_ACK: p = fd::UiPattern::SOS_ACK; break;
                case UiCmd::SENT_OK: p = fd::UiPattern::SENT_OK; break;
                case UiCmd::SEND_FAILED:
                    show = false;  // volta ao fundo, que mostrará SEND_PENDING
                    if (fgActive && (fg == fd::UiPattern::SENDING || fg == fd::UiPattern::SOS_ACK)) fgActive = false;
                    break;
            }
            // Um alarme em curso só é substituído por cancelamento, envio ou SOS
            if (show && !(fgActive && fg == fd::UiPattern::ALARM && p == fd::UiPattern::BOOT_OK)) {
                fg = p;
                fgActive = true;
                fgStart = now;
            }
        }
        if (fgActive) {
            const uint32_t dur = fd::patternDurationMs(fg);
            if (dur && now - fgStart >= dur) {
                if (fg == fd::UiPattern::SOS_ACK) {
                    fg = fd::UiPattern::SENDING;  // aguardando confirmação de entrega
                    fgStart = now;
                } else {
                    fgActive = false;
                }
            }
        }
        const EventBits_t bits = xEventGroupGetBits(g_app.eg);
        const fd::UiPattern nbg = fd::backgroundPattern(bits & EG_SENSOR_FAULT, bits & EG_SEND_FAILING,
                                                        bits & EG_LOW_BATTERY);
        if (nbg != bg) {
            bg = nbg;
            bgStart = now;
        }
        alert::apply(fgActive ? fd::patternOutputs(fg, now - fgStart) : fd::patternOutputs(bg, now - bgStart));
        wdt::feed(TASK_UI);
    }
}

// ============================================================================ Tarefa Bateria
void batteryTask(void*) {
    fd::BatteryMonitor mon(BATTERY_LOW_MV, BATTERY_LOW_CLEAR_MV, BATTERY_LOW_CONFIRM_READS);
    fd::MovingAverage avg(BATTERY_AVG_LEN);
    for (;;) {
        const int mv = static_cast<int>(avg.push(static_cast<float>(battery::readMv())));
        g_app.batteryPct = static_cast<uint8_t>(fd::batteryPercentFromMv(mv));
        switch (mon.update(mv)) {
            case fd::BatteryTransition::BECAME_LOW:
                xEventGroupSetBits(g_app.eg, EG_LOW_BATTERY);
                appPushEvent(appMakeEvent(fd::EventType::LOW_BATTERY));
                LOGI("Bateria fraca: %d mV (%u%%)", mv, g_app.batteryPct);
                break;
            case fd::BatteryTransition::RECOVERED:
                xEventGroupClearBits(g_app.eg, EG_LOW_BATTERY);
                LOGI("Bateria recuperada: %d mV", mv);
                break;
            case fd::BatteryTransition::NONE:
                break;
        }
        vTaskDelay(pdMS_TO_TICKS(BATTERY_READ_PERIOD_MS));
    }
}

void createTask(TaskFunction_t fn, const char* name, uint32_t stack, UBaseType_t prio, BaseType_t core) {
    if (xTaskCreatePinnedToCore(fn, name, stack, nullptr, prio, nullptr, core) != pdPASS) {
        LOGI("FALHA ao criar tarefa %s: reiniciando", name);
        delay(100);
        ESP.restart();
    }
}

void printStatus() {
    const EventBits_t b = xEventGroupGetBits(g_app.eg);
    xSemaphoreTake(g_app.eventsMutex, portMAX_DELAY);
    const int q = g_app.events->size();
    xSemaphoreGive(g_app.eventsMutex);
    LOGI("STATUS v%s estado=%s svm=%.2f incl=%.1f bateria=%u%% fila=%d wifi_pre=%d hora=%d falha_imu=%d heap=%u",
         FIRMWARE_VERSION, fd::stateName(g_detector.state()), g_detector.svm(), g_detector.tiltDeg(),
         g_app.batteryPct, q, (b & EG_WIFI_PRECONNECT) ? 1 : 0, (b & EG_TIME_SYNCED) ? 1 : 0,
         (b & EG_SENSOR_FAULT) ? 1 : 0, (unsigned)ESP.getFreeHeap());
}
}  // namespace

// ============================================================================ API de app.h
uint32_t appEpochNow() {
    if (!(xEventGroupGetBits(g_app.eg) & EG_TIME_SYNCED)) return 0;
    const uint32_t t = static_cast<uint32_t>(time(nullptr));
    return t >= VALID_EPOCH ? t : 0;
}

fd::Event appMakeEvent(fd::EventType type, uint8_t flags) {
    fd::Event e{};
    e.type = static_cast<uint8_t>(type);
    e.flags = flags;
    e.epoch = appEpochNow();
    e.uptime_ms = millis();
    e.boot_id = g_app.bootId;
    e.battery_pct = g_app.batteryPct;
    return e;
}

bool appPushEvent(const fd::Event& e) {
    xSemaphoreTake(g_app.eventsMutex, portMAX_DELAY);
    const fd::PushResult r = g_app.events->push(e);
    xSemaphoreGive(g_app.eventsMutex);
    if (r == fd::PushResult::OK_DROPPED_OLDEST) LOGE(E07_QUEUE_DROP, "fila cheia: evento mais antigo descartado");
    if (r == fd::PushResult::PERSIST_FAILED) LOGE(E08_NVS_FAIL, "evento na RAM, mas nao gravado na NVS");
    xEventGroupSetBits(g_app.eg, EG_EVENT_PENDING);
    return r != fd::PushResult::PERSIST_FAILED;
}

void appUi(UiCmd c) { xQueueSend(g_app.qUiCmd, &c, 0); }

/// Comandos de depuração pela serial (chamado pela supervisora a cada 1 s).
void appServiceSerial() {
    while (Serial.available()) {
        switch (Serial.read()) {
            case 'd':
                g_app.debugStream = !g_app.debugStream;
                if (g_app.debugStream) Serial.println("timestamp_ms,ax,ay,az,gx,gy,gz,svm,estado");
                break;
            case 's': printStatus(); break;
            case 'c':
                LOGI("Calibrando acelerometro: mantenha o dispositivo PARADO, eixo X para cima, por 2 s");
                g_app.accelCalRequest = true;
                break;
            case 'h':
                LOGI("Comandos: d=liga/desliga CSV, s=status, c=calibrar acelerometro, h=ajuda");
                break;
            default: break;
        }
    }
}

// ============================================================================ setup / loop
void setup() {
    Serial.setTxBufferSize(1024);
    Serial.begin(SERIAL_BAUD);
    setCpuFrequencyMhz(CPU_FREQ_MHZ);
    alert::begin();
    buttons::begin();
    LOGI("Detector de quedas v%s", FIRMWARE_VERSION);

    if (!g_store.begin(NVS_NAMESPACE)) LOGE(E08_NVS_FAIL, "NVS indisponivel");
    const wdt::BootInfo boot = wdt::handleBoot(g_store);

    g_app.bootId = boot.bootCount;
    g_app.qSamples = xQueueCreate(SAMPLE_QUEUE_LEN, sizeof(fd::ImuSample));
    g_app.qUiCmd = xQueueCreate(UI_QUEUE_LEN, sizeof(UiCmd));
    g_app.qDetCmd = xQueueCreate(DET_CMD_QUEUE_LEN, sizeof(DetCmd));
    g_app.eg = xEventGroupCreate();
    g_app.eventsMutex = xSemaphoreCreateMutex();
    g_app.store = &g_store;
    g_app.events = &g_events;
    g_app.debugStream = DEBUG_STREAM_DEFAULT;

    battery::begin();
    g_app.batteryPct = static_cast<uint8_t>(fd::batteryPercentFromMv(battery::readMv()));

    const int pendingCount = g_events.load();
    if (pendingCount) {
        xEventGroupSetBits(g_app.eg, EG_EVENT_PENDING);
        LOGI("%d evento(s) nao enviado(s) recuperado(s) da NVS", pendingCount);
    }
    // Alerta pendente interrompido por reinício: envia por segurança (RN02)
    fd::Event pend;
    if (fd::loadPendingAlert(g_store, pend)) {
        pend.flags |= fd::EVF_RESUMED_AFTER_RESET;
        appPushEvent(pend);
        fd::clearPendingAlert(g_store);
        LOGI("Alerta de queda pendente retomado apos reinicio");
    }
    if (fd::isAbnormalCause(boot.cause)) {
        fd::Event r = appMakeEvent(fd::EventType::REBOOT);
        r.reset_cause = static_cast<uint8_t>(boot.cause);
        r.extra = static_cast<uint16_t>(boot.wdtCount > 0xFFFF ? 0xFFFF : boot.wdtCount);
        appPushEvent(r);
    }

    // IMU: offsets salvos, inicialização e calibração do giroscópio
    ImuCalBlob cal;
    if (g_store.load(KEY_IMU_CAL, &cal, sizeof(cal)) && cal.magic == IMU_CAL_MAGIC) g_imu.setOffsets(cal.off);
    bool imuOk = false;
    for (int i = 0; i < IMU_INIT_ATTEMPTS && !imuOk; ++i) {
        imuOk = g_imu.begin();
        if (!imuOk) delay(BOOT_IMU_RETRY_DELAY_MS);
    }
    if (imuOk) {
        LOGI("MPU6050 ok (WHO_AM_I=0x%02X)", g_imu.whoAmI());
        if (g_imu.calibrateGyro(IMU_GYRO_CAL_SAMPLES, IMU_GYRO_CAL_MAX_STD_DPS)) {
            saveImuOffsets();
        } else {
            LOGE(E11_IMU_CAL_SKIPPED, "dispositivo em movimento: usando offsets do giroscopio salvos");
        }
    } else {
        LOGE(E01_IMU_NOT_FOUND, "MPU6050 nao responde (verifique SDA=GPIO%d, SCL=GPIO%d, 3V3, GND)", PIN_I2C_SDA,
             PIN_I2C_SCL);
        xEventGroupSetBits(g_app.eg, EG_SENSOR_FAULT);
        appPushEvent(appMakeEvent(fd::EventType::SENSOR_FAULT));
    }
    if (!notifier::secretsConfigured())
        LOGE(E12_SECRETS_EXAMPLE, "secrets.h ausente: compilado com secrets.example.h, envio ao Telegram vai falhar");

    wdt::begin();
    createTask(wdt::supervisorTask, "supervisor", TASK_SUP_STACK, TASK_SUP_PRIO, TASK_SUP_CORE);
    createTask(acquisitionTask, "aquisicao", TASK_ACQ_STACK, TASK_ACQ_PRIO, TASK_ACQ_CORE);
    createTask(detectionTask, "deteccao", TASK_DET_STACK, TASK_DET_PRIO, TASK_DET_CORE);
    createTask(uiTask, "alerta_ui", TASK_UI_STACK, TASK_UI_PRIO, TASK_UI_CORE);
    createTask(notifier::commTask, "comunicacao", TASK_COMM_STACK, TASK_COMM_PRIO, TASK_COMM_CORE);
    createTask(batteryTask, "bateria", TASK_BATT_STACK, TASK_BATT_PRIO, TASK_BATT_CORE);
    appUi(UiCmd::BOOT_OK);
    if (g_app.debugStream) Serial.println("timestamp_ms,ax,ay,az,gx,gy,gz,svm,estado");
    LOGI("Setup concluido em %lu ms", (unsigned long)millis());
}

void loop() {
    vTaskDelete(nullptr);  // todo o trabalho está nas tarefas
}
