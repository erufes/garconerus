/**
 * motor.c
 */
#include "motor.h"
#include <avr/io.h>

// Definições de pinos de direção (SUJEITO A MUDANÇAS)
#define MOTOR_DIR_PORT   PORTD
#define MOTOR_DIR_DDR    DDRD
#define MOTOR1_IN1       PORTD4
#define MOTOR1_IN2       PORTD5
#define MOTOR2_IN3       PORTD6
#define MOTOR2_IN4       PORTD7
// PINO PWM ESQUERDO: D11 (PB3)
// PINO PWM DIREITO: D3 (PD3)

void motor_init(void) {
    // Configura pinos PWM como output
    DDRB |= (1 << DDB3); // PWM Esquerdo (D11 / PB3)
    DDRD |= (1 << DDD3); // PWM Direito (D3 / PD3)

    // Configura pinos de direção como output
    MOTOR_DIR_DDR |= (1 << MOTOR1_IN1) | (1 << MOTOR1_IN2) |
                     (1 << MOTOR2_IN3) | (1 << MOTOR2_IN4);

    // Configura Timer2 para PWM com correção de fase, 8-bit (TOP = 255)
    TCCR2A = (1 << COM2A1) | (1 << COM2B1) | (1 << WGM20);

    // Prescaler em 8 (~3.92 kHz de frequência PWM com clock de 16 MHz)
    TCCR2B = (1 << CS21);

    // Inicializa saída como 0
    OCR2A = 0;
    OCR2B = 0;
}

void motor_setSpeeds(int16_t leftSpeed, int16_t rightSpeed) {
    // Direção & PWM do motor esquerdo
    if (leftSpeed > 0) {
        MOTOR_DIR_PORT |= (1 << MOTOR1_IN1);
        MOTOR_DIR_PORT &= ~(1 << MOTOR1_IN2);
        if (leftSpeed > 255) 
            leftSpeed = 255;
        OCR2A = (uint8_t)leftSpeed;
    } else if (leftSpeed < 0) {
        MOTOR_DIR_PORT &= ~(1 << MOTOR1_IN1);
        MOTOR_DIR_PORT |= (1 << MOTOR1_IN2);
        int16_t mag = -leftSpeed;
        if (mag > 255) 
            mag = 255;
        OCR2A = (uint8_t)mag;
    } else {
        MOTOR_DIR_PORT &= ~((1 << MOTOR1_IN1) | (1 << MOTOR1_IN2));
        OCR2A = 0;
    }

    // Direção & PWM do motor direito
    if (rightSpeed > 0) {
        MOTOR_DIR_PORT |= (1 << MOTOR2_IN3);
        MOTOR_DIR_PORT &= ~(1 << MOTOR2_IN4);
        if (rightSpeed > 255) 
            rightSpeed = 255;
        OCR2B = (uint8_t)rightSpeed;
    } else if (rightSpeed < 0) {
        MOTOR_DIR_PORT &= ~(1 << MOTOR2_IN3);
        MOTOR_DIR_PORT |= (1 << MOTOR2_IN4);
        int16_t mag = -rightSpeed;
        if (mag > 255) 
            mag = 255;
        OCR2B = (uint8_t)mag;
    } else {
        MOTOR_DIR_PORT &= ~((1 << MOTOR2_IN3) | (1 << MOTOR2_IN4));
        OCR2B = 0;
    }
}

void motor_stop(void) {
    OCR2A = 0;
    OCR2B = 0;
    MOTOR_DIR_PORT &= ~((1 << MOTOR1_IN1) | (1 << MOTOR1_IN2) |
                        (1 << MOTOR2_IN3) | (1 << MOTOR2_IN4));
}