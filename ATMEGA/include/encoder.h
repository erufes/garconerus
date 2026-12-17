/**
 * encoder.h
 * 
 * Interface para leitura dos encoders dos motores.
 * 
 * Autoria: Enrico Polez, Felipe Soares, Vitor Tomé
 */
#ifndef ENCODER_H_
#define ENCODER_H_

#include <stdint.h>

/**
 * @brief Inicializa pinos dos encoders e suas interrupções.
 */
void encoder_init(void);

/**
 * @brief Obtém o valor acumulado dos ticks do motor esquerdo.
 * 
 * @return Valor de ticks (com sinal).
 */
int32_t encoder_getLeftTicks(void);

/**
 * @brief Obtém o valor acumulado dos ticks do motor direito.
 * 
 * @return Valor de ticks (com sinal).
 */
int32_t encoder_getRightTicks(void);

/**
 * @brief Zera os ticks acumulados de ambos os motores.
 */
void encoder_reset(void);

#endif // ENCODER_H_