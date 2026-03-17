#include "rtc.h"
#include "cmsis_os2.h"                          
#include "lcd.h"

/* ------- VARIABLES GLOBALES DEL RTC -------- */
RTC_HandleTypeDef RtcHandle;      // Manejador principal del RTC
RTC_DateTypeDef sdatestructure;   // Estructura para fecha
RTC_TimeTypeDef stimestructure;   // Estructura para hora

/* ------- VARIABLES PARA LA ALARMA -------- */
RTC_AlarmTypeDef sAlarm; 			//Configuracion de la Alarma
volatile uint8_t alarma=0;		// Flag que indica que la alarma ha saltado

/* ------- VARIABLES PARA EL TIMER DEL PARPADEO -------- */
uint8_t cnt_led=0;						 // Contador para los parpadeos del LED (0-9)
/*Timer periodico*/
osTimerId_t tim_id1;           // timer id
static uint32_t exec1;         // argument for the timer callback function
static void Timer1_Callback (void const *arg);


/* ------- THREAD -------- */
osThreadId_t tid_RTC_Alarm;                    // thread id
//void Thread_RTC (void *argument);

/* ------- FUNCIONES -------- */
static void preparaLED(void);
void HAL_RTC_AlarmAEventCallback(RTC_HandleTypeDef * hrtc);

/* Buffers used for displaying Time and Date */
uint8_t aShowTime[50] = {0};
uint8_t aShowDate[50] = {0};

void RTC_init(void){
 /*##-1- Configure the RTC peripheral #######################################*/
  /* Configure RTC prescaler and RTC data registers */
  /* RTC configured as follows:
      - Hour Format    = Format 24
      - Asynch Prediv  = Value according to source clock
      - Synch Prediv   = Value according to source clock
      - OutPut         = Output Disable
      - OutPutPolarity = High Polarity
      - OutPutType     = Open Drain */ 
  RtcHandle.Instance = RTC; 
  RtcHandle.Init.HourFormat = RTC_HOURFORMAT_24;
  RtcHandle.Init.AsynchPrediv = RTC_ASYNCH_PREDIV;
  RtcHandle.Init.SynchPrediv = RTC_SYNCH_PREDIV;
  RtcHandle.Init.OutPut = RTC_OUTPUT_DISABLE;
  RtcHandle.Init.OutPutPolarity = RTC_OUTPUT_POLARITY_HIGH;
  RtcHandle.Init.OutPutType = RTC_OUTPUT_TYPE_OPENDRAIN;
	
  __HAL_RTC_RESET_HANDLE_STATE(&RtcHandle);
  if (HAL_RTC_Init(&RtcHandle) != HAL_OK)
  {
    /* Initialization Error */
    //Error_Handler();
  }
  
  /* Turn on LED1 */
  //BSP_LED_On(LED1);

  /*##-2- Check if Data stored in BackUp register1: No Need to reconfigure RTC#*/
  /* Read the Back Up Register 1 Data */
  if (HAL_RTCEx_BKUPRead(&RtcHandle, RTC_BKP_DR1) != 0x32F2)
  {
    /* Configure RTC Calendar */
    RTC_CalendarConfig();
  }
  else
  {
    /* Check if the Power On Reset flag is set */
    if (__HAL_RCC_GET_FLAG(RCC_FLAG_PORRST) != RESET)
    {
      /* Turn on LED2: Power on reset occurred */
      //BSP_LED_On(LED2);
    }
    /* Check if Pin Reset flag is set */
    if (__HAL_RCC_GET_FLAG(RCC_FLAG_PINRST) != RESET)
    {
      /* Turn on LED1: External reset occurred */
			//BSP_LED_On(LED1);
    }
    /* Clear source Reset Flag */
    __HAL_RCC_CLEAR_RESET_FLAGS();
  }
}

