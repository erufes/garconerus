/**
 * motor.h
 * 
 * Interface de acionamento dos motores DC nas rodas do robô via ponte H
 * e sinais PWM.
 * 
 * Autoria: Enrico Polez, Felipe Soares, Vitor Tomé
 */
#ifndef MOTOR_H_
#define MOTOR_H_

#include <stdint.h>

/**
 * @brief Inicializa timer de PWM e pinos de saída para a ponte H.
 */
void motor_init(void);

/**
 * @brief Atribui velocidades dos motores.
 * 
 * @note Velocidades vão de -255 a +255.
 * @note Negativo = pra trás, Positivo = pra frente.
 * 
 * @param leftSpeed  Velocidade do motor esquerdo.
 * @param rightSpeed Velocidade do motor direito.
 */
void motor_setSpeeds(int16_t leftSpeed, int16_t rightSpeed);

/**
 * @brief Desarma os motores rapidamente.
 */
void motor_stop(void);

#endif // MOTOR_H_