/**
 * @file imu.h
 * @brief Driver mínimo do MPU6050 via I2C (Wire): inicialização, leitura em
 *        rajada, conversão para g e °/s e offsets de calibração (RF01).
 */
#pragma once
#include <stdint.h>

#include "types.h"

struct ImuOffsets {
    float ax, ay, az;  ///< g
    float gx, gy, gz;  ///< °/s
};

class Imu {
public:
    /// Inicializa barramento e sensor. Retorna false se o sensor não responder.
    bool begin();
    /// Lê uma amostra convertida e corrigida. Retorna false em erro de I2C.
    bool read(fd::ImuSample& s, uint32_t t_ms);
    /// Leitura convertida SEM offsets (usada na calibração).
    bool readUncorrected(float acc[3], float gyr[3]);
    /// Offset do giroscópio com o dispositivo parado (bloqueia ~1 s; usar só no boot).
    bool calibrateGyro(int samples, float max_std_dps);
    void setOffsets(const ImuOffsets& o) { off_ = o; }
    const ImuOffsets& offsets() const { return off_; }
    uint8_t whoAmI() const { return who_; }

private:
    bool writeReg(uint8_t reg, uint8_t val);
    bool readRegs(uint8_t reg, uint8_t* buf, uint8_t len);
    ImuOffsets off_{0, 0, 0, 0, 0, 0};
    uint8_t who_ = 0;
};
