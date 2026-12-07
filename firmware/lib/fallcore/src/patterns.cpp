#include "patterns.h"

namespace fd {

namespace {
/// true se t (cíclico em period) está em [on_start, on_start+on_len)
bool window(uint32_t t, uint32_t period, uint32_t on_start, uint32_t on_len) {
    const uint32_t ph = t % period;
    return ph >= on_start && ph < on_start + on_len;
}
}  // namespace

UiOutputs patternOutputs(UiPattern p, uint32_t t) {
    UiOutputs o{false, false, false, false};
    switch (p) {
        case UiPattern::IDLE:
            o.green = window(t, 5000, 0, 100);
            break;
        case UiPattern::BOOT_OK:
            o.green = true;
            o.buzzer = t < 150;
            break;
        case UiPattern::ALARM:
            o.red = window(t, 250, 0, 125);
            o.buzzer = window(t, 1000, 0, 500);
            o.vibration = window(t, 2000, 0, 1000);
            break;
        case UiPattern::SENDING:
            o.red = true;
            break;
        case UiPattern::SOS_ACK:
            o.red = true;
            o.buzzer = t < 900 && window(t, 300, 0, 150);
            o.vibration = t < 500;
            break;
        case UiPattern::SENT_OK:
            o.green = true;
            o.buzzer = t < 100 || (t >= 250 && t < 350);
            break;
        case UiPattern::CANCELLED:
            o.green = true;
            o.buzzer = t < 600;
            break;
        case UiPattern::SEND_PENDING:
            o.red = window(t, 3000, 0, 100) || window(t, 3000, 300, 100);
            break;
        case UiPattern::LOW_BATTERY:
            o.red = window(t, 2000, 0, 200);
            o.buzzer = window(t, 60000, 0, 100);
            break;
        case UiPattern::SENSOR_FAULT:
            o.red = window(t, 500, 0, 250);
            o.green = !o.red;
            break;
    }
    return o;
}

uint32_t patternDurationMs(UiPattern p) {
    switch (p) {
        case UiPattern::BOOT_OK: return 2000;
        case UiPattern::SOS_ACK: return 3000;
        case UiPattern::SENT_OK: return 2000;
        case UiPattern::CANCELLED: return 1500;
        default: return 0;
    }
}

UiPattern backgroundPattern(bool sensor_fault, bool send_pending, bool low_battery) {
    if (sensor_fault) return UiPattern::SENSOR_FAULT;
    if (send_pending) return UiPattern::SEND_PENDING;
    if (low_battery) return UiPattern::LOW_BATTERY;
    return UiPattern::IDLE;
}

const char* patternName(UiPattern p) {
    switch (p) {
        case UiPattern::IDLE: return "IDLE";
        case UiPattern::BOOT_OK: return "BOOT_OK";
        case UiPattern::ALARM: return "ALARM";
        case UiPattern::SENDING: return "SENDING";
        case UiPattern::SOS_ACK: return "SOS_ACK";
        case UiPattern::SENT_OK: return "SENT_OK";
        case UiPattern::CANCELLED: return "CANCELLED";
        case UiPattern::SEND_PENDING: return "SEND_PENDING";
        case UiPattern::LOW_BATTERY: return "LOW_BATTERY";
        case UiPattern::SENSOR_FAULT: return "SENSOR_FAULT";
    }
    return "?";
}

}  // namespace fd
