#ifndef RTC_H
#define RTC_H

#include "stm32f4xx_hal.h"
#include <stdio.h>
#include <string.h>

// Definiciones
#define RTC_ASYNCH_PREDIV  0x7F  // 127 /* LSE as RTC clock */
#define RTC_SYNCH_PREDIV   0x00FF  // 255 /* LSE as RTC clock */


 void RTC_init(void);
 void Thread_RTC (void *argument);
 int Init_RTC_Thread(void);        

/* Private function prototypes -----------------------------------------------*/
 void RTC_CalendarConfig(void);
 void RTC_CalendarShow(uint8_t *showtime, uint8_t *showdate);
 extern RTC_HandleTypeDef RtcHandle;
 extern RTC_DateTypeDef sdatestructure;
 extern RTC_TimeTypeDef stimestructure;

 // Funciones HAL
 void HAL_RTC_MspInit(RTC_HandleTypeDef *hrtc);
 void HAL_RTC_MspDeInit(RTC_HandleTypeDef *hrtc);
 
 /* Buffers used for displaying Time and Date */
extern uint8_t aShowTime[50];
extern uint8_t aShowDate[50];


#endif