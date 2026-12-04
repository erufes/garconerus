/**
 * l3g4200d.c
 */
#include "l3g4200d.h"
#include "twi.h"

/**
 * @brief Endereço I2C do L3G4200D.
 */
#define L3G4200D_I2C_ADDR             0x69

/**
 * @brief Bitmask de auto-incremento de endereço.
 * 
 * Ver seção 5.1.1 do datasheet.
 * Para percorrer os registradores conforme transferimos vários bytes,
 * precisamos incrementar seus endereços a cada transferência. Isso é
 * feito automaticamente ao setar o bit 7 do byte SUB (sub-endereço).
 */
#define L3G4200D_AUTO_INCREMENT       (1 << 7)

#define L3G4200D_REG_WHO_AM_I        0x0F
#define L3G4200D_REG_CTRL_REG1       0x20
#define L3G4200D_REG_CTRL_REG2       0x21
#define L3G4200D_REG_CTRL_REG3       0x22
#define L3G4200D_REG_CTRL_REG4       0x23
#define L3G4200D_REG_CTRL_REG5       0x24
#define L3G4200D_REG_OUT_X_L         0x28

#define L3G4200D_WHO_AM_I_EXPECTED   0xD3  // Assinatura padrão

#define L3G4200D_CTRL1_PD            (1 << 3) // Power-down (0 = Desligado, 1 = Normal ou suspenso)
#define L3G4200D_CTRL1_ZEN           (1 << 2) // Enable Z
#define L3G4200D_CTRL1_YEN           (1 << 1) // Enable Y
#define L3G4200D_CTRL1_XEN           (1 << 0) // Enable X
#define L3G4200D_CTRL1_AXES_ENABLE   (L3G4200D_CTRL1_ZEN | L3G4200D_CTRL1_YEN | L3G4200D_CTRL1_XEN)

#define L3G4200D_CTRL4_BDU           (1 << 7) // Block Data Update (1 = Espera leitura do par de bytes)
#define L3G4200D_CTRL4_BLE           (0 << 6) // Big/Little Endian (0 = Little endian, menos significativo no menor offset)

/**
 * @brief Função auxiliar para traduzir códigos do driver TWI para o driver L3G4200D.
 * 
 * @param twi_status Código de status TWI.
 * 
 * @return Código de status L3G4200D.
 */
static l3g4200d_status_t l3gd4200d_mapTwiStatus(twi_status_t twi_status) {
    switch (twi_status) {
        case TWI_OK:
            return L3G4200D_OK;
        case TWI_ERR_ADDR_NACK:
            return L3G4200D_ERR_DEV_NOT_FOUND;
        default:
            return L3G4200D_ERR_BUS;
    }
}

l3g4200d_status_t l3g4200d_init(l3g4200d_scale_t scale, l3g4200d_rate_t rate){
    twi_status_t twi_status;

    // Verifica presença do giroscópio no barramento
    if (!l3g4200d_ping()) {
        return L3G4200D_ERR_DEV_NOT_FOUND;
    }

    // Config do registrador CTRL1; Seta ODR, modo de potência normal, habilita todos os 3 eixos
    uint8_t ctrl1_val = ((uint8_t)rate & 0b11000000) | L3G4200D_CTRL1_PD | L3G4200D_CTRL1_AXES_ENABLE;
    twi_status = twi_writeReg(L3G4200D_REG_CTRL_REG1, L3G4200D_I2C_ADDR, ctrl1_val);
    if (twi_status != TWI_OK) {
        return l3gd4200d_mapTwiStatus(twi_status);
    }

    // Config do registrador CTRL4; habilita Block Data Update e escala de medição
    uint8_t ctrl4_val = L3G4200D_CTRL4_BDU | L3G4200D_CTRL4_BLE | ((uint8_t)scale & 0x30);
    twi_status = twi_writeReg(L3G4200D_REG_CTRL_REG4, L3G4200D_I2C_ADDR, ctrl4_val);
    if (twi_status != TWI_OK) {
        return l3gd4200d_mapTwiStatus(twi_status);
    }

    return L3G4200D_OK;
}

bool l3g4200d_ping(void){
    uint8_t who_am_i_val = 0;

    // Lê registrador de identificação WHO_AM_I
    twi_status_t status = twi_readReg(L3G4200D_REG_WHO_AM_I, L3G4200D_I2C_ADDR, &who_am_i_val);
    if (status != TWI_OK) {
        return false;
    }

    // Confirma que a assinatura é a esperada
    return (who_am_i_val == L3G4200D_WHO_AM_I_EXPECTED);
}

l3g4200d_status_t l3g4200d_read_raw(l3g4200d_packet_t *packet){
    if (!packet) {
        return L3G4200D_ERR_INVALID_PARAM;
    }

    uint8_t buffer[6];

    // Leitura de 6 bytes sequenciais, iniciando de OUT_X_L e incrementando 1 em 1
    uint8_t start_reg = L3G4200D_REG_OUT_X_L | L3G4200D_AUTO_INCREMENT;
    twi_status_t twi_status = twi_readBurst(start_reg, L3G4200D_I2C_ADDR, buffer, 6);
    if (twi_status != TWI_OK) {
        return l3gd4200d_mapTwiStatus(twi_status);
    }

    // Reconstrução dos valores dos eixos a partir das leituras (little endian!)
    packet->x = (int16_t)(((uint16_t)buffer[1] << 8) | buffer[0]);
    packet->y = (int16_t)(((uint16_t)buffer[3] << 8) | buffer[2]);
    packet->z = (int16_t)(((uint16_t)buffer[5] << 8) | buffer[4]);

    return L3G4200D_OK;
}
