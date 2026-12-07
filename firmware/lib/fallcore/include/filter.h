/**
 * @file filter.h
 * @brief Filtros: média móvel, estatística incremental e filtro complementar
 *        do vetor gravidade (inclinação) — RF02.
 */
#pragma once
#include <stdint.h>

namespace fd {

/// Vetor 3D simples.
struct Vec3 {
    float x, y, z;
};

float vecNorm(const Vec3& v);
/// Ângulo entre dois vetores em graus (0–180). Retorna 0 se algum for nulo.
float angleBetweenDeg(const Vec3& a, const Vec3& b);
/// Magnitude do vetor aceleração (Signal Vector Magnitude).
float computeSvm(float ax, float ay, float az);

/// Média móvel de janela fixa (até MAX amostras).
class MovingAverage {
public:
    static constexpr int MAX = 32;
    explicit MovingAverage(int len);
    float push(float x);  ///< Insere e retorna a média atual
    float mean() const;
    int count() const { return count_; }
    void reset();

private:
    float buf_[MAX];
    int len_;
    int idx_ = 0;
    int count_ = 0;
    float sum_ = 0.0f;
};

/// Média e desvio padrão incrementais (algoritmo de Welford).
class RunningStats {
public:
    void add(float x);
    void reset();
    float mean() const { return mean_; }
    float variance() const;  ///< Variância populacional
    float stddev() const;
    uint32_t count() const { return n_; }

private:
    uint32_t n_ = 0;
    double mean_ = 0.0;
    double m2_ = 0.0;
};

/**
 * Filtro complementar do vetor gravidade no referencial do sensor.
 *
 * Predição pelo giroscópio: dg/dt = -ω × g (o vetor fixo no mundo gira ao
 * contrário do corpo). Correção pelo acelerômetro: g = α·g_pred + (1-α)·a.
 * O resultado independe da orientação de montagem, o que torna a medida de
 * "mudança de orientação" robusta (ângulo entre vetores gravidade).
 */
class ComplementaryGravity {
public:
    explicit ComplementaryGravity(float alpha);
    /// a em g, w em °/s, dt em segundos.
    void update(float ax, float ay, float az, float gx, float gy, float gz, float dt);
    void reset(const Vec3& g0);
    const Vec3& gravity() const { return g_; }
    bool initialized() const { return init_; }
    /// Inclinação do eixo X do sensor em relação à vertical (0° = em pé), em graus.
    float tiltFromXDeg() const;

private:
    float alpha_;
    Vec3 g_{1.0f, 0.0f, 0.0f};
    bool init_ = false;
};

}  // namespace fd
