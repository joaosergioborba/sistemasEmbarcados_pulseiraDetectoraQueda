#include "battery_logic.h"

namespace fd {

int batteryMvFromAdcMv(int adc_mv, float divider_ratio) {
    if (adc_mv < 0) adc_mv = 0;
    return static_cast<int>(adc_mv * divider_ratio + 0.5f);
}

namespace {
struct CurvePoint {
    int mv;
    int pct;
};
// Curva típica de LiPo 1S em descarga leve (~0,1 C). Valores aproximados.
constexpr CurvePoint CURVE[] = {
    {4200, 100}, {4150, 95}, {4110, 90}, {4020, 80}, {3950, 70}, {3870, 60}, {3830, 50},
    {3790, 40},  {3750, 30}, {3700, 20}, {3600, 10}, {3500, 5},  {3300, 0},
};
constexpr int CURVE_LEN = sizeof(CURVE) / sizeof(CURVE[0]);
}  // namespace

int batteryPercentFromMv(int mv) {
    if (mv >= CURVE[0].mv) return 100;
    if (mv <= CURVE[CURVE_LEN - 1].mv) return 0;
    for (int i = 1; i < CURVE_LEN; ++i) {
        if (mv >= CURVE[i].mv) {
            const CurvePoint& hi = CURVE[i - 1];
            const CurvePoint& lo = CURVE[i];
            return lo.pct + (mv - lo.mv) * (hi.pct - lo.pct) / (hi.mv - lo.mv);
        }
    }
    return 0;
}

BatteryMonitor::BatteryMonitor(int low_mv, int clear_mv, int confirm_reads)
    : low_mv_(low_mv), clear_mv_(clear_mv), confirm_(confirm_reads < 1 ? 1 : confirm_reads) {}

BatteryTransition BatteryMonitor::update(int mv) {
    last_mv_ = mv;
    if (!low_) {
        below_count_ = (mv < low_mv_) ? below_count_ + 1 : 0;
        if (below_count_ >= confirm_) {
            low_ = true;
            return BatteryTransition::BECAME_LOW;
        }
    } else if (mv >= clear_mv_) {
        low_ = false;
        below_count_ = 0;
        return BatteryTransition::RECOVERED;
    }
    return BatteryTransition::NONE;
}

}  // namespace fd
