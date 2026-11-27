/**
 * adxl345.h
 * 
 * Driver do acelerômetro ADXL345 para o ATmega328P.
 * Autoria: Enrico Polez, Felipe Soares, Vitor Tomé
 */
#ifndef ADXL345_H_
#define ADXL345_H_

#include <stdint.h>
#include <stdbool.h>

#define ADXL345_FULL_RES_SCALE_G 0.0039f

/**
 * @brief Códigos de retorno da operação do ADXL345.
 */
typedef enum{
    ADXL345_OK,                 // Operação feita com sucesso
    ADXL345_ERR_DEV_NOT_FOUND,  // DEVID corrompido
    ADXL345_ERR_BUS,            // Erro de barramento retornado pela transmissão TWI
    ADXL345_ERR_INVALID_PARAM   // Parâmetro inválido passado pra função
}adxl345_status_t;

/**
 * @brief Configuração de amplitude das medições.
 */
typedef enum{
    ADXL345_RANGE_2G = 0x00,    // +/- 2g, 10 bits (padrão)
    ADXL345_RANGE_4G = 0x01,    // +/- 4g, 11 bits
    ADXL345_RANGE_8G = 0x02,    // +/- 8g, 12 bits
    ADXL345_RANGE_16G = 0x03    // +/- 16g, 13 bits
}adxl345_range_t;

/**
 * @brief Configuração de ODR (Output Data Rate).
 */
typedef enum{
    ADXL345_RATE_25HZ = 0x08,
    ADXL345_RATE_50HZ = 0x09,
    ADXL345_RATE_100HZ = 0x0A,
    ADXL345_RATE_200HZ = 0x0B,
    ADXL345_RATE_400HZ = 0x0C,
    ADXL345_RATE_800HZ = 0x0D
}adxl345_rate_t;

/**
 * @brief Bytes crus retornados pelo ADXL345.
 */
typedef struct{
    int16_t x;
    int16_t y;
    int16_t z;
}adxl345_packet_t;

/**
 * @brief Inicialização do acelerômetro ADXL345.
 * 
 * @param range Configuração do range de medição.
 * @param rate Configuração da frequência de saída de dados.
 * 
 * @return Status da operação.
 */
adxl345_status_t adxl345_init(adxl345_range_t range, adxl345_rate_t rate);

/**
 * @brief Verifica presença do acelerômetro no barramento I2C.
 * 
 * Se o registrador DEVID não conter o valor padrão ADXL345_DEVID_EXPECTED, retornamos falha.
 * 
 * @return ADXL345_OK se foi encontrado, ADXL345_ERR_DEV_NOT_FOUND caso contrário.
 */
adxl345_status_t adxl345_ping(void);

/**
 * @brief Lê valores dos registradores de saída do acelerômetro.
 * 
 * @param packet Endereço da estrutura onde os valores serão armazenados.
 * 
 * @return Status da operação.
 */
adxl345_status_t adxl345_readRaw(adxl345_packet_t *packet);

/**
 * @brief Estabelece valores de calibração somados às leituras do acelerômetro.
 * 
 * Uma chamada dessa função pode provocar erros nas próximas 1-2 leituras. Não chame durante medição ativa.
 * 
 * @param off_x Offset x.
 * @param off_y Offset y.
 * @param off_z Offset z.
 * 
 * @return Status da operação.
 */
adxl345_status_t adxl345_setOffsets(int8_t off_x, int8_t off_y, int8_t off_z);

/**
 * @brief Função utilitária para converter valores crus em valores normalizados para unidades de gravidade.
 * 
 * @param raw_val Valor cru da leitura.
 * 
 * @return Valor em unidades g.
 */
static inline float adxl345_raw_to_g(int16_t raw_val){
    return (float)raw_val * ADXL345_FULL_RES_SCALE_G;
}

#endif /* ADXL345_H_ */