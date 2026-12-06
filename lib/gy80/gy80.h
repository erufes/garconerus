/**
 * gy80.h
 * 
 * Interface de operação com o módulo IMU GY-80, que integra o acelerômetro ADXL345,
 * o giroscópio L3G4200D e um magnetômetro e barômetro não contemplados atualmente.
 * 
 * Autoria: Enrico Polez, Felipe Soares, Vitor Tomé
 */
#ifndef GY80_H_
#define GY80_H_

#include <stdint.h>
#include <stdbool.h>
#include "adxl345.h"
#include "l3g4200d.h"

/**
 * @brief Códigos de retorno do IMU GY-80.
 */
typedef enum {
    GY80_OK,                        // Operação feita com sucesso
    GY80_ERR_ACCEL_NOT_FOUND,       // Checagem da assinatura DEVID do ADXL345 falhou
    GY80_ERR_GYRO_NOT_FOUND,        // Checagem da assinatura WHO_AM_I do L3G4200D falhou
    GY80_ERR_ACCEL_FAIL,            // Erro na transação TWI com o acelerômetro
    GY80_ERR_GYRO_FAIL,             // Erro na transação TWI com o giroscópio
    GY80_ERR_INVALID_PARAM          // Parâmetro inválido passado
} gy80_status_t;

/**
 * @brief Estrutura contendo os dados do acelerômetro e giroscópio.
 */
typedef struct {
    adxl345_packet_t  accel;
    l3g4200d_packet_t gyro;
} gy80_packet_t;

/**
 * @brief Inicializa os componentes ADXL345 e L3G4200D.
 * 
 * Configura o acelerômetro para resolução completa com o range dado e ODR de 100 Hz.
 * Configura o giroscópio para modo de potência normal com BDU habilitado na escala dada e ODR de 100 Hz.
 * Reseta offsets internos do giroscópio para zero.
 * 
 * @param accelRange Alcance dinâmico para ADXL345 (ADXL345_RANGE_2G recomendado).
 * @param gyroScale  Escala de medição para L3G4200D (L3G4200D_SCALE_250DPS ou 500DPS recomendado).
 * @return Status da operação.
 */
gy80_status_t gy80_init(adxl345_range_t accelRange, l3g4200d_scale_t gyroScale);

/**
 * @brief Confirma a presença do acelerômetro e giroscópio no barramento.
 * 
 * @param accelOk Ponteiro para bool atualizado com status do acelerômetro (NULL para ignorar).
 * @param gyroOk  Ponteiro para bool atualizado com status do giroscópio (NULL para ignorar).
 * @return true se ambos os sensores foram confirmados, false caso contrário.
 */
bool gy80_ping(bool *accelOk, bool *gyroOk);

/**
 * @brief Coleta amostras e calcula offsets estacionários para o giroscópio.
 * 
 * Deve ser chamada em repouso.
 * 
 * @param sampleCount Número de amostras para coletar.
 * @return Status da operação.
 */
gy80_status_t gy80_calibrateGyro(uint16_t sampleCount);

/**
 * @brief Recupera os offsets estacionários ativos para o giroscópio.
 * 
 * @param x Ponteiro onde será copiado o valor do offset x.
 * @param y Ponteiro onde será copiado o valor do offset y.
 * @param z Ponteiro onde será copiado o valor do offset z.
 */
void gy80_getGyroBias(int16_t *x, int16_t *y, int16_t *z);

/**
 * @brief Lê os 6 dados combinados do acelerômetro e giroscópio em sequência.
 * 
 * Caso offsets tenham sido calculados, são subtraídos das leituras do giroscópio.
 * 
 * @param packet Ponteiro para estrutura onde os dados serão copiados.
 * @return Status da operação.
 */
gy80_status_t gy80_read(gy80_packet_t *packet);

#endif /* GY80_H_ */