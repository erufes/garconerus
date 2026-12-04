/**
 * main.c
*/

#include "usart.h"
#include "twi.h"
#include "adxl345.h"
#include "l3g4200d.h"
#include <util/delay.h>
#include <stdio.h>

int main(void){
    usart_init(9600);
    printString("ola\n");
    twi_init(TWI_DEFAULT_SCL);

    // for(int i = 0; i < 0x7F; i++){
    //     twi_status_t status = twi_probe(i);
    //     if(status == TWI_OK){
    //         printString("achei "); 
    //         printNum(i); 
    //         printString("\n");
    //     }
    // }
    if(!adxl345_ping()){
        printString("ADXL345 n encontrado.\n");
        for(;;);
    }
    printString("ADXL345 encontrado.\n");
    if(!l3g4200d_ping()){
        printString("L3G4200D n encontrado.\n");
        for(;;);
    }

    adxl345_status_t adxl_status = adxl345_init(ADXL345_RANGE_2G, ADXL345_RATE_100HZ);
    if(adxl_status != ADXL345_OK){
        printString("Falha na inicialização do ADXL345.\n");
        for(;;);
    }
    printString("ADXL345 inicializado.\n");

    l3g4200d_status_t l3g_status = l3g4200d_init(L3G4200D_SCALE_250DPS, L3G4200D_RATE_100HZ);
    if(l3g_status != L3G4200D_OK){
        printString("Falha na inicialização do L3G4200D.\n");
        for(;;);
    }
    printString("L3G4200D inicializado.\n");

    for(;;){
        adxl345_packet_t accel;
        l3g4200d_packet_t gyro;
        if((adxl345_readRaw(&accel) == ADXL345_OK) && (l3g4200d_read_raw(&gyro) == L3G4200D_OK)){
            char debugString[100];
            snprintf(debugString, 100, "ax: %5d | ay: %5d | az: %5d | --- | gx: %5d | gy: %5d | gz: %5d \r\n",
                            accel.x, accel.y, accel.z, gyro.x, gyro.y, gyro.z);
            printString(debugString);
        }
        else{
            printString("Falha na leitura.\n");
        }
        _delay_ms(100);
    }
}