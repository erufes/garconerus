/**
 * adxl345.c
 */
#include "adxl345.h"
#include "twi.h"
#include <stdbool.h>

#define ADXL345_I2C_ADDR             0x53

#define ADXL345_REG_DEVID            0x00
#define ADXL345_REG_OFSX             0x1E
#define ADXL345_REG_OFSY             0x1F
#define ADXL345_REG_OFSZ             0x20
#define ADXL345_REG_BW_RATE          0x2C
#define ADXL345_REG_POWER_CTL        0x2D
#define ADXL345_REG_DATA_FORMAT      0x31
#define ADXL345_REG_DATAX0           0x32

#define ADXL345_DEVID_EXPECTED       0xE5
#define ADXL345_POWER_CTL_MEASURE    (1 << 3)
#define ADXL345_DATA_FORMAT_FULL_RES (1 << 3)
#define ADXL345_DATA_FORMAT_JUSTIFY  (0 << 2) // 0 = Alinhado à direita com extensão de sinal.

/**
 * @brief Função auxiliar para traduzir códigos do driver TWI para o driver ADXL345.
 * 
 * @param twi_status Código de status TWI.
 * 
 * @return Código de status ADXL345.
 */
static adxl345_status_t adxl345_mapTwiStatus(twi_status_t twi_status){
    switch(twi_status){
        case TWI_OK:
            return ADXL345_OK;
        case TWI_ERR_ADDR_NACK:
            return ADXL345_ERR_DEV_NOT_FOUND;
        default:
            return ADXL345_ERR_BUS;
    }
}

adxl345_status_t adxl345_init(adxl345_range_t range, adxl345_rate_t rate){
    twi_status_t twi_status;

    // Verifica presença do ADXL no barramento
    if(!adxl345_ping()) return ADXL345_ERR_DEV_NOT_FOUND;

    // Põe ADXL em modo Standby para configurar registradores
    twi_status = twi_writeReg(ADXL345_REG_POWER_CTL, ADXL345_I2C_ADDR, 0);
    if(twi_status != TWI_OK) return adxl345_mapTwiStatus(twi_status);

    // Configura registrador de frequência e modo de potência (esse fica em padrão)
    twi_status = twi_writeReg(ADXL345_REG_BW_RATE, ADXL345_I2C_ADDR, (uint8_t) rate);
    if(twi_status != TWI_OK) return adxl345_mapTwiStatus(twi_status);

    uint8_t format =    ADXL345_DATA_FORMAT_FULL_RES |
                        ADXL345_DATA_FORMAT_JUSTIFY  |
                        ((uint8_t) range & 0b11); // Primeiros 2 bits são o range.
    
    twi_status = twi_writeReg(ADXL345_REG_DATA_FORMAT, ADXL345_I2C_ADDR, format);
    if(twi_status != TWI_OK) return adxl345_mapTwiStatus(twi_status);

    // Põe ADXL em modo de medição após configuração
    twi_status = twi_writeReg (ADXL345_REG_POWER_CTL, ADXL345_I2C_ADDR, ADXL345_POWER_CTL_MEASURE);
    if(twi_status != TWI_OK) return adxl345_mapTwiStatus(twi_status);

    return ADXL345_OK;
}

bool adxl345_ping(void){
    uint8_t devid = 0;

    twi_status_t status = twi_readReg(ADXL345_REG_DEVID, ADXL345_I2C_ADDR, &devid);
    #include "usart.h"
    if(status != TWI_OK){
        printString("status n ok: "); printNum(status); printString("\n");
    }
    if(devid != ADXL345_DEVID_EXPECTED){
        printString("devid n ok: "); printNum(devid); printString("\n");
    }
    if(status != TWI_OK || devid != ADXL345_DEVID_EXPECTED) return false;

    return true;
}

adxl345_status_t adxl345_readRaw(adxl345_packet_t *packet){
    if(!packet) return ADXL345_ERR_INVALID_PARAM;

    twi_status_t twi_status;
    uint8_t buffer[6];

    twi_status = twi_readBurst(ADXL345_REG_DATAX0, ADXL345_I2C_ADDR, buffer, 6);
    if(twi_status != TWI_OK) return adxl345_mapTwiStatus(twi_status);

    packet->x = (int16_t)((uint16_t)(buffer[1] << 8) | buffer[0]);
    packet->y = (int16_t)((uint16_t)(buffer[3] << 8) | buffer[2]);
    packet->z = (int16_t)((uint16_t)(buffer[5] << 8) | buffer[4]);

    return ADXL345_OK;
}

adxl345_status_t adxl345_setOffsets(int8_t off_x, int8_t off_y, int8_t off_z){
    twi_status_t twi_status;

    twi_status = twi_writeReg(ADXL345_REG_OFSX, ADXL345_I2C_ADDR, off_x);
    if(twi_status != TWI_OK) return adxl345_mapTwiStatus(twi_status);

    twi_status = twi_writeReg(ADXL345_REG_OFSY, ADXL345_I2C_ADDR, off_y);
    if(twi_status != TWI_OK) return adxl345_mapTwiStatus(twi_status);

    twi_status = twi_writeReg(ADXL345_REG_OFSZ, ADXL345_I2C_ADDR, off_z);
    if(twi_status != TWI_OK) return adxl345_mapTwiStatus(twi_status);

    return ADXL345_OK;
}