/**
  * @brief  Configure the current time and date.
  * @param  None
  * @retval None
  */
 void RTC_CalendarConfig(void)
{
//  RTC_DateTypeDef sdatestructure;
//  RTC_TimeTypeDef stimestructure;

  /*##-1- Configure the Date #################################################*/
  /* Set Date: Tuesday February 18th 2014 */
  sdatestructure.Year = 0x14;
  sdatestructure.Month = RTC_MONTH_FEBRUARY;
  sdatestructure.Date = 0x18;
  sdatestructure.WeekDay = RTC_WEEKDAY_TUESDAY;
  
  if(HAL_RTC_SetDate(&RtcHandle,&sdatestructure,RTC_FORMAT_BCD) != HAL_OK)
  {
    /* Initialization Error */
  //  Error_Handler();
  }

  /*##-2- Configure the Time #################################################*/
  /* Set Time: 02:00:00 */
  stimestructure.Hours = 0x02;
  stimestructure.Minutes = 0x00;
  stimestructure.Seconds = 0x00;
  stimestructure.TimeFormat = RTC_HOURFORMAT12_AM;
  stimestructure.DayLightSaving = RTC_DAYLIGHTSAVING_NONE ;
  stimestructure.StoreOperation = RTC_STOREOPERATION_RESET;

  if (HAL_RTC_SetTime(&RtcHandle, &stimestructure, RTC_FORMAT_BCD) != HAL_OK)
  {
    /* Initialization Error */
   // Error_Handler();
  }

  /*##-3- Writes a data in a RTC Backup data Register1 #######################*/
  HAL_RTCEx_BKUPWrite(&RtcHandle, RTC_BKP_DR1, 0x32F2);
}

/**
  * @brief  Display the current time and date.
  * @param  showtime : pointer to buffer
  * @param  showdate : pointer to buffer
  * @retval None
  */
 void RTC_CalendarShow(uint8_t *showtime, uint8_t *showdate)
{
  RTC_DateTypeDef sdatestructureget;
  RTC_TimeTypeDef stimestructureget;

  /* Get the RTC current Time */
  HAL_RTC_GetTime(&RtcHandle, &stimestructureget, RTC_FORMAT_BIN);
  /* Get the RTC current Date */
  HAL_RTC_GetDate(&RtcHandle, &sdatestructureget, RTC_FORMAT_BIN);
  /* Display time Format : hh:mm:ss */
  sprintf((char *)showtime, "%02d:%02d:%02d", stimestructureget.Hours, stimestructureget.Minutes, stimestructureget.Seconds);
  /* Display date Format : mm-dd-yy */
  sprintf((char *)showdate, "%02d-%02d-%02d", sdatestructureget.Month, sdatestructureget.Date, 2000 + sdatestructureget.Year);
}

