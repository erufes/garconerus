/**
 * main.c
*/

#include "usart.h"
#include "twi.h"
#include "adxl345.h"
#include <util/delay.h>
#include <stdio.h>

int main(void){
    usart_init(9600);
    printString("ola\n");
    twi_init(TWI_DEFAULT_SCL);

    if(!adxl345_ping()){
        printString("ADXL345 n encontrado.\n");
        for(;;);
    }
    printString("ADXL345 encontrado.\n");

    adxl345_status_t status = adxl345_init(ADXL345_RANGE_2G, ADXL345_RATE_100HZ);
    if(status != ADXL345_OK){
        printString("Falha na inicialização do ADXL345.\n");
        for(;;);
    }
    printString("ADXL345 inicializado.\n");

    for(;;){
        adxl345_packet_t accel;
        if(adxl345_readRaw(&accel) == ADXL345_OK){
            char debugString[50];
            snprintf(debugString, 100, "X: %5d | Y: %5d | Z: %5d\r\n",
                            accel.x, accel.y, accel.z);
            printString(debugString);
        }
        else{
            printString("Falha na leitura.\n");
        }
        _delay_ms(100);
    }
}