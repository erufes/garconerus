/**
 * filter.c
 */
#include "filter.h"
#include "l3g4200d.h"           // Macro de sensitividade
#include <util/atomic.h>        // Atualização atômica do ângulo

#define FILTER_DT       0.01f   // Frequência de 100Hz
#define FILTER_ALPHA    0.96f   // Peso do giroscópio (passa-altas)

/**
 * Ângulo atual.
 * 
 * Supõe-se que o mecanismo de trava com servo-motor garante que o robô
 * se inicialize perfeitamente vertical.
 */
static float currentAngle = 0.0f;

/**
 * @brief Union de float e uint32_t.
 * 
 * Necessária para evitar comportamento indefinido devido a diferenças
 * no alinhamento de memória ao fazer um cast de uint32_t para float
 * implicitamente via ponteiro.
 */
typedef union {
    float f;
    uint32_t u;
} float_bits_t;

/**
 * @brief Aproxima atan2(y, x) normalizado para o intervalo [0.0, 4.0).
 * 
 * Adaptada de https://stackoverflow.com/questions/11930594/calculate-atan2-without-std-functions-or-c99.
 * 
 * Uma alternativa para a implementação de <math.h> para não ter que
 * adicionar essa biblioteca. Por acaso, é bem mais eficiente, e tem
 * erro máximo de ~0.162 graus.
 */
static float normalized_atan2(float y, float x) {
    const uint32_t sign_mask = 0x80000000UL;
    const float b = 0.596227f;

    float_bits_t fx = { .f = x };
    float_bits_t fy = { .f = y };

    // Extract the sign bits
    uint32_t ux_s = sign_mask & fx.u;
    uint32_t uy_s = sign_mask & fy.u;

    // Determine quadrant offset
    float q = (float)(( (~ux_s & uy_s) >> 29 ) | ( ux_s >> 30 ));

    // Calculate the arctangent in the first quadrant
    float_bits_t bxy = { .f = b * x * y };
    bxy.u &= 0x7FFFFFFFUL; // Limpa bit de sinal (valor absoluto)

    float num = bxy.f + y * y;
    float atan_1q = num / (x * x + bxy.f + num);

    // Translate it to the proper quadrant
    float_bits_t fatan_1q = { .f = atan_1q };
    float_bits_t uatan_2q;
    uatan_2q.u = (ux_s ^ uy_s) | fatan_1q.u;

    return q + uatan_2q.f;
}

/**
 * @brief Função auxiliar para converter resultado de atan2 para inclinação (-180 a +180 graus).
 */
static float filter_calcAccelAngleDeg(float y, float x) {
    float norm_val = normalized_atan2(y, x);
    
    // Mapeia [0.0, 4.0) para [-2.0, +2.0)
    if (norm_val >= 2.0f) {
        norm_val -= 4.0f;
    }
    
    // Converte 1 quadrante para 90 graus
    return norm_val * 90.0f;
}

void filter_update(const gy80_packet_t *packet){
    if(!packet) return;

    /**
     * IMPORTANTE!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
     * 
     * Estamos supondo que a rotação do Pitch acontece em torno do eixo y do acelerômetro.
     * ISSO DEPENDE DA MONTAGEM! MUITO PROVAVELMENTE VAI MUDAR!!!
     */
    float accelAngle = filter_calcAccelAngleDeg((float)packet->accel.x, (float)packet->accel.z);
    float gyroRate = (float)packet->gyro.y * L3G4200D_SENSITIVITY_250DPS;

    // Filtro complementar (passa-baixas no acelerômetro, passa-altas no giroscópio)
    currentAngle = FILTER_ALPHA * (currentAngle + gyroRate * FILTER_DT) +
                    (1.0f - FILTER_ALPHA) * accelAngle;
}

float filter_getAngle(void){
    float angle;
    // Inicia bloco crítico que restaura estado anterior de interrupções ao terminar
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE){
        angle = currentAngle;
    }
    return angle;
}
