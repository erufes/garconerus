/**
 * twi.c
 */
#include <avr/io.h>
#include <util/delay.h>
#include <util/twi.h>
#include "twi.h"

typedef enum{
    TWI_NACK = 0,
    TWI_ACK = 1
}twi_ack_t;

typedef enum{
    TWI_START_SEL,
    TWI_REPSTART_SEL
}twi_start_t;

/**
 * @brief Função auxiliar para retornar o código de start selecionado.
 * 
 * @param sel Seletor de START singular ou repetido.
 * 
 * @return TW_START se sel = TWI_START_SEL e TW_REP_START se sel = TWI_REPSTART_SEL.
 */
static inline uint8_t twi_startcode(twi_start_t sel){
    return (sel == TWI_START_SEL) ? (TW_START) : (TW_REP_START);
}

/**
 * @brief Gera a condição de START escolhida e espera ela ser transmitida.
 * 
 * Um REPEATED START permite que o mesmo dispositivo seja acessado várias vezes na mesma transmissão
 * sem o envio de um STOP.
 * 
 * @param sel Seleciona START único ou repetido.
 * 
 * @return Status da transmissão.
 */
static twi_status_t twi_start(twi_start_t sel);

/**
 * @brief Gera a condição de STOP.
 * 
 * Não é necessário avaliar o status da transmissão após a geração de um STOP.
 */
static void twi_stop(void);

/**
 * @brief Escreve um byte no barramento SDA.
 * 
 * @param byte Byte escrito.
 * 
 * @return Status da transmissão.
 */
static twi_status_t twi_write(uint8_t byte);

/**
 * @brief Recebe um byte do barramento SDA.
 * 
 * @param byte Byte recebido.
 * @param ack Bit de ack para encerrar ou continuar a transmissão.
 * 
 * @return Status da transmissão.
 */
static twi_status_t twi_read(uint8_t *byte, twi_ack_t ack);

void twi_init(uint32_t f_scl){
    // Limpa barramento antes de inicializar
    twi_recoverBus();

    // Seta prescaler do clock pra 1
    TWSR &= ~((1 << TWPS1) | (1 << TWPS0));

    // Verifica frequência aceitável
    if(f_scl != TWI_DEFAULT_SCL && f_scl > 0 && F_CPU > f_scl * 16UL){
        // SCL_freq = F_CPU / (16 + 2 * TWBR * Prescaler)
        uint32_t twbr_val = ((F_CPU / f_scl) - 16UL) / 2UL;

        // Cap de 255 para evitar overflow
        TWBR = (twbr_val > 255UL) ? 255 : (uint8_t) twbr_val;
    }
    else{
        // Frequência padrão: 100kHz c/ F_CPU = 16MHz
        TWBR = 72;
    }

    // Habilita pullups internos no SDA (PC4) e SDL (PC5)
    PORTC |= (1 << PORTC4) | (1 << PORTC5);

    // Habilita periférico
    TWCR = (1 << TWEN);
}

void twi_recoverBus(void){
    // Desabilita periférico
    TWCR = 0;

    // Configura SDA (PC4) e SCL (PC5) como input pullup
    DDRC  &= ~((1 << DDC4) | (1 << DDC5));
    PORTC |=  ((1 << PORTC4) | (1 << PORTC5));

    _delay_us(5);

    // Verifica se uma transmissão de outro dispositivo está segurando SDA em tensão baixa
    if (!(PINC & (1 << PINC4))) {
        // Força bits restantes da transmissão a serem enviados fazendo toggle do SCL 9 vezes
        for (uint8_t i = 0; i < 9; i++) {
            // SCL LOW (PORTC5 = 0, DDRC5 = 1)
            PORTC &= ~(1 << PORTC5);
            DDRC  |=  (1 << DDC5);
            _delay_us(5);

            // SCL HIGH (DDRC5 = 0, PORTC5 = 1)
            DDRC  &= ~(1 << DDC5);
            PORTC |=  (1 << PORTC5);
            _delay_us(5);

            // Se os bits já foram esvaziados, podemos encerrar aqui
            if (PINC & (1 << PINC4)) {
                break;
            }
        }
    }

    // Manualmente geramos uma condição STOP nos pinos (subida de SDA enquanto SCL está HIGH)
    // Primeiro, deixamos SDA e SCL em LOW
    PORTC &= ~(1 << PORTC5);
    DDRC  |=  (1 << DDC5);
    _delay_us(5);

    PORTC &= ~(1 << PORTC4);
    DDRC  |=  (1 << DDC4);
    _delay_us(5);

    // Então, SCL em HIGH
    DDRC  &= ~(1 << DDC5);
    PORTC |=  (1 << PORTC5);
    _delay_us(5);

    // E SDA em HIGH
    DDRC  &= ~(1 << DDC4);
    PORTC |=  (1 << PORTC4);
    _delay_us(5);

    // Restauramos os pinos como input pullup
    DDRC  &= ~((1 << DDC4) | (1 << DDC5));
    PORTC |=  ((1 << PORTC4) | (1 << PORTC5));

    // Reabilitamos o periférico
    TWCR = (1 << TWEN);
}

void twi_disable(void){ 
    // Desabilita periférico
    TWCR = 0; 
    // Garante que SDA e SCL estão configurados como inputs
    DDRC &= ~((1 << DDC4) | (1 << DDC5)); 
    // Desabilita pullups
    PORTC &= ~((1 << PORTC4) | (1 << PORTC5)); 
}

twi_status_t twi_writeReg(uint8_t reg_addr, uint8_t dev_addr, uint8_t val){
    twi_status_t status = twi_start(TWI_START_SEL);
    if(status != TWI_OK) return status;

    // Transmite endereço do dispositivo
    status = twi_write((dev_addr << 1) & 0b11111110); // Último bit = neg write
    if(status != TWI_OK){
        twi_stop();
        return status;
    }

    // Transmite endereço do registrador
    status = twi_write(reg_addr);
    if(status != TWI_OK){
        twi_stop();
        return status;
    }

    // Transmite dado
    status = twi_write(val);
    twi_stop();
    return status;
}

twi_status_t twi_readReg(uint8_t reg_addr, uint8_t dev_addr, uint8_t *val){
    if(!val) return TWI_ERR_UNKNOWN;

    twi_status_t status = twi_start(TWI_START_SEL);
    if(status != TWI_OK) return status;

    // Transmite endereço do dispositivo
    status = twi_write((dev_addr << 1) & 0b11111110); // Último bit = neg write
    if(status != TWI_OK){
        twi_stop();
        return status;
    }

    // Transmite endereço do registrador
    status = twi_write(reg_addr);
    if(status != TWI_OK){
        twi_stop();
        return status;
    }

    // Enviamos um START repetido para iniciar uma nova transmissão no sentido inverso
    status = twi_start(TWI_REPSTART_SEL);
    if(status != TWI_OK){
        twi_stop();
        return status;
    }

    // Transmite endereço do dispositivo
    status = twi_write((dev_addr << 1) | 1); // Último bit = read
    if(status != TWI_OK){
        twi_stop();
        return status;
    }

    // Lemos o byte
    status = twi_read(val, TWI_NACK); // NACK indica o fim da transmissão
    twi_stop();
    return status;
}

twi_status_t twi_readBurst(uint8_t reg_addr, uint8_t dev_addr, uint8_t *buf, uint8_t len){
    if(!buf || !len) return TWI_ERR_UNKNOWN;

    twi_status_t status = twi_start(TWI_START_SEL);
    if(status != TWI_OK){
        return status;
    }

    // Transmite endereço do dispositivo
    status = twi_write((dev_addr << 1) & 0b11111110); // Último bit = neg write
    if(status != TWI_OK){
        twi_stop();
        return status;
    }

    // Transmite endereço do registrador
    status = twi_write(reg_addr);
    if(status != TWI_OK){
        twi_stop();
        return status;
    }

    // Enviamos um START repetido para iniciar uma nova transmissão no sentido inverso
    status = twi_start(TWI_REPSTART_SEL);
    if(status != TWI_OK){
        twi_stop();
        return status;
    }

    // Transmite endereço do dispositivo
    status = twi_write((dev_addr << 1) | 1); // Último bit = read
    if(status != TWI_OK){
        twi_stop();
        return status;
    }

    for(uint8_t i = 0; i < len; i++){
        twi_ack_t ack = (i == (len - 1)) ? TWI_NACK : TWI_ACK;

        status = twi_read(&buf[i], ack);
        if(status != TWI_OK){
            twi_stop();
            return status;
        }
    }

    twi_stop();
    return status;
}

twi_status_t twi_probe(uint8_t dev_addr){
    twi_status_t status = twi_start(TWI_START_SEL); 
    if (status != TWI_OK) return status;

    // Transmite SLA+W
    status = twi_write((dev_addr << 1) & 0b11111110); // Último bit = neg write

    twi_stop(); 
    return status;
}

twi_status_t twi_start(twi_start_t sel){
    // Gera condição START (TWSTA), limpa TWINT (escrevendo 1; ver datasheet), mantém periférico habilitado
    TWCR = (1 << TWINT) | (1 << TWSTA) | (1 << TWEN);

    // Espera a transmissão ser completa e setar o bit TWINT
    uint16_t timeout = TWI_TIMEOUT_TICKS;
    while (!(TWCR & (1 << TWINT))) {
        if (--timeout == 0) {
            return TWI_ERR_TIMEOUT;
        }
    }

    // Extrai código de status (ver datasheet)
    uint8_t status = TWSR & 0b11111000;

    // Valores de erro são macros em <avr/twi.h>. 
    if (status == twi_startcode(sel)) {
        return TWI_OK;
    } 
    else if (status == TW_MR_ARB_LOST) {
        return TWI_ERR_ARB_LOST;
    } 
    else if (status == TW_BUS_ERROR) {
        // Ver seção 21.7.5 do datasheet.
        TWCR = (1 << TWINT) | (1 << TWSTO) | (1 << TWEN);
        return TWI_ERR_BUS;
    } 
    else {
        return TWI_ERR_UNKNOWN;
    }
}

void twi_stop(void){
    // Gera condição de STOP (TWSTO), limpa TWINT (escrevendo 1; ver datasheet), mantém periférico habilitado
    TWCR = (1 << TWINT) | (1 << TWSTO) | (1 << TWEN);

    // Breve delay para deixar SDA e SCL voltarem para HIGH
    _delay_us(5);
}

twi_status_t twi_write(uint8_t byte){
    // Carrega byte no registrador de dados
    TWDR = byte;

    // Iniciar escrita: limpa TWINT (escrevendo 1; ver datasheet), mantém periférico habilitado
    TWCR = (1 << TWINT) | (1 << TWEN);

    // Espera byte ser escrito
    uint16_t timeout = TWI_TIMEOUT_TICKS;
    while(!(TWCR & (1 << TWINT))){
        if(--timeout == 0){
            return TWI_ERR_TIMEOUT;
        }
    }

    // Extrai código de status (ver datasheet)
    uint8_t status = TWSR & 0b11111000;
    switch(status){
        case TW_MT_SLA_ACK:     // SLA+W reconhecido
        case TW_MT_DATA_ACK:    // Dado reconhecido
        case TW_MR_SLA_ACK:     // SLA+R reconhecido
            return TWI_OK;
        
        case TW_MT_SLA_NACK:    // SLA+W não reconhecido
        case TW_MR_SLA_NACK:    // SLA+R não reconhecido
            return TWI_ERR_ADDR_NACK;
        
        case TW_MT_DATA_NACK:   // Dado não reconhecido
            return TWI_ERR_DATA_NACK;
        
        case TW_MT_ARB_LOST:    // Controle do barramento perdido
            return TWI_ERR_ARB_LOST;
        
        case TW_BUS_ERROR:      // Erro de barramento
            // Ver seção 21.7.5 do datasheet.
            TWCR = (1 << TWINT) | (1 << TWSTO) | (1 << TWEN);
            return TWI_ERR_BUS;
        
        default:
            return TWI_ERR_UNKNOWN;
    }
}

twi_status_t twi_read(uint8_t *byte, twi_ack_t ack){
    if(!byte) return TWI_ERR_UNKNOWN;
    
    // Configura registrador de controle para receber byte
    if(ack == TWI_ACK){
        TWCR = (1 << TWINT) | (1 << TWEA) | (1 << TWEN);
    }
    else{
        TWCR = (1 << TWINT) | (1 << TWEN);
    }

    // Espera byte ser recebido
    uint16_t timeout = TWI_TIMEOUT_TICKS;
    while(!(TWCR & (1 << TWINT))){
        if(--timeout == 0){
            return TWI_ERR_TIMEOUT;
        }
    }

    // Extrai código de status (ver datasheet)
    uint8_t status = TWSR & 0b11111000;
    switch(status){
        // Dado recebido
        case TW_MR_DATA_ACK:
        case TW_MR_DATA_NACK:
            *byte = TWDR;
            return TWI_OK;

        case TW_MR_ARB_LOST: // Perda de controle do barramento
            return TWI_ERR_ARB_LOST;
        
        case TW_BUS_ERROR:
            // Ver seção 21.7.5 do datasheet.
            TWCR = (1 << TWINT) | (1 << TWSTO) | (1 << TWEN);
            return TWI_ERR_BUS;
        
        default:
            return TWI_ERR_UNKNOWN;
    }
}
