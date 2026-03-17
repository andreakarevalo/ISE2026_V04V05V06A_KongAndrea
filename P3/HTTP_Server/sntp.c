#include "cmsis_os2.h"                          // CMSIS RTOS header file
#include "sntp.h"
#include "rtc.h"
#include "rl_net.h"                     // Keil.MDK-Pro::Network:CORE


/*----------------------------------------------------------------------------
 *      Thread 1 'sntp': Sample thread
 *---------------------------------------------------------------------------*/
 
osThreadId_t tid_sntp;                        // thread id
 
void Th_sntp (void *argument);                   // thread function

extern RTC_HandleTypeDef RtcHandle;

//SNTP
const NET_ADDR4 ntp_server = {NET_ADDR_IP4, 0, 178, 215, 228, 24 };
void time_callback (uint32_t seconds, uint32_t seconds_fraction);

/*----- Periodic Timer LED-----*/
//osTimerId_t tim_led;                            // timer id
//static uint32_t exec_led;                          // argument for the timer call back function
//static void Timer_LED_Callback (void const *arg);

//uint8_t cnt_led=0;

static void initB1(void);
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin);

int Init_sntp (void) {
 
  tid_sntp = osThreadNew(Th_sntp, NULL, NULL);
  if (tid_sntp == NULL) {
    return(-1);
  }
	
		// Create periodic timer
//  exec_led = 2U;
//  tim_led = osTimerNew((osTimerFunc_t)&Timer_LED_Callback, osTimerPeriodic, &exec_led, NULL);

 
  return(0);
}
 /*------ Hilo SNTP--------*/
void Th_sntp (void *argument) {
	
	initB1();
	
	osDelay(5000); // Esperar 5 segundos a que la red esté lista
	 // Esperar 5 segundos a que la red esté lista
	netSNTPc_GetTime ((NET_ADDR *)&ntp_server, time_callback);	
	//osTimerStart(tim_led, 200U);
 
  while (1) {
		osDelay(180000); // 3 minutos (el timer SNTP está en HTTP_Server.c)
		netSNTPc_GetTime ((NET_ADDR *)&ntp_server, time_callback);
		//osTimerStart(tim_id2, 200U);    
		osThreadYield();                            // suspend thread
  }
}

/*------ Callback de SNTP -----*/
 void time_callback (uint32_t seconds, uint32_t senconds_fraction){
	struct tm  ts;
  char       buf[80];
	
	
	if(seconds != 0){
	
		ts = *localtime(&seconds);
		
		RTC_DateTypeDef sdatestructure;
		RTC_TimeTypeDef stimestructure;
		 // Configurar fecha
		sdatestructure.Year = ts.tm_year-100;
		sdatestructure.Month = ts.tm_mon+1;
		sdatestructure.Date = ts.tm_mday;
		sdatestructure.WeekDay = ts.tm_wday;	
		
					
		if(HAL_RTC_SetDate(&RtcHandle,&sdatestructure,RTC_FORMAT_BIN) != HAL_OK)
  {
    /* Initialization Error */
  //  Error_Handler();
  }
		 // Configurar hora (ajustar zona horaria: +1 para España)
		stimestructure.Hours = ts.tm_hour+1;
		stimestructure.Minutes = ts.tm_min;
		stimestructure.Seconds = ts.tm_sec;
		stimestructure.TimeFormat = RTC_HOURFORMAT12_AM;
		stimestructure.DayLightSaving = RTC_DAYLIGHTSAVING_NONE ;
		stimestructure.StoreOperation = RTC_STOREOPERATION_RESET;


  if (HAL_RTC_SetTime(&RtcHandle, &stimestructure, RTC_FORMAT_BIN) != HAL_OK)
  {
    /* Initialization Error */
   // Error_Handler();
  }
  // Iniciar parpadeo del LED (200ms = 5Hz)
    //osTimerStart(tim_led, 200U);
  /*##-3- Writes a data in a RTC Backup data Register1 #######################*/
  HAL_RTCEx_BKUPWrite(&RtcHandle, RTC_BKP_DR1, 0x32F2);
}
	
}



/*------ Callback del timer LED (200ms) -----*/
//static void Timer_LED_Callback (void const *arg) {
//  
//	HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_14);
//	if(cnt_led==19){
//		cnt_led=0;
//		osTimerStop(tim_led);
//		HAL_GPIO_WritePin(GPIOB, GPIO_PIN_14, GPIO_PIN_RESET);  // Apagar al final
//	}else{
//		cnt_led++;
//	}
//}

//Funcion boton usuario(azul)
static void initB1(void){
  
  GPIO_InitTypeDef GPIOC_InitStruct;
  
  __HAL_RCC_GPIOC_CLK_ENABLE();
	
	GPIOC_InitStruct.Mode = GPIO_MODE_IT_RISING;	
	GPIOC_InitStruct.Pull = GPIO_NOPULL;
	
	GPIOC_InitStruct.Pin = GPIO_PIN_13;
	HAL_GPIO_Init(GPIOC, &GPIOC_InitStruct);
	
	HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);
  
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin){
	if(GPIO_Pin == GPIO_PIN_13){
		RTC_DateTypeDef sdate;
		RTC_TimeTypeDef stime;
		
		sdate.Year = 0;
		sdate.Month = 1;
		sdate.Date = 1;
		sdate.WeekDay = 6;	
		
				if(HAL_RTC_SetDate(&RtcHandle,&sdate,RTC_FORMAT_BIN) != HAL_OK)
  {
    /* Initialization Error */
  //  Error_Handler();
  }
		
		stime.Hours = 0;
		stime.Minutes = 0;
		stime.Seconds = 0;
		stime.TimeFormat = RTC_HOURFORMAT12_AM;
		stime.DayLightSaving = RTC_DAYLIGHTSAVING_NONE ;
		stime.StoreOperation = RTC_STOREOPERATION_RESET;
	
	if (HAL_RTC_SetTime(&RtcHandle, &stime, RTC_FORMAT_BIN) != HAL_OK)
  {
    /* Initialization Error */
   // Error_Handler();
  }

  /*##-3- Writes a data in a RTC Backup data Register1 #######################*/
  HAL_RTCEx_BKUPWrite(&RtcHandle, RTC_BKP_DR1, 0x32F2);
	}
}

