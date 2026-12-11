/**
 * timer1.c
 */
#include "timer1.h"
#include "tt_tasks.h"
#include <avr/io.h>
#include <avr/interrupt.h>

void timer1_initSystemTick(void){
    // Zera registradores de controle do Timer 1 para configuração segura
    TCCR1A = 0;
    TCCR1B = 0;
    TCNT1 = 0;

    // Configura valor de comparação para tick de 1kHz
    OCR1A = (F_CPU / (8UL * 1000UL)) - 1;

    // Habilita modo CTC e prescaler 8
    TCCR1B |= (1 << WGM12) | (1 << CS11);

    // Habilita interrupt do timer1 na comparação com OCR1A
    TIMSK1 |= (1 << OCIE1A);
}

/**
 * @brief Ativador periódico do escalonador TTS.
 */
ISR(TIMER1_COMPA_vect){
    Task_Update();
}
