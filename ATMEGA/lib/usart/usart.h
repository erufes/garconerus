/**
 * usart.h
 * 
 * Driver do módulo USART para o ATmega328P.
 * Ver capítulo 19 do datasheet, em particular seção 19.10 para descrição de registradores.
 * 
 * Autoria: Enrico Polez, Felipe Soares, Vitor Tomé
 */
#ifndef USART_H_
#define USART_H_

#include <stdint.h>

/**
 * @brief Inicialização do periférico USART com dados de 8 bits e 1 stop bit.
 * 
 * @param baud Baudrate para comunicação serial.
 */
void usart_init(uint32_t baud);

/**
 * @brief Envia um byte por serial.
 * 
 * @param byte Byte a enviar.
 */
void usart_sendByte(uint8_t byte);

/**
 * @brief Envia uma string null-terminated por serial.
 */
void printString(const char* str);

/**
 * @brief Envia um número unsigned long por serial.
 */
void printNum(uint32_t num);

/**
 * @brief Recebe um byte por serial.
 * 
 * @return Byte recebido.
 */
uint8_t usart_getByte(void);

/**
 * @brief Limpa o buffer serial.
 */
void usart_flush(void);

#endif /* USART_H_*/