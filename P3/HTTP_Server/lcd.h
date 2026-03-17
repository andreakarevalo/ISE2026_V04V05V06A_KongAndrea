#ifndef __LCD_H
#define __LCD_H

#include "Driver_SPI.h"
#include "stm32f4xx_hal.h"
#include "cmsis_os2.h"

//Funciones
int Init_LCD (void);
void LCD_Clean(void);
void LCD_CleanLine(uint8_t line);
void LCD_update(void);
void LCD_print(const char* texto, uint8_t line);

// Estructura para los mensajes de la cola
typedef struct {
    char buffer[21];     // Texto a mostrar
    uint8_t linea;        // Línea (1 o 2)
    uint8_t reset;        // Flag para reset completo
    uint8_t clean_line;   // Flag para limpiar línea específica
} MSGQUEUE_LCD_t;

// Cola global 
extern osMessageQueueId_t mid_MsgQueue_LCD;

#endif __LCD_H

