/**
 * timer1.h
 * 
 * Cabeçalho para configuração do Timer1.
 * 
 * Autoria: Enrico Polez, Felipe Soares, Vitor Tomé
 */
#ifndef TIMER_1_H_
#define TIMER_1_H_

/**
 * @brief Configura o Timer 1 em modo CTC para gerar um tick de interrupções a 1kHz.
 */
void timer1_initSystemTick(void);

#endif // TIMER_1_H_