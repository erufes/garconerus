#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include <util/atomic.h>
#include <stdlib.h>
#include <string.h>

#include "usart.h"
#include "twi.h"
#include "gy80.h"
#include "filter.h"
#include "tt_tasks.h"
#include "timer1.h"
#include "pid.h"
#include "motor.h"
#include "lcd.h"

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
 * @brief Task de envio de dados para o ESP32
 * 
 * 10Hz
 */
static void writer_task(void) {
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
    usart_printFloat(localPitch); usart_printString(",0,");
    usart_printFloat(localErr); usart_printString(",");
    usart_printFloat(localP); usart_printString(",");
    usart_printFloat(localI); usart_printString(",");
    usart_printFloat(localD); usart_printString(",");
    usart_printFloat(localKp); usart_printString(",");
    usart_printFloat(localKi); usart_printString(",");
    usart_printFloat(localKd); usart_printString("\n");
}

/**
 * @brief Task para a leitura de dados do ESP32
 * 
 * 50Hz
 */
void reader_task(void) {
    char msg[32];

    // Verifica se uma linha completa foi recebida
    if (!usart_getLine(msg, 32)) {
        return;
    }

    // Verifica prefixo "SET:"
    if (strncmp(msg, "SET:", 4) == 0) {
        char *payload = msg + 4; // Advance past "SET:"
        char *saveptr;

        // Extrai Kp
        char *token = strtok_r(payload, ",", &saveptr);
        if (!token) return;
        float new_kp = (float)atof(token);

        // Extrai Ki
        token = strtok_r(NULL, ",", &saveptr);
        if (!token) return;
        float new_ki = (float)atof(token);

        // Extrai Kd
        token = strtok_r(NULL, ",", &saveptr);
        if (!token) return;
        float new_kd = (float)atof(token);

        // Aplica novos ganhos
        pid_setParams(new_kp, new_ki, new_kd);
    }
}

/**
 * @brief Task de exibição dos ganhos do controlador no display.
 * 
 * 2 Hz
 */
void display_task(void){
    float kp, ki, kd;
    pid_getParams(&kp, &ki, &kd);
    lcd_displayPID(kp, ki, kd);
}

/* --- Main --- */

int main(void) {
    usart_init(9600UL);
    twi_init(100000UL);

    // usart_printString("\r\n--- Inicializando ---\r\n");

    if (gy80_init(ADXL345_RANGE_2G, L3G4200D_SCALE_250DPS) != GY80_OK) {
        // usart_printString("ERRO NA INICIALIZACAO\r\n");
        for(;;);
    }

    // usart_printString("Calibrando giroscopio (mantenha parado)...\r\n");
    if (gy80_calibrateGyro(128) != GY80_OK) {
        // usart_printString("ERRO NA CALIBRACAO\r\n");
        for(;;);
    }
    // usart_printString("Calibracao completa.\r\n");

    // usart_printString("Inicializando motores...\r\n");
    motor_init();

    // usart_printString("Inicializando PID...\r\n");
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

    lcd_init();

    Task_Init();

    Task_Add(reader_task, 20, 0);           // 20 ms = 50 Hz
    Task_Add(control_task, 10, 0);          // 10 ms = 100 Hz
    Task_Add(writer_task, 100, 5);          // 100 ms = 10 Hz (offset de 5ms para aguardar leitura)
    Task_Add(display_task, 500, 0);         // 500 ms = 2 Hz

    // Inicializa tick global e habilita interrupts
    timer1_initSystemTick();
    sei();

    // usart_printString("Escalonador rodando.\r\n");

    for(;;) {
        Task_Dispatch();
    }

    return 0;
}