/**
 * @file signal_gen.h
 * @brief Gerador determinístico de sinais sintéticos de IMU para os testes unitários.
 *
 * Modelo: o dispositivo gira em torno do eixo Y do sensor; o ângulo θ(t) define
 * a direção da gravidade no referencial do sensor, g = (cos θ, 0, sin θ). A
 * aceleração medida é m(t)·g + ruído, onde m(t) é a "magnitude" (1 g em repouso,
 * < 0,6 g em queda livre, pico no impacto). O giroscópio recebe ωy = dθ/dt,
 * coerente com o modelo do filtro complementar (dg/dt = -ω × g).
 *
 * ATENÇÃO: sinais sintéticos verificam a LÓGICA, não substituem testes físicos.
 */
#pragma once
#include <math.h>
#include <stdint.h>

#include <functional>
#include <vector>

#include "fall_detector.h"

namespace sig {

constexpr uint32_t DT_MS = 10;  // 100 Hz
constexpr float PI_F = 3.14159265f;

/// Ruído pseudoaleatório determinístico (LCG), uniforme em [-amp, amp].
struct Noise {
    uint32_t state;
    explicit Noise(uint32_t seed) : state(seed) {}
    float next(float amp) {
        state = state * 1664525u + 1013904223u;
        return amp * ((state >> 8) / 8388608.0f - 1.0f);
    }
};

/// Uma fase do movimento: duração, ângulo final (graus) e magnitude (g) em função do tempo relativo.
struct Phase {
    uint32_t duration_ms;
    float end_angle_deg;
    std::function<float(uint32_t)> magnitude;  // t relativo à fase -> g
};

inline std::function<float(uint32_t)> constMag(float g) {
    return [g](uint32_t) { return g; };
}

/// Gera as amostras de uma sequência de fases a partir de t0.
inline std::vector<fd::ImuSample> generate(const std::vector<Phase>& phases, uint32_t seed = 1,
                                           float acc_noise = 0.02f, float gyr_noise = 0.5f,
                                           float start_angle_deg = 0.0f, uint32_t t0 = 0) {
    std::vector<fd::ImuSample> out;
    Noise n(seed);
    float angle = start_angle_deg;
    uint32_t t = t0;
    for (const Phase& p : phases) {
        const uint32_t steps = p.duration_ms / DT_MS;
        const float start = angle;
        for (uint32_t i = 0; i < steps; ++i) {
            const float frac = static_cast<float>(i + 1) / steps;
            const float new_angle = start + (p.end_angle_deg - start) * frac;
            const float omega = (new_angle - angle) / (DT_MS / 1000.0f);  // °/s
            angle = new_angle;
            const float rad = angle * PI_F / 180.0f;
            const float m = p.magnitude(i * DT_MS);
            fd::ImuSample s;
            s.t_ms = t;
            s.ax = m * cosf(rad) + n.next(acc_noise);
            s.ay = n.next(acc_noise);
            s.az = m * sinf(rad) + n.next(acc_noise);
            s.gx = n.next(gyr_noise);
            s.gy = omega + n.next(gyr_noise);
            s.gz = n.next(gyr_noise);
            out.push_back(s);
            t += DT_MS;
        }
    }
    return out;
}

// ------------------------------------------------------------------ Cenários
/// Em pé, parado.
inline Phase still(uint32_t ms, float angle) { return {ms, angle, constMag(1.0f)}; }

/// Queda: queda livre girando, impacto com pico `peak_g`, depois deitado imóvel.
inline std::vector<Phase> fall(float peak_g = 3.5f, float final_angle = 90.0f, uint32_t lie_ms = 6000) {
    return {
        still(2000, 0.0f),
        {400, final_angle * 0.8f, constMag(0.3f)},                                   // queda livre girando
        {60, final_angle, [peak_g](uint32_t t) { return t < 30 ? peak_g : 1.6f; }},  // impacto
        {300, final_angle, [](uint32_t t) { return 1.0f + 0.3f * cosf(t * 0.05f); }},  // rebote
        still(lie_ms, final_angle),
    };
}

/// Sentar bruscamente: impacto moderado (acima do limiar), pouca rotação na cintura.
inline std::vector<Phase> sitDown(float peak_g = 2.8f) {
    return {
        still(2000, 0.0f),
        {500, 15.0f, [](uint32_t t) { return 1.0f - 0.4f * sinf(t * PI_F / 500.0f); }},
        {50, 20.0f, constMag(peak_g)},
        still(6000, 20.0f),
    };
}

/// Deitar na cama devagar: grande rotação, sem impacto.
inline std::vector<Phase> lieDownSlowly() {
    return {
        still(2000, 0.0f),
        {3000, 90.0f, [](uint32_t t) { return 1.0f + 0.15f * sinf(t * 0.004f); }},
        still(6000, 90.0f),
    };
}

/// Caminhada: oscilação de 2 Hz ±0,4 g por `ms`.
inline std::vector<Phase> walk(uint32_t ms = 10000) {
    return {
        still(1000, 0.0f),
        {ms, 0.0f, [](uint32_t t) { return 1.0f + 0.4f * sinf(2.0f * PI_F * 2.0f * t / 1000.0f); }},
        still(2000, 0.0f),
    };
}

/// Pulo: impacto forte na aterrissagem, mas continua em pé e se movimentando.
inline std::vector<Phase> jump() {
    return {
        still(2000, 0.0f),
        {300, 0.0f, constMag(0.2f)},
        {50, 0.0f, constMag(3.2f)},
        {3000, 0.0f, [](uint32_t t) { return 1.0f + 0.35f * sinf(t * 0.02f); }},
        still(3000, 0.0f),
    };
}

/// Queda seguida de levantar logo (movimento na janela de inatividade).
inline std::vector<Phase> fallAndGetUp() {
    std::vector<Phase> p = fall(3.5f, 90.0f, 500);
    p.push_back({3000, 0.0f, [](uint32_t t) { return 1.0f + 0.5f * sinf(t * 0.03f); }});
    p.push_back(still(3000, 0.0f));
    return p;
}

/// Executa o detector sobre as amostras; devolve o instante (ms) de cada evento de interesse.
struct RunResult {
    int impacts = 0, confirmed = 0, discarded = 0, timeouts = 0;
    uint32_t confirm_t = 0, timeout_t = 0, last_t = 0;
};

inline RunResult run(fd::FallDetector& det, const std::vector<fd::ImuSample>& samples) {
    RunResult r;
    for (const auto& s : samples) {
        r.last_t = s.t_ms;
        switch (det.update(s)) {
            case fd::DetectorEvent::IMPACT_DETECTED: r.impacts++; break;
            case fd::DetectorEvent::FALL_CONFIRMED:
                r.confirmed++;
                r.confirm_t = s.t_ms;
                break;
            case fd::DetectorEvent::FALSE_ALARM_DISCARDED: r.discarded++; break;
            case fd::DetectorEvent::ALERT_TIMEOUT_SEND:
                r.timeouts++;
                r.timeout_t = s.t_ms;
                break;
            default: break;
        }
    }
    return r;
}

}  // namespace sig
