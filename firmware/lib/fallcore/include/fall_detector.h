/**
 * @file fall_detector.h
 * @brief Máquina de estados do algoritmo de detecção de quedas (RF02–RF08).
 *
 * Sem nenhuma dependência de hardware ou de FreeRTOS: recebe amostras com
 * carimbo de tempo e devolve eventos. É exatamente o mesmo código usado no
 * firmware, nos testes nativos (test/) e no simulador (tools/simulate.py).
 */
#pragma once
#include <stdint.h>

#include "filter.h"
#include "types.h"

namespace fd {

/// Parâmetros do algoritmo. defaults() lê os valores de config.h.
struct FallDetectorConfig {
    float impact_threshold_g;
    float freefall_threshold_g;
    uint32_t freefall_min_ms;
    uint32_t freefall_lookback_ms;
    bool require_freefall;
    uint32_t post_impact_settle_ms;
    uint32_t inactivity_window_ms;
    float inactivity_std_max_g;
    float inactivity_mean_tol_g;
    float orientation_change_min_deg;
    uint32_t cancel_window_ms;
    float complementary_alpha;
    uint32_t reference_tau_ms;

    static FallDetectorConfig defaults();
};

class FallDetector {
public:
    explicit FallDetector(const FallDetectorConfig& cfg = FallDetectorConfig::defaults());

    /// Processa uma amostra (chamada a cada período de aquisição).
    DetectorEvent update(const ImuSample& s);
    /// Avalia apenas temporizações (usado quando não chegam amostras, ex.: sensor falhou).
    DetectorEvent tick(uint32_t now_ms);
    /// Botão "Estou bem". Retorna true se havia alerta pendente e ele foi cancelado.
    bool cancel(uint32_t now_ms);
    /// Botão SOS. Retorna true se o estado passou a SOS.
    bool triggerSos(uint32_t now_ms);
    /// O evento (queda/SOS) já foi entregue à fila persistente: volta a monitorar.
    void notifySent();
    /// Reinicia o detector (mantém a configuração).
    void reset();

    FallState state() const { return state_; }
    float svm() const { return svm_; }
    float tiltDeg() const { return gravity_.tiltFromXDeg(); }
    /// Ângulo entre a gravidade atual e a de referência congelada no impacto.
    float orientationChangeDeg() const;
    /// Tempo restante da janela de cancelamento (0 fora de ALERTA_PENDENTE).
    uint32_t cancelRemainingMs(uint32_t now_ms) const;
    bool lastFallHadFreefall() const { return impact_had_freefall_; }
    float lastImpactPeakG() const { return impact_peak_g_; }
    /// Estatísticas da última janela de inatividade avaliada (para depuração/calibração).
    float lastInactivityStd() const { return last_std_; }
    float lastInactivityMean() const { return last_mean_; }
    float lastOrientationChange() const { return last_orient_; }
    const FallDetectorConfig& config() const { return cfg_; }

private:
    void enter(FallState s, uint32_t now_ms);
    DetectorEvent evaluateTimers(uint32_t now_ms);

    FallDetectorConfig cfg_;
    FallState state_ = FallState::MONITORANDO;
    uint32_t state_since_ms_ = 0;
    uint32_t last_t_ms_ = 0;
    bool have_last_t_ = false;

    ComplementaryGravity gravity_;
    Vec3 reference_{1.0f, 0.0f, 0.0f};
    bool reference_init_ = false;
    RunningStats window_stats_;
    float svm_ = 1.0f;

    // Queda livre
    uint32_t freefall_start_ms_ = 0;
    bool in_freefall_ = false;
    uint32_t last_freefall_ms_ = 0;
    bool had_freefall_ever_ = false;

    bool impact_had_freefall_ = false;
    float impact_peak_g_ = 0.0f;
    float last_std_ = 0.0f, last_mean_ = 0.0f, last_orient_ = 0.0f;
};

}  // namespace fd
