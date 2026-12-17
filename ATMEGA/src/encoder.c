/**
 * encoder.c
 */
#include "encoder.h"
#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/atomic.h>
#include <stdbool.h>

/* Acumuladores de ticks */
static volatile int32_t left_ticks = 0;
static volatile int32_t right_ticks = 0;

void encoder_init(void) {
    // Configura pinos como entrada
    DDRC &= ~((1 << DDC0) | (1 << DDC1)); // ESQUERDA: PC0 (A0), PC1 (A1)
    DDRB &= ~((1 << DDB0) | (1 << DDB1)); // DIREITA: PB0 (D8), PB1 (D9)

    // Habilita pullups internos
    PORTC |= (1 << PORTC0) | (1 << PORTC1);
    PORTB |= (1 << PORTB0) | (1 << PORTB1);

    // Habilita interrupts nos grupos dos pinos
    //    PCIE1: Habilita interrupts na porta C (PCINT14..8)
    //    PCIE0: Habilita interrupts na porta B (PCINT7..0)
    PCICR |= (1 << PCIE1) | (1 << PCIE0);

    // Habilita máscaras de mudança de estado para os pinos de canal A
    //    PCINT8: PC0 (A0) (Canal A do motor esquerdo)
    //    PCINT0: PB0 (D8) (Canal A do motor direito)
    PCMSK1 |= (1 << PCINT8);
    PCMSK0 |= (1 << PCINT0);
}

/**
 * @brief ISR para a mudança de estado no pino do Canal A esquerdo (A0).
 */
ISR(PCINT1_vect) {
    uint8_t pinC = PINC;
    bool stateA = (pinC & (1 << PINC0)) != 0;
    bool stateB = (pinC & (1 << PINC1)) != 0;

    if (stateA != stateB) {
        left_ticks++;
    } else {
        left_ticks--;
    }
}

/**
 * @brief ISR para a mudança de estado no pino do Canal A direito (D8).
 */
ISR(PCINT0_vect) {
    uint8_t pinB = PINB;
    bool stateA = (pinB & (1 << PINB0)) != 0;
    bool stateB = (pinB & (1 << PINB1)) != 0;

    if (stateA != stateB) {
        right_ticks++;
    } else {
        right_ticks--;
    }
}

int32_t encoder_getLeftTicks(void) {
    int32_t ticks;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        ticks = left_ticks;
    }
    return ticks;
}

int32_t encoder_getRightTicks(void) {
    int32_t ticks;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        ticks = right_ticks;
    }
    return ticks;
}

void encoder_reset(void) {
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        left_ticks = 0;
        right_ticks = 0;
    }
}