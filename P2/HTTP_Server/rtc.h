#ifndef RTC_H
#define RTC_H

#include "stm32f4xx_hal.h"


// Definiciones
#define RTC_ASYNCH_PREDIV  0x7F  // 127 /* LSE as RTC clock */
#define RTC_SYNCH_PREDIV   0x00FF  // 255 /* LSE as RTC clock */


 void RTC_init(RTC_HandleTypeDef *hrtc);

/* Private function prototypes -----------------------------------------------*/
 void RTC_CalendarConfig(RTC_HandleTypeDef *hrtc);
 void RTC_CalendarShow(RTC_HandleTypeDef *hrtc, uint8_t *showtime, uint8_t *showdate);


 
 void HAL_RTC_MspInit(RTC_HandleTypeDef *hrtc);
 void HAL_RTC_MspDeInit(RTC_HandleTypeDef *hrtc);
 

#endif