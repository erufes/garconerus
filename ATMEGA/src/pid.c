/**
 * pid.c
 */
#include "pid.h"
#include <util/atomic.h>

#define PID_DT               0.01f   // Execução a 100Hz
#define PITCH_MAX_FAIL_DEG   30.0f   // Ângulo máximo de inclinação

/* Estado interno */
static float Kp = 0.0f;
static float Ki = 0.0f;
static float Kd = 0.0f;

static float setpointRef = 0.0f;
static float outMin = -255.0f;
static float outMax = 255.0f;
static float iLimit = 100.0f;

static float iTerm = 0.0f;
static float prevError = 0.0f;

void pid_init(const pid_config_t *config) {
    if (!config) return;

    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        Kp = config->kp;
        Ki = config->ki;
        Kd = config->kd;
        setpointRef = config->setpoint;
        outMin = config->outputMin;
        outMax = config->outputMax;
        iLimit = config->integralMax;
        
        iTerm = 0.0f;
        prevError = 0.0f;
    }
}

int16_t pid_compute(float angle, float *err, float *P, float *I, float *D) {
    // Desarma controlador caso inclinação ultrapasse o máximo
    if (angle > PITCH_MAX_FAIL_DEG || angle < -PITCH_MAX_FAIL_DEG) {
        pid_reset();
        return 0;
    }

    // Cópia atômica dos parâmetros ativos (podem ser editados durante execução)
    float kp_local, ki_local, kd_local, sp_local;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        kp_local = Kp;
        ki_local = Ki;
        kd_local = Kd;
        sp_local = setpointRef;
    }

    // Calcula erro
    float error = sp_local - angle;

    // Calcula termo proporcional
    float pTerm = kp_local * error;

    // Calcula termo integral limitado
    iTerm += (ki_local * error * PID_DT);
    if (iTerm > iLimit) {
        iTerm = iLimit;
    } else if (iTerm < -iLimit) {
        iTerm = -iLimit;
    }

    // Calcula termo derivativo
    float dTerm = kd_local * ((error - prevError) / PID_DT);
    prevError = error;

    // Calcula saída
    float output = pTerm + iTerm + dTerm;

    // Limita saída
    if (output > outMax) {
        output = outMax;
    } else if (output < outMin) {
        output = outMin;
    }

    // Atribuição de valores para transmissão pro ESP32
    if(err) *err = error;
    if(P) *P = pTerm;
    if(I) *I = iTerm;
    if(D) *D = dTerm;
    
    return (int16_t)output;
}

void pid_setParams(float kp, float ki, float kd) {
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        Kp = kp;
        Ki = ki;
        Kd = kd;
    }
}

void pid_getParams(float *kp, float *ki, float *kd) {
    if (!kp || !ki || !kd) return;

    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        *kp = Kp;
        *ki = Ki;
        *kd = Kd;
    }
}

void pid_setSetpoint(float setpoint) {
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        setpointRef = setpoint;
    }
}

void pid_reset(void) {
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        iTerm = 0.0f;
        prevError = 0.0f;
    }
}