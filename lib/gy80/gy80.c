/**
 * gy80.c
 */
#include "gy80.h"
#include <util/delay.h>

static struct{
    int16_t x;
    int16_t y;
    int16_t z;
}gyroBias;

gy80_status_t gy80_init(adxl345_range_t accelRange, l3g4200d_scale_t gyroScale){
    gyroBias.x = 0;
    gyroBias.y = 0;
    gyroBias.z = 0;

    adxl345_status_t a_status = adxl345_init(accelRange, ADXL345_RATE_100HZ);
    if(a_status != ADXL345_OK){
        return (a_status == ADXL345_ERR_DEV_NOT_FOUND) ?
                GY80_ERR_ACCEL_NOT_FOUND : GY80_ERR_ACCEL_FAIL;
    }

    l3g4200d_status_t g_status = l3g4200d_init(gyroScale, L3G4200D_RATE_100HZ);
    if(g_status != L3G4200D_OK){
        return (g_status == L3G4200D_ERR_DEV_NOT_FOUND) ?
                GY80_ERR_GYRO_NOT_FOUND : GY80_ERR_GYRO_FAIL;
    }

    return GY80_OK;
}

bool gy80_ping(bool *accelOk, bool *gyroOk){
    bool a_status = adxl345_ping();
    bool g_status = l3g4200d_ping();

    if(accelOk) *accelOk = a_status;
    if(gyroOk) *gyroOk = g_status;

    return (a_status && g_status);
}

gy80_status_t gy80_calibrateGyro(uint16_t sampleCount){
    if(sampleCount <= 0) return GY80_ERR_INVALID_PARAM;

    int32_t sumX = 0;
    int32_t sumY = 0;
    int32_t sumZ = 0;

    l3g4200d_packet_t rawGyro;
    l3g4200d_status_t status;

    // Coleta sampleCount leituras estacionárias
    for (uint16_t i = 0; i < sampleCount; i++) {
        status = l3g4200d_readRaw(&rawGyro);
        if (status != L3G4200D_OK) {
            return GY80_ERR_GYRO_FAIL;
        }

        sumX += rawGyro.x;
        sumY += rawGyro.y;
        sumZ += rawGyro.z;

        // ODR de 100Hz
        _delay_ms(10);
    }

    // Calcula média
    gyroBias.x = (int16_t)(sumX / sampleCount);
    gyroBias.y = (int16_t)(sumY / sampleCount);
    gyroBias.z = (int16_t)(sumZ / sampleCount);

    return GY80_OK;
}

void gy80_getGyroBias(int16_t *x, int16_t *y, int16_t *z){
    if(!x || !y || !z) return;
    *x = gyroBias.x;
    *y = gyroBias.y;
    *z = gyroBias.z;
}

gy80_status_t gy80_read(gy80_packet_t *packet){
    if (!packet) {
        return GY80_ERR_INVALID_PARAM;
    }

    adxl345_status_t a_status = adxl345_readRaw(&packet->accel);
    if (a_status != ADXL345_OK) {
        return GY80_ERR_ACCEL_FAIL;
    }

    l3g4200d_packet_t rawGyro;
    l3g4200d_status_t g_status = l3g4200d_readRaw(&rawGyro);
    if (g_status != L3G4200D_OK) {
        return GY80_ERR_GYRO_FAIL;
    }

    packet->gyro.x = rawGyro.x - gyroBias.x;
    packet->gyro.y = rawGyro.y - gyroBias.y;
    packet->gyro.z = rawGyro.z - gyroBias.z;

    return GY80_OK;
}
