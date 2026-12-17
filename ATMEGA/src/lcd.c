/**
 * lcd.c
 */
#include "lcd.h"
#include <avr/io.h>
#include <util/delay.h>

/* Pinagem */
#define LCD_RS_PORT    PORTB
#define LCD_RS_DDR     DDRB
#define LCD_RS_PIN     PORTB5   // D13

#define LCD_E_PORT     PORTD
#define LCD_E_DDR      DDRD
#define LCD_E_PIN      PORTD7   // D7

#define LCD_D4_PORT    PORTC
#define LCD_D4_DDR     DDRC
#define LCD_D4_PIN     PORTC2   // A2

#define LCD_D5_PORT    PORTC
#define LCD_D5_DDR     DDRC
#define LCD_D5_PIN     PORTC3   // A3

#define LCD_D6_PORT    PORTB
#define LCD_D6_DDR     DDRB
#define LCD_D6_PIN     PORTB2   // D10

#define LCD_D7_PORT    PORTB
#define LCD_D7_DDR     DDRB
#define LCD_D7_PIN     PORTB4   // D12

/**
 * @brief Função auxiliar para enviar um nibble de 4 bits para o barramento de dados.
 *
 * @param nibble Byte cujos primeiros 4 bits contém o dado.
 * @param isData 0 para instrução/comando, 1 para dado.
 */
static void lcd_sendNibble(uint8_t nibble, uint8_t isData) {
    // Seleciona instrução ou dado
    if (isData) {
        LCD_RS_PORT |= (1 << LCD_RS_PIN);
    } else {
        LCD_RS_PORT &= ~(1 << LCD_RS_PIN);
    }

    // Escreve os bits em cada pino
    if (nibble & 0x01) LCD_D4_PORT |= (1 << LCD_D4_PIN);
    else               LCD_D4_PORT &= ~(1 << LCD_D4_PIN);

    if (nibble & 0x02) LCD_D5_PORT |= (1 << LCD_D5_PIN);
    else               LCD_D5_PORT &= ~(1 << LCD_D5_PIN);

    if (nibble & 0x04) LCD_D6_PORT |= (1 << LCD_D6_PIN);
    else               LCD_D6_PORT &= ~(1 << LCD_D6_PIN);

    if (nibble & 0x08) LCD_D7_PORT |= (1 << LCD_D7_PIN);
    else               LCD_D7_PORT &= ~(1 << LCD_D7_PIN);

    // Gera pulso no enable
    LCD_E_PORT |= (1 << LCD_E_PIN);
    _delay_us(1);
    LCD_E_PORT &= ~(1 << LCD_E_PIN);
    _delay_us(40); // ~37us são necessários para terminar a execução do comando
}

/**
 * @brief Função auxiliar para separar um byte em duas operações de nibbles.
 *
 * Transmite o nibble mais significativo primeiro, depois o menos significativo.
 *
 * @param byte Instrução ou dado completo de 8 bits.
 * @param isData 0 para instrução/comando, 1 para dado.
 */
static void lcd_sendByte(uint8_t byte, uint8_t isData) {
    lcd_sendNibble((byte >> 4) & 0x0F, isData);
    lcd_sendNibble(byte & 0x0F, isData);
}

void lcd_init(void) {
    // Configura pinos como saída
    LCD_RS_DDR |= (1 << LCD_RS_PIN);
    LCD_E_DDR  |= (1 << LCD_E_PIN);
    
    LCD_D4_DDR |= (1 << LCD_D4_PIN);
    LCD_D5_DDR |= (1 << LCD_D5_PIN);
    LCD_D6_DDR |= (1 << LCD_D6_PIN);
    LCD_D7_DDR |= (1 << LCD_D7_PIN);

    // Delay de power-on
    _delay_ms(50);

    // Sequência de reset de software pro modo 4 bits. Ver pág. 25 do datasheet
    lcd_sendNibble(0x03, 0);
    _delay_ms(5);

    lcd_sendNibble(0x03, 0);
    _delay_us(40);

    lcd_sendNibble(0x02, 0);
    _delay_us(40);

    lcd_sendCommand(0x28);
    _delay_us(40);

    lcd_sendCommand(0x0C);
    _delay_us(40);

    lcd_sendCommand(0x01);
    _delay_ms(2);

    lcd_sendCommand(0x06);
}

void lcd_sendCommand(uint8_t cmd) {
    lcd_sendByte(cmd, 0);
    if (cmd == 0x01 || cmd == 0x02) {
        _delay_ms(2); // Clear Display (0x01) e Return Home (0x02) exigem >1.52 ms
    }
}

void lcd_sendData(uint8_t data) {
    lcd_sendByte(data, 1);
}

void lcd_printString(const char *str) {
    if (!str) return;
    while (*str) {
        lcd_sendData((uint8_t)*str++);
    }
}

void lcd_setCursor(uint8_t row, uint8_t col) {
    uint8_t address = (row == 0) ? col : (0x40 + col);
    lcd_sendCommand(0x80 | address);
}

void lcd_displayPID(float kp, float ki, float kd) {
    char buf[17];

    // Linha 1: "P:xx.xx I:x.xx  "
    lcd_setCursor(0, 0);
    lcd_printString("P:");
    dtostrf(kp, 5, 2, buf);
    lcd_printString(buf);
    lcd_printString(" I:");
    dtostrf(ki, 5, 2, buf);
    lcd_printString(buf);

    // Linha 2: "D:0.40          "
    lcd_setCursor(1, 0);
    lcd_printString("D:");
    dtostrf(kd, 5, 2, buf);
    lcd_printString(buf);
    lcd_printString("        "); // Preenche espaços vazios
}