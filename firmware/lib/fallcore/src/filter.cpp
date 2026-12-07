#include "filter.h"

#include <math.h>

namespace fd {

static constexpr float RAD_TO_DEG_F = 57.29577951f;
static constexpr float DEG_TO_RAD_F = 0.01745329252f;

float vecNorm(const Vec3& v) { return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z); }

float angleBetweenDeg(const Vec3& a, const Vec3& b) {
    const float na = vecNorm(a), nb = vecNorm(b);
    if (na < 1e-6f || nb < 1e-6f) return 0.0f;
    float c = (a.x * b.x + a.y * b.y + a.z * b.z) / (na * nb);
    if (c > 1.0f) c = 1.0f;
    if (c < -1.0f) c = -1.0f;
    return acosf(c) * RAD_TO_DEG_F;
}

float computeSvm(float ax, float ay, float az) { return sqrtf(ax * ax + ay * ay + az * az); }

// ---------------------------------------------------------------- MovingAverage
MovingAverage::MovingAverage(int len) : len_(len < 1 ? 1 : (len > MAX ? MAX : len)) { reset(); }

void MovingAverage::reset() {
    idx_ = 0;
    count_ = 0;
    sum_ = 0.0f;
    for (float& v : buf_) v = 0.0f;
}

float MovingAverage::push(float x) {
    if (count_ == len_) {
        sum_ -= buf_[idx_];
    } else {
        count_++;
    }
    buf_[idx_] = x;
    sum_ += x;
    idx_ = (idx_ + 1) % len_;
    return mean();
}

float MovingAverage::mean() const { return count_ ? sum_ / static_cast<float>(count_) : 0.0f; }

// ---------------------------------------------------------------- RunningStats
void RunningStats::reset() {
    n_ = 0;
    mean_ = 0.0;
    m2_ = 0.0;
}

void RunningStats::add(float x) {
    n_++;
    const double d = x - mean_;
    mean_ += d / n_;
    m2_ += d * (x - mean_);
}

float RunningStats::variance() const { return n_ ? static_cast<float>(m2_ / n_) : 0.0f; }
float RunningStats::stddev() const { return sqrtf(variance()); }

// ---------------------------------------------------------------- ComplementaryGravity
ComplementaryGravity::ComplementaryGravity(float alpha) : alpha_(alpha) {}

void ComplementaryGravity::reset(const Vec3& g0) {
    g_ = g0;
    init_ = true;
}

void ComplementaryGravity::update(float ax, float ay, float az, float gx, float gy, float gz, float dt) {
    if (!init_) {
        reset({ax, ay, az});
        return;
    }
    const float wx = gx * DEG_TO_RAD_F, wy = gy * DEG_TO_RAD_F, wz = gz * DEG_TO_RAD_F;
    // g_pred = g - dt * (w x g)
    const Vec3 cross{wy * g_.z - wz * g_.y, wz * g_.x - wx * g_.z, wx * g_.y - wy * g_.x};
    const Vec3 pred{g_.x - dt * cross.x, g_.y - dt * cross.y, g_.z - dt * cross.z};
    g_.x = alpha_ * pred.x + (1.0f - alpha_) * ax;
    g_.y = alpha_ * pred.y + (1.0f - alpha_) * ay;
    g_.z = alpha_ * pred.z + (1.0f - alpha_) * az;
}

float ComplementaryGravity::tiltFromXDeg() const { return angleBetweenDeg(g_, Vec3{1.0f, 0.0f, 0.0f}); }

}  // namespace fd
