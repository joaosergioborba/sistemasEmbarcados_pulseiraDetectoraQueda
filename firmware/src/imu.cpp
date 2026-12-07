#include "imu.h"

#include <Arduino.h>
#include <Wire.h>
#include <math.h>

#include "config.h"

// Registradores do MPU6050 (Register Map rev. 4.2)
namespace reg {
constexpr uint8_t SMPLRT_DIV = 0x19;
constexpr uint8_t CONFIG = 0x1A;
constexpr uint8_t GYRO_CONFIG = 0x1B;
constexpr uint8_t ACCEL_CONFIG = 0x1C;
constexpr uint8_t ACCEL_XOUT_H = 0x3B;
constexpr uint8_t PWR_MGMT_1 = 0x6B;
constexpr uint8_t WHO_AM_I = 0x75;
}  // namespace reg

namespace {
constexpr uint8_t PWR_CLK_PLL_GYROX = 0x01;  ///< Sai do sleep, clock do PLL do giroscópio X
constexpr uint8_t PWR_RESET = 0x80;
constexpr uint8_t GYRO_FS_500 = 0x08;        ///< FS_SEL=1
constexpr uint8_t ACCEL_FS_8G = 0x10;        ///< AFS_SEL=2
constexpr uint8_t BURST_LEN = 14;            ///< accel(6) + temp(2) + gyro(6)
constexpr uint32_t RESET_DELAY_MS = 100;
/// Valores de WHO_AM_I aceitos (MPU6050 original e clones comuns)
/// Palavra de 16 bits com sinal (big-endian) a partir de dois registradores
int16_t toInt16(uint8_t hi, uint8_t lo) { return static_cast<int16_t>((hi << 8) | lo); }
bool whoAmIAccepted(uint8_t w) { return w == 0x68 || w == 0x70 || w == 0x72 || w == 0x98; }
}  // namespace

bool Imu::writeReg(uint8_t r, uint8_t v) {
    Wire.beginTransmission(MPU6050_I2C_ADDR);
    Wire.write(r);
    Wire.write(v);
    return Wire.endTransmission() == 0;
}

bool Imu::readRegs(uint8_t r, uint8_t* buf, uint8_t len) {
    Wire.beginTransmission(MPU6050_I2C_ADDR);
    Wire.write(r);
    if (Wire.endTransmission(false) != 0) return false;
    if (Wire.requestFrom(static_cast<uint8_t>(MPU6050_I2C_ADDR), len) != len) return false;
    for (uint8_t i = 0; i < len; ++i) buf[i] = Wire.read();
    return true;
}

bool Imu::begin() {
    Wire.end();  // permite reinicializar o barramento após falha
    if (!Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL, I2C_CLOCK_HZ)) return false;
    Wire.setTimeOut(I2C_TIMEOUT_MS);
    if (!readRegs(reg::WHO_AM_I, &who_, 1) || !whoAmIAccepted(who_)) return false;
    if (!writeReg(reg::PWR_MGMT_1, PWR_RESET)) return false;
    delay(RESET_DELAY_MS);
    const uint8_t smplrt_div = static_cast<uint8_t>(1000 / IMU_SAMPLE_RATE_HZ - 1);  // 1 kHz/(1+div) com DLPF
    return writeReg(reg::PWR_MGMT_1, PWR_CLK_PLL_GYROX) && writeReg(reg::CONFIG, IMU_DLPF_CFG) &&
           writeReg(reg::SMPLRT_DIV, smplrt_div) && writeReg(reg::GYRO_CONFIG, GYRO_FS_500) &&
           writeReg(reg::ACCEL_CONFIG, ACCEL_FS_8G);
}

bool Imu::readUncorrected(float acc[3], float gyr[3]) {
    uint8_t b[BURST_LEN];
    if (!readRegs(reg::ACCEL_XOUT_H, b, BURST_LEN)) return false;
    for (int k = 0; k < 3; ++k) {
        acc[k] = toInt16(b[2 * k], b[2 * k + 1]) / IMU_ACCEL_LSB_PER_G;
        gyr[k] = toInt16(b[8 + 2 * k], b[9 + 2 * k]) / IMU_GYRO_LSB_PER_DPS;
    }
    // Detecta barramento "preso" devolvendo tudo zero ou tudo 0xFF
    bool all_same = true;
    for (int i = 1; i < BURST_LEN; ++i) all_same &= (b[i] == b[0]);
    return !(all_same && (b[0] == 0x00 || b[0] == 0xFF));
}

bool Imu::read(fd::ImuSample& s, uint32_t t_ms) {
    float a[3], g[3];
    if (!readUncorrected(a, g)) return false;
    s.t_ms = t_ms;
    s.ax = a[0] - off_.ax;
    s.ay = a[1] - off_.ay;
    s.az = a[2] - off_.az;
    s.gx = g[0] - off_.gx;
    s.gy = g[1] - off_.gy;
    s.gz = g[2] - off_.gz;
    return true;
}

bool Imu::calibrateGyro(int samples, float max_std_dps) {
    double sum[3] = {0, 0, 0}, sq[3] = {0, 0, 0};
    int ok = 0;
    for (int i = 0; i < samples; ++i) {
        float a[3], g[3];
        if (readUncorrected(a, g)) {
            for (int k = 0; k < 3; ++k) {
                sum[k] += g[k];
                sq[k] += g[k] * g[k];
            }
            ok++;
        }
        delay(IMU_SAMPLE_PERIOD_MS);
    }
    if (ok < samples / 2) return false;
    float mean[3];
    for (int k = 0; k < 3; ++k) {
        mean[k] = sum[k] / ok;
        const float var = sq[k] / ok - mean[k] * mean[k];
        if (sqrtf(var > 0 ? var : 0) > max_std_dps) return false;  // estava em movimento
    }
    off_.gx = mean[0];
    off_.gy = mean[1];
    off_.gz = mean[2];
    return true;
}