void HAL_RTC_MspInit(RTC_HandleTypeDef *hrtc)
{
  RCC_OscInitTypeDef        RCC_OscInitStruct;
  RCC_PeriphCLKInitTypeDef  PeriphClkInitStruct;

  /*##-1- Enables the PWR Clock and Enables access to the backup domain ###################################*/
  /* To change the source clock of the RTC feature (LSE, LSI), You have to:
     - Enable the power clock using __HAL_RCC_PWR_CLK_ENABLE()
     - Enable write access using HAL_PWR_EnableBkUpAccess() function before to 
       configure the RTC clock source (to be done once after reset).
     - Reset the Back up Domain using __HAL_RCC_BACKUPRESET_FORCE() and 
       __HAL_RCC_BACKUPRESET_RELEASE().
     - Configure the needed RTc clock source */
  __HAL_RCC_PWR_CLK_ENABLE();
  HAL_PWR_EnableBkUpAccess();

  
  /*##-2- Configure LSE as RTC clock source ###################################*/
  RCC_OscInitStruct.OscillatorType =  RCC_OSCILLATORTYPE_LSE;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  RCC_OscInitStruct.LSEState = RCC_LSE_ON;
  if(HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  { 
   // Error_Handler();
  }
  
  PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_RTC;
  PeriphClkInitStruct.RTCClockSelection = RCC_RTCCLKSOURCE_LSE;
  if(HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK)
  { 
   // Error_Handler();
  }
  
  /*##-3- Enable RTC peripheral Clocks #######################################*/
  /* Enable RTC Clock */
  __HAL_RCC_RTC_ENABLE();
}

/**
  * @brief RTC MSP De-Initialization
  *        This function frees the hardware resources used in this example:
  *          - Disable the Peripheral's clock
  * @param hrtc: RTC handle pointer
  * @retval None
  */
void HAL_RTC_MspDeInit(RTC_HandleTypeDef *hrtc)
{
  /*##-1- Reset peripherals ##################################################*/
  __HAL_RCC_RTC_DISABLE();

  /*##-2- Disables the PWR Clock and Disables access to the backup domain ###################################*/
  HAL_PWR_DisableBkUpAccess();
  __HAL_RCC_PWR_CLK_DISABLE();
  
}


/*-----------Thread Alarma---------------*/
int Init_RTC_Thread (void) {
 
  tid_RTC_Alarm = osThreadNew(Thread_RTC, NULL, NULL);
  if (tid_RTC_Alarm == NULL) {
    return(-1);
  }
 // Create periodic timer
  exec1 = 2U;
  tim_id1 = osTimerNew((osTimerFunc_t)&Timer1_Callback, osTimerPeriodic, &exec1, NULL);

  return(0);
}


void Thread_RTC (void *argument) {
 
	RTC_init();
	RTC_CalendarConfig();
	Init_LCD();
	preparaLED();
  MSGQUEUE_LCD_t msg_lcd;  // Mensaje para la cola
	
	HAL_NVIC_EnableIRQ(RTC_Alarm_IRQn);
	
	sAlarm.Alarm=RTC_ALARM_A;
	sAlarm.AlarmMask=RTC_ALARMMASK_DATEWEEKDAY|RTC_ALARMMASK_HOURS|RTC_ALARMMASK_MINUTES;
	sAlarm.AlarmTime.Seconds=0;
  sAlarm.AlarmTime.Minutes = 0;   
  sAlarm.AlarmTime.Hours = 0;  
	
	HAL_RTC_SetAlarm_IT(&RtcHandle, &sAlarm, RTC_FORMAT_BIN);
	
  while (1) {
		RTC_CalendarShow(aShowTime, aShowDate);
//		LCD_print(aShowTime, 1);
//		LCD_print(aShowDate, 2);
//		LCD_update();
		  // Enviar hora por cola (NO directamente)
        strcpy(msg_lcd.buffer, (char *)aShowTime);
        msg_lcd.linea = 1;
        msg_lcd.clean_line = 1;
        msg_lcd.reset = 0;
        osMessageQueuePut(mid_MsgQueue_LCD, &msg_lcd, NULL, 0);
        
        // Enviar fecha por cola
        strcpy(msg_lcd.buffer, (char *)aShowDate);
        msg_lcd.linea = 2;
        msg_lcd.clean_line = 2;
        msg_lcd.reset = 0;
        osMessageQueuePut(mid_MsgQueue_LCD, &msg_lcd, NULL, 0);
		
		if(alarma==1){
			osTimerStart(tim_id1, 500U); //Inicializa parpadeo
			alarma=0;
		}
		
		osDelay(250);
    osThreadYield();                            // suspend thread
  }
}


void HAL_RTC_AlarmAEventCallback (RTC_HandleTypeDef * hrtc){
//		
//	sAlarm.Alarm=RTC_ALARM_A;
//	sAlarm.AlarmMask=RTC_ALARMMASK_DATEWEEKDAY|RTC_ALARMMASK_HOURS|RTC_ALARMMASK_MINUTES;
//	sAlarm.AlarmTime.Seconds=0;
	
 /* Reactivar la misma alarma para el próximo minuto */
	HAL_RTC_SetAlarm_IT(&RtcHandle, &sAlarm, RTC_FORMAT_BIN);
	alarma=1;// Avisar al hilo
	
}

// Periodic Timer Function
static void Timer1_Callback (void const *arg) {
  
	HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_0);// LED verde
	
	if(cnt_led==9){// 10 toggles = 5 parpadeos completos
		cnt_led=0;
		osTimerStop(tim_id1);
		HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_RESET);  // Apagar al final
	}else{
		cnt_led++;
	}
}


static void preparaLED(void)
{
	GPIO_InitTypeDef GPIO_InitStruct;
	
	__HAL_RCC_GPIOB_CLK_ENABLE();
	
	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStruct.Pull = GPIO_PULLUP;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
	
	//led verde LD1
	GPIO_InitStruct.Pin = GPIO_PIN_0;
	HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
	

	
	//led azul LD2
	GPIO_InitStruct.Pin = GPIO_PIN_7;
	HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
	
	
	//led rojo LD3
	
	GPIO_InitStruct.Pin = GPIO_PIN_14;
	HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
}
