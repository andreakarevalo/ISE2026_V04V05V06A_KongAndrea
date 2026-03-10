#ifndef SNTP_H
#define SNTP_H

#include "stm32f4xx_hal.h"
#include "cmsis_os2.h"
#include "rtc.h"


// Definiciones
#define SNTP_UPDATE_INTERVAL   180000  // 3 minutos en milisegundos
#define SNTP_INIT_DELAY        5000    // 5 segundos después de red

int Init_sntp (void);


#endif