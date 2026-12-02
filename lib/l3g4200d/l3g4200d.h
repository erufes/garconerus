/**
 * l3g4200d.h
 * 
 * Driver do giroscópio L3G4200D para o ATmega328P.
 * Autoria: Enrico Polez, Felipe Soares, Vitor Tomé
 */
#ifndef L3G4200D_H_
#define L3G4200D_H_

#include <stdint.h>
#include <stdbool.h>

/**
 * @brief Códigos de retorno da operação do L3G4200D.
 */
typedef enum{
    L3G4200D_OK,                 // Operação feita com sucesso
    L3G4200D_ERR_DEV_NOT_FOUND,  // ADDR_NACK / WHO_AM_I não possui valor esperado
    L3G4200D_ERR_BUS,            // Erro de barramento retornado pela transmissão TWI
    L3G4200D_ERR_INVALID_PARAM   // Parâmetro inválido passado pra função
}l3g4200d_status_t;

/**
 * @brief Configuração da escala das medições (quanto maior, menos precisão por bit).
 */
typedef enum {
    L3G4200D_SCALE_250DPS  = 0x00, // +/- 250 graus por segundo (8.75 mdps/LSB)
    L3G4200D_SCALE_500DPS  = 0x01, // +/- 500 graus por segundo (17.50 mdps/LSB)
    L3G4200D_SCALE_2000DPS = 0x20  // +/- 2000 graus por segundo (70.00 mdps/LSB)
} l3g4200d_scale_t;

/**
 * @brief Configuração de ODR (Output Data Rate).
 */
typedef enum {
    L3G4200D_RATE_100HZ = 0x00,    // 100 Hz Output Data Rate (Recommended for 10ms loop)
    L3G4200D_RATE_200HZ = 0x40,    // 200 Hz Output Data Rate
    L3G4200D_RATE_400HZ = 0x80,    // 400 Hz Output Data Rate
    L3G4200D_RATE_800HZ = 0xC0     // 800 Hz Output Data Rate
} l3g4200d_rate_t;

/**
 * @brief Fatores de sensitividade da escala (graus por segundo por bit menos significativo (dps/LSB)).
 * Segundo Tabela 4 do datasheet, são estes:
 *   - 250 dps:  8.75  mdps/LSB = 0.00875 dps/LSB
 *   - 500 dps:  17.50 mdps/LSB = 0.01750 dps/LSB
 *   - 2000 dps: 70.00 mdps/LSB = 0.07000 dps/LSB
 */
#define L3G4200D_SENSITIVITY_250DPS  0.00875f
#define L3G4200D_SENSITIVITY_500DPS  0.01750f
#define L3G4200D_SENSITIVITY_2000DPS 0.07000f

/**
 * @brief Valores retornados pelo giroscópio L3G4200D.
 */
typedef struct {
    int16_t x;
    int16_t y;
    int16_t z;
} l3g4200d_packet_t;

/**
 * @brief Função inline auxiliar para converter a contagem crua do giroscópio para velocidade angular em graus por segundo (dps).
 * 
 * @param raw_count Valor lido pelo giroscópio.
 * @param sensitivity Fator de sensibilidade correspondente à configuração ativa.
 * 
 * @return Velocidade angular aferida pelo giroscópio.
 */
static inline float l3g4200d_raw_to_dps(int16_t raw_count, float sensitivity) {
    return (float)raw_count * sensitivity;
}

/**
 * @brief Inicialização do giroscópio L3G4200D.
 * 
 * Além da inicialização e configuração básica, habilita o Block Data Update (BDU), garantindo que os valores
 * não serão lidos enquanto são atualizados.
 * 
 * @param scale Escala de medição.
 * @param rate Taxa de atualização da saída.
 * 
 * @return Status da operação.
 */
l3g4200d_status_t l3g4200d_init(l3g4200d_scale_t scale, l3g4200d_rate_t rate);

/**
 * @brief Verifica presença do giroscópio no barramento I2C.
 * 
 * Se o registrador WHO_AM_I não conter o valor padrão L3G4200D_WHOAMI_EXPECTED, retornamos falha.
 * 
 * @return true se foi encontrado, false caso contrário.
 */
bool l3g4200d_ping(void);

/**
 * @brief Lê os valores dos contadores dos 3 eixos do giroscópio.
 * 
 * @param packet Endereço da estrutura onde os valores serão armazenados.
 * 
 * @return Status da leitura.
 */
l3g4200d_status_t l3g4200d_read_raw(l3g4200d_packet_t *packet);


#endif /* L3G4200D_H_ */