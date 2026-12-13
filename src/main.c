#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include <util/atomic.h>

#include "usart.h"
#include "twi.h"
#include "gy80.h"
#include "filter.h"
#include "tt_tasks.h"
#include "timer1.h"
#include "pid.h"
#include "motor.h"

// Valores compartilhados com o ESP32
static float pitch;
static gy80_packet_t gy80_packet;
static float err, P, I, D;

/* --- Tasks --- */

/**
 * @brief Task de leitura do ângulo filtrado da IMU e geração da saída PWM.
 * 
 * 100Hz
 */
static void control_task(void) {
    if (gy80_read(&gy80_packet) == GY80_OK) {
        filter_update(&gy80_packet);
    }
    pitch = filter_getAngle();
    int16_t speed = pid_compute(pitch, &err, &P, &I, &D);
    motor_setSpeeds(speed, speed);
}

/**
 * @brief Task de impressão do ângulo no monitor serial
 * 
 * 10Hz
 */
static void telemetry_task(void) {
    float localPitch, localErr, 
            localP, localI, localD,
            localKp, localKi, localKd;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE){
        localPitch = pitch;
        localErr = err;
        localP = P;
        localI = I;
        localD = D;
        pid_getParams(&localKp, &localKi, &localKd);
    }
    printFloat(localPitch); printString(",0,");
    printFloat(localErr); printString(",");
    printFloat(localP); printString(",");
    printFloat(localI); printString(",");
    printFloat(localD); printString(",");
    printFloat(localKp); printString(",");
    printFloat(localKi); printString(",");
    printFloat(localKd); printString("\n");
}

/* --- Main --- */

int main(void) {
    usart_init(115200);
    twi_init(100000UL);

    printString("\r\n--- Inicializando ---\r\n");

    if (gy80_init(ADXL345_RANGE_2G, L3G4200D_SCALE_250DPS) != GY80_OK) {
        printString("ERRO NA INICIALIZACAO\r\n");
        for(;;);
    }

    printString("Calibrando giroscopio (mantenha parado)...\r\n");
    if (gy80_calibrateGyro(128) != GY80_OK) {
        printString("ERRO NA CALIBRACAO\r\n");
        for(;;);
    }
    printString("Calibracao completa.\r\n");

    printString("Inicializando motores...\r\n");
    motor_init();

    printString("Inicializando PID...\r\n");
    pid_config_t pid_config = {
        .kp = 10.0f,
        .ki = 0.5f,
        .kd = 0.5f,
        .setpoint = 0.0f,
        .outputMax = 255.0f,
        .outputMin = -255.0f,
        .integralMax = 20.0f
    };
    pid_init(&pid_config);

    Task_Init();

    Task_Add(control_task, 10, 0);          // 10 ms = 100 Hz
    Task_Add(telemetry_task, 100, 5);       // 100 ms = 10 Hz (offset de 5ms para aguardar leitura)

    // Inicializa tick global e habilita interrupts
    timer1_initSystemTick();
    sei();

    printString("Escalonador rodando.\r\n");

    for(;;) {
        Task_Dispatch();
    }

    return 0;
}