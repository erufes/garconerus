/**
 * pid.h
 * 
 * Interface do controlador PID do robô. Gera um valor de saída PWM
 * pros motores com base no ângulo de Pitch medido pelo filtro.
 * 
 * Autoria: Enrico Polez, Felipe Soares, Vitor Tomé
 */
#ifndef PID_H_
#define PID_H_

#include <stdint.h>
#include <stdbool.h>

/**
 * @brief Estrutura de configuração do controlador PID.
 */
typedef struct {
    float kp;             // Ganho proporcional
    float ki;             // Ganho integral
    float kd;             // Ganho derivativo
    float setpoint;       // Ângulo alvo
    float outputMin;      // Saída mínima (a princípio, -255.0)
    float outputMax;      // Saída máxima (a princípio, +255.0)
    float integralMax;    // Limite do termo integrativo para evitar acúmulo
} pid_config_t;

/**
 * @brief Inicializa os parâmetros do controlador.
 * 
 * @param config Ponteiro para a estrutura de configuração.
 */
void pid_init(const pid_config_t *config);

/**
 * @brief Computa saída do controlador (velocidade dos motores) a partir do ângulo pitch.
 * 
 * @note Essa função deve ser chamada em um intervalo determinístico correspondente a PID_DT
 * (atualmente 100Hz / 10ms).
 * 
 * @param angle Estimativa de pitch atual do filtro.
 * @param err Ponteiro para o destino do erro.
 * @param P Ponteiro para o destino do termo proporcional.
 * @param I Ponteiro para o destino do termo integral.
 * @param D Ponteiro para o destino do termo derivativo.
 * @return Sinal de controle a ser enviado para os motores DC.
 */
int16_t pid_compute(float angle, float *err, float *P, float *I, float *D);

/**
 * @brief Atualiza ganhos do controlador durante execução.
 * 
 * Thread-safe.
 * 
 * @param kp Novo ganho proporcional.
 * @param ki Novo ganho integral.
 * @param kd Novo ganho derivativo.
 */
void pid_setParams(float kp, float ki, float kd);

/**
 * @brief Obtém ganhos atuais do controlador.
 * 
 * @param kp Ponteiro para o destino de Kp.
 * @param ki Ponteiro para o destino de Ki.
 * @param kd Ponteiro para o destino de Kd.
 */
void pid_getParams(float *kp, float *ki, float *kd);

/**
 * @brief Atualiza o ângulo alvo durante execução.
 * 
 * @param setpoint Ângulo alvo em graus.
 */
void pid_setSetpoint(float setpoint);

/**
 * @brief Reseta estado interno do controlador.
 */
void pid_reset(void);

#endif // PID_H_