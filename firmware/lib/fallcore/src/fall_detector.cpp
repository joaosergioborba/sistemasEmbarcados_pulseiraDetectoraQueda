#include "fall_detector.h"

#include <math.h>

#include "config.h"

namespace fd {

FallDetectorConfig FallDetectorConfig::defaults() {
    FallDetectorConfig c;
    c.impact_threshold_g = IMPACT_THRESHOLD_G;
    c.freefall_threshold_g = FREEFALL_THRESHOLD_G;
    c.freefall_min_ms = FREEFALL_MIN_DURATION_MS;
    c.freefall_lookback_ms = FREEFALL_LOOKBACK_MS;
    c.require_freefall = REQUIRE_FREEFALL != 0;
    c.post_impact_settle_ms = POST_IMPACT_SETTLE_MS;
    c.inactivity_window_ms = INACTIVITY_WINDOW_MS;
    c.inactivity_std_max_g = INACTIVITY_SVM_STD_MAX_G;
    c.inactivity_mean_tol_g = INACTIVITY_SVM_MEAN_TOL_G;
    c.orientation_change_min_deg = ORIENTATION_CHANGE_MIN_DEG;
    c.cancel_window_ms = CANCEL_WINDOW_MS;
    c.complementary_alpha = COMPLEMENTARY_ALPHA;
    c.reference_tau_ms = REFERENCE_TAU_MS;
    return c;
}

FallDetector::FallDetector(const FallDetectorConfig& cfg) : cfg_(cfg), gravity_(cfg.complementary_alpha) {}

void FallDetector::reset() {
    *this = FallDetector(cfg_);
}

void FallDetector::enter(FallState s, uint32_t now_ms) {
    state_ = s;
    state_since_ms_ = now_ms;
}

float FallDetector::orientationChangeDeg() const { return angleBetweenDeg(reference_, gravity_.gravity()); }

uint32_t FallDetector::cancelRemainingMs(uint32_t now_ms) const {
    if (state_ != FallState::ALERTA_PENDENTE) return 0;
    const uint32_t elapsed = now_ms - state_since_ms_;
    return elapsed >= cfg_.cancel_window_ms ? 0 : cfg_.cancel_window_ms - elapsed;
}

DetectorEvent FallDetector::evaluateTimers(uint32_t now_ms) {
    if (state_ == FallState::ALERTA_PENDENTE && (now_ms - state_since_ms_) >= cfg_.cancel_window_ms) {
        enter(FallState::ENVIANDO, now_ms);
        return DetectorEvent::ALERT_TIMEOUT_SEND;
    }
    return DetectorEvent::NONE;
}

DetectorEvent FallDetector::tick(uint32_t now_ms) { return evaluateTimers(now_ms); }

DetectorEvent FallDetector::update(const ImuSample& s) {
    // Passo de tempo (limitado para tolerar amostras perdidas)
    float dt = 1.0f / IMU_SAMPLE_RATE_HZ;
    if (have_last_t_) {
        const uint32_t d = s.t_ms - last_t_ms_;
        dt = d > 100 ? 0.1f : static_cast<float>(d) / 1000.0f;
    }
    last_t_ms_ = s.t_ms;
    have_last_t_ = true;

    svm_ = computeSvm(s.ax, s.ay, s.az);
    gravity_.update(s.ax, s.ay, s.az, s.gx, s.gy, s.gz, dt);

    // Detecção de queda livre (opcional, registrada como informação)
    if (svm_ < cfg_.freefall_threshold_g) {
        if (!in_freefall_) {
            in_freefall_ = true;
            freefall_start_ms_ = s.t_ms;
        } else if (s.t_ms - freefall_start_ms_ >= cfg_.freefall_min_ms) {
            last_freefall_ms_ = s.t_ms;
            had_freefall_ever_ = true;
        }
    } else {
        in_freefall_ = false;
    }

    switch (state_) {
        case FallState::MONITORANDO: {
            // Referência de "postura normal" segue lentamente a gravidade estimada
            const Vec3& g = gravity_.gravity();
            if (!reference_init_) {
                reference_ = g;
                reference_init_ = true;
            } else {
                const float k = dt * 1000.0f / static_cast<float>(cfg_.reference_tau_ms);
                reference_.x += k * (g.x - reference_.x);
                reference_.y += k * (g.y - reference_.y);
                reference_.z += k * (g.z - reference_.z);
            }
            if (svm_ > cfg_.impact_threshold_g) {
                const bool ff = had_freefall_ever_ && (s.t_ms - last_freefall_ms_) <= cfg_.freefall_lookback_ms;
                if (cfg_.require_freefall && !ff) return DetectorEvent::NONE;
                impact_had_freefall_ = ff;
                impact_peak_g_ = svm_;
                enter(FallState::IMPACTO, s.t_ms);  // referência fica congelada a partir daqui
                return DetectorEvent::IMPACT_DETECTED;
            }
            return DetectorEvent::NONE;
        }
        case FallState::IMPACTO:
            if (svm_ > impact_peak_g_) impact_peak_g_ = svm_;
            if (s.t_ms - state_since_ms_ >= cfg_.post_impact_settle_ms) {
                window_stats_.reset();
                enter(FallState::VERIFICA_INATIVIDADE, s.t_ms);
            }
            return DetectorEvent::NONE;

        case FallState::VERIFICA_INATIVIDADE: {
            window_stats_.add(svm_);
            if (s.t_ms - state_since_ms_ < cfg_.inactivity_window_ms) return DetectorEvent::NONE;
            last_std_ = window_stats_.stddev();
            last_mean_ = window_stats_.mean();
            last_orient_ = orientationChangeDeg();
            const bool inactive = last_std_ <= cfg_.inactivity_std_max_g &&
                                  fabsf(last_mean_ - 1.0f) <= cfg_.inactivity_mean_tol_g;
            const bool oriented = last_orient_ >= cfg_.orientation_change_min_deg;
            if (inactive && oriented) {
                enter(FallState::ALERTA_PENDENTE, s.t_ms);
                return DetectorEvent::FALL_CONFIRMED;
            }
            // Falso alarme: retoma o monitoramento com nova referência
            reference_ = gravity_.gravity();
            enter(FallState::MONITORANDO, s.t_ms);
            return DetectorEvent::FALSE_ALARM_DISCARDED;
        }
        case FallState::ALERTA_PENDENTE:
            return evaluateTimers(s.t_ms);

        case FallState::ENVIANDO:
        case FallState::SOS:
            return DetectorEvent::NONE;
    }
    return DetectorEvent::NONE;
}

bool FallDetector::cancel(uint32_t now_ms) {
    if (state_ != FallState::ALERTA_PENDENTE) return false;
    reference_ = gravity_.gravity();
    enter(FallState::MONITORANDO, now_ms);
    return true;
}

bool FallDetector::triggerSos(uint32_t now_ms) {
    if (state_ == FallState::SOS) return false;  // já em andamento
    enter(FallState::SOS, now_ms);
    return true;
}

void FallDetector::notifySent() {
    if (state_ == FallState::ENVIANDO || state_ == FallState::SOS) {
        reference_ = gravity_.gravity();
        enter(FallState::MONITORANDO, last_t_ms_);
    }
}

}  // namespace fd
