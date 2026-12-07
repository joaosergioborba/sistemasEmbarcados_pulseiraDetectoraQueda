/**
 * @file battery_logic.h
 * @brief Conversão ADC → tensão → porcentagem e detecção de bateria fraca com histerese (RF09).
 */
#pragma once
#include <stdint.h>

namespace fd {

/// Tensão da bateria (mV) a partir da tensão medida no ADC (mV) e da razão do divisor.
int batteryMvFromAdcMv(int adc_mv, float divider_ratio);
/// Porcentagem aproximada (0–100) pela curva de descarga típica de LiPo em carga leve.
int batteryPercentFromMv(int mv);

enum class BatteryTransition : uint8_t { NONE = 0, BECAME_LOW, RECOVERED };

class BatteryMonitor {
public:
    BatteryMonitor(int low_mv, int clear_mv, int confirm_reads);
    BatteryTransition update(int mv);
    bool isLow() const { return low_; }
    int lastMv() const { return last_mv_; }
    int percent() const { return batteryPercentFromMv(last_mv_); }

private:
    int low_mv_, clear_mv_, confirm_;
    int below_count_ = 0;
    bool low_ = false;
    int last_mv_ = 0;
};

}  // namespace fd
