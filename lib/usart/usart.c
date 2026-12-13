/**
 * usart.c
 */
#include "usart.h"
#include <avr/io.h>

void usart_init(uint32_t baud){
    // Setando baudrate
    uint16_t ubrr = ((F_CPU / (16ul * baud)) - 1);    // Tab. 19.1.
    UBRR0H = (uint8_t) (ubrr >> 8);
    UBRR0L = (uint8_t) (ubrr);

    // Habilitando RX e TX
    UCSR0B = (1 << RXEN0) | (1 << TXEN0);

    // Definindo formato dos dados (8 bits de dados, 1 bit de stop)
    UCSR0C = (1 << UCSZ00) | (1 << UCSZ01);
}

void usart_sendByte(uint8_t byte){
    // Espera buffer de comunicação esvaziar
    while (!(UCSR0A & (1 << UDRE0)));

    // Escreve byte
    UDR0 = byte;
}

void printString(const char *str){
    while(*str) usart_sendByte(*str++);
}

void printInt(int num){
    if(num < 0){
        printString("-");
        num = -num;
    }
    char buf[12];
    ultoa(num, buf, 10);
    printString(buf);
}

void printFloat(float num){
    printInt((int)num);
    printString(".");
    printInt((num - (int)num) * 100);
}

uint8_t usart_getByte(void)
{
    // Espera buffer de recepção ser preenchido
    while(!(UCSR0A & (1 << TXC0)));

    // Retorna byte
    return UDR0;
}

void usart_flush(void){
    uint8_t dummy;
    while (UCSR0A & (1 << RXC0)) dummy = UDR0;
}
