#ifndef LCD_H
#define LCD_H
#include "stm32f4xx_hal.h"



 void LCD_reset(void);
 void LCD_update(void);

 void symbolToLocalBuffer(uint8_t line, uint8_t symbol);
 void LCD_print(const char* texto, char line);
 void LCD_init(void);




#endif