/**
 * lcd.h
 * 
 * Driver para o display C1602A V1.2.
 * 
 * Opera no modo de 4 bits e supõe R/W conectado ao GND.
 * 
 * Autoria: Enrico Polez, Felipe Soares, Vitor Tomé
 */
#ifndef LCD_H_
#define LCD_H_

#include <stdint.h>

/**
 * @brief Inicializa o controlador do display no modo de 4 bits e 2 linhas.
 *
 * Executa manualmente a sequência de inicialização do controlador ST7066U. Geralmente
 * deve ser executada automaticamente, mas pode não acontecer caso exista ruído na alimentação
 * do display.
 */
void lcd_init(void);

/**
 * @brief Envia uma instrução de 8 bits para o controlador do LCD.
 * 
 * @param cmd Byte do comando pro LCD.
 */
void lcd_sendCommand(uint8_t cmd);

/**
 * @brief Envia um byte ascii para ser exibido no display.
 * 
 * @param data Byte a ser escrito na posição atual do cursor.
 */
void lcd_sendData(uint8_t data);

/**
 * @brief Escreve uma string na posição atual do cursor.
 * 
 * @param str Ponteiro para a string terminando em '\0'.
 */
void lcd_printString(const char *str);

/**
 * @brief Seta as coordenadas do cursor no display.
 * 
 * @param row Linha do cursor.
 * @param col Coluna do cursor.
 */
void lcd_setCursor(uint8_t row, uint8_t col); // row 0..1, col 0..15

/**
 * @brief Função auxiliar para exibir os parâmetros do controlador no display.
 *
 * Sobrescrevemos todo o espaço do display para evitar enviar o comando clearDisplay,
 * que demora >1.52ms para executar.
 *
 * @param kp Valor do ganho proporcional.
 * @param ki Valor do ganho integral.
 * @param kd Valor do ganho derivativo.
 */
void lcd_displayPID(float kp, float ki, float kd);

#endif // LCD_H_