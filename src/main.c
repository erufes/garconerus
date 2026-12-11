#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include <stdio.h>

#include "usart.h"
#include "twi.h"
#include "gy80.h"
#include "filter.h"
#include "tt_tasks.h"
#include "timer1.h"

/* --- Tasks --- */

/**
 * @brief Task de leitura da IMU e atualização do ângulo
 * 
 * 100Hz
 */
static void state_estimation_task(void) {
    gy80_packet_t packet;

    if (gy80_read(&packet) == GY80_OK) {
        filter_update(&packet);
    }
}

/**
 * @brief Task de impressão do ângulo no monitor serial
 * 
 * 10Hz
 */
static void telemetry_task(void) {
    bool isneg = false;
    float angle = filter_getAngle();

    if(angle < 0){
        isneg = true;
        angle = -angle;
    }
    printString("Pitch: ");
    if(isneg) printString("-");
    printNum((int)angle);
    printString(".");
    printNum((angle - (int)angle) * 100);
    printString(" deg\n");
}

/* --- Main --- */

int main(void) {
    usart_init(9600);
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

    Task_Init();

    Task_Add(state_estimation_task, 10, 0);  // 10 ms = 100 Hz
    Task_Add(telemetry_task, 100, 5);         // 100 ms = 10 Hz (offset de 5ms para aguardar leitura)

    // Inicializa tick global e habilita interrupts
    timer1_initSystemTick();
    sei();

    printString("Escalonador rodando.\r\n");

    for(;;) {
        Task_Dispatch();
    }

    return 0;
}