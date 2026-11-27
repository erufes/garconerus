/**
 * twi.h
 * 
 * Driver do módulo Two Wire Interface para o ATmega328P.
 * Ver capítulo 21 do datasheet.
 * 
 * Autoria: Enrico Polez, Felipe Soares, Vitor Tomé
 */
#ifndef TWI_H_
#define TWI_H_

#ifndef TWI_TIMEOUT_TICKS
#define TWI_TIMEOUT_TICKS 10000UL
#endif

#define TWI_DEFAULT_SCL 100000UL

/**
 * @brief Tipo de status retornado ao tentar uma comunicação por TWI.
 */
typedef enum {
    TWI_OK,             // Operação concluída com sucesso
    TWI_ERR_UNKNOWN,    // Erro desconhecido
    TWI_ERR_TIMEOUT,    // Barramento ficou preso 
    TWI_ERR_ADDR_NACK,  // Endereço Slave não respondeu
    TWI_ERR_DATA_NACK,  // Dado foi rejeitado
    TWI_ERR_ARB_LOST,   // uC perdeu controle do barramento
    TWI_ERR_BUS         // Transmissão foi interrompida
}twi_status_t;

/**
 * @brief Inicialização do periférico TWI (Two Wire Interface).
 * 
 * @param f_scl Frequência do clock serial desejada.
 */
void twi_init(uint32_t f_scl);

/**
 * @brief Rotina de recuperação do barramento serial. Temporariamente desabilita o periférico TWI.
 */
void twi_recoverBus(void);

/**
 * @brief Desabilita o periférico twi e libera os pinos de SDA e SCL.
 */
void twi_disable(void);

/**
 * @brief Escreve um valor em um registrador de um dispositivo.
 * 
 * Ciclo de escrita: START - SLA + WRITE - REG_ADDR - VAL - STOP.
 * 
 * @param reg_addr Endereço do registrador.
 * @param dev_addr Endereço do dispositivo.
 * @param val Valor que preencherá o registrador.
 * 
 * @return Status da transmissão.
 */
twi_status_t twi_writeReg(uint8_t reg_addr, uint8_t dev_addr, uint8_t val);

/**
 * @brief Lê o valor de um registrador de um dispositivo.
 * 
 * Ciclo de escrita: START - SLA + READ - REG_ADDR - REP_START - SLA + READ - READ (nack) - STOP
 * 
 * @param reg_addr Endereço do registrador.
 * @param dev_addr Endereço do dispositivo.
 * @param val Endereço do resultado.
 * 
 * @return Status da transmissão.
 */
twi_status_t twi_readReg(uint8_t reg_addr, uint8_t dev_addr, uint8_t *val);

/**
 * @brief Lê vários valores em sequência de um registrador de um dispositivo.
 * 
 * @param reg_addr Endereço do registrador.
 * @param dev_addr Endereço do dispositivo.
 * @param buf Endereço do buffer do resultado.
 * @param len Tamanho do buffer (número de bytes a ler).
 * 
 * @return Status da transmissão.
 */
twi_status_t twi_readBurst(uint8_t reg_addr, uint8_t dev_addr, uint8_t *buf, uint8_t len);

/**
 * @brief Verifica a existência de um dispositivo no barramento.
 * 
 * @param dev_addr Endereço do dispositivo sendo buscado.
 * 
 * @return TWI_OK se houve resposta ACK, TWI_ERR_ADDR_NACK caso contrário.
 */
twi_status_t twi_probe(uint8_t dev_addr);


#endif /* TWI_H_*/