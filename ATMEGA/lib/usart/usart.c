/**
 * usart.c
 */
#include "usart.h"
#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/atomic.h>
#include <stdlib.h>

#define RX_RING_BUF_SIZE 64

/* Estado interno de leitura serial */
static char rx_ring_buf[RX_RING_BUF_SIZE];
static volatile uint8_t rx_head = 0;
static volatile uint8_t rx_tail = 0;
static volatile uint8_t line_count = 0;

void usart_init(uint32_t baud){
    // Habilitando velocidade dupla
    // UCSR0A |= (1 << U2X0);
    // Setando baudrate
    uint16_t ubrr = ((F_CPU / (16ul * baud)) - 1);    // Tab. 19.1.
    UBRR0H = (uint8_t) (ubrr >> 8);
    UBRR0L = (uint8_t) (ubrr);

    // Habilitando RX, TX e interrupção em RX
    UCSR0B = (1 << RXEN0) | (1 << TXEN0) | (1 << RXCIE0);

    // Definindo formato dos dados (8 bits de dados, 1 bit de stop)
    UCSR0C = (1 << UCSZ00) | (1 << UCSZ01);
}

void usart_sendByte(uint8_t byte){
    // Espera buffer de comunicação esvaziar
    while (!(UCSR0A & (1 << UDRE0)));

    // Escreve byte
    UDR0 = byte;
}

void usart_printString(const char *str){
    while(*str) usart_sendByte(*str++);
}

void usart_printInt(int num){
    char buf[7];
    itoa(num, buf, 10);
    usart_printString(buf);
}

void usart_printFloat(float num){
    char buf[15];
    dtostrf(num, 6, 2, buf);
    usart_printString(buf);
}

uint8_t usart_getByte(void)
{
    // Espera buffer de recepção ser preenchido
    while(!(UCSR0A & (1 << TXC0)));

    // Retorna byte
    return UDR0;
}

/**
 * @brief ISR para recepção de bytes em RX.
 */
ISR(USART_RX_vect) {
    char c = UDR0;
    uint8_t next_head = (rx_head + 1) % RX_RING_BUF_SIZE;

    // Não escreve caso haja overflow do buffer
    if (next_head != rx_tail) {
        rx_ring_buf[rx_head] = c;
        rx_head = next_head;
        if (c == '\n' || c == '\r') {
            line_count++;
        }
    }
}

bool usart_getLine(char *dest, uint8_t max_len) {
    if (!dest || max_len == 0) return false;

    // Evita entrar em seção crítica caso não exista linha a ser lida
    if (line_count == 0) {
        return false;
    }

    uint8_t idx = 0;
    bool line_complete = false;

    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        // Itera sobre o buffer, preenchendo dest
        while (rx_tail != rx_head && idx < (max_len - 1)) {
            char c = rx_ring_buf[rx_tail];
            rx_tail = (rx_tail + 1) % RX_RING_BUF_SIZE;

            if (c == '\n' || c == '\r') {
                if (idx > 0) { // Ignora terminadores de linha no começo
                    line_complete = true;
                    if (line_count > 0) line_count--;
                    break;
                }
            } else {
                dest[idx++] = c;
            }
        }
    }

    if (line_complete) {
        dest[idx] = '\0';
        return true;
    }

    return false;
}

void usart_flush(void)
{
    uint8_t dummy;
    while (UCSR0A & (1 << RXC0)) dummy = UDR0;
}
