/**
 * usart.c
 */
#include "usart.h"
#include <avr/io.h>

void USART_init(uint32_t baud){
    // Setando baudrate
    uint16_t ubrr = ((F_CPU / (16ul * baud)) - 1);    // Tab. 19.1.
    UBRR0H = (uint8_t) (ubrr >> 8);
    UBRR0L = (uint8_t) (ubrr);

    // Habilitando RX e TX
    UCSR0B = (1 << RXEN0) | (1 << TXEN0);

    // Definindo formato dos dados (8 bits de dados, 1 bit de stop)
    UCSR0C = (1 << UCSZ00) | (1 << UCSZ01);
}

void USART_sendByte(uint8_t byte){
    // Espera buffer de comunicação esvaziar
    while (!(UCSR0A & (1 << UDRE0)));

    // Escreve byte
    UDR0 = byte;
}

void printString(const char *str){
    while(*str) USART_sendByte(*str++);
}

void printNum(uint32_t num){
    char buf[12];
    ultoa(num, buf, 10);
    printString(buf);
}

uint8_t USART_getByte(void){
    // Espera buffer de recepção ser preenchido
    while(!(UCSR0A & (1 << TXC0)));

    // Retorna byte
    return UDR0;
}

void USART_flush(void){
    uint8_t dummy;
    while (UCSR0A & (1 << RXC0)) dummy = UDR0;
}
