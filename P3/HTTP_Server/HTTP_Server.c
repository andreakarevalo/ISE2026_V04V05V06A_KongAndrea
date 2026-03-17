/*------------------------------------------------------------------------------
 * MDK Middleware - Component ::Network
 * Copyright (c) 2004-2019 Arm Limited (or its affiliates). All rights reserved.
 *------------------------------------------------------------------------------
 * Name:    HTTP_Server.c
 * Purpose: HTTP Server example
 *----------------------------------------------------------------------------*/

#include <stdio.h>
#include <string.h>

#include "main.h"
#include "lcd.h"
#include "adc.h"
#include "rtc.h"
#include "sntp.h"

#include "rl_net.h"                     // Keil.MDK-Pro::Network:CORE

#include "stm32f4xx_hal.h"              // Keil::Device:STM32Cube HAL:Common
#include "Board_LED.h"                  // ::Board Support:LED
#include "Board_Buttons.h"              // ::Board Support:Buttons
//#include "Board_ADC.h"                  // ::Board Support:A/D Converter
#include "Board_GLCD.h"                 // ::Board Support:Graphic LCD
//#include "GLCD_Config.h"                // Keil.MCBSTM32F400::Board Support:Graphic LCD

// Main stack size must be multiple of 8 Bytes
#define APP_MAIN_STK_SZ (1024U)
uint64_t app_main_stk[APP_MAIN_STK_SZ / 8];
const osThreadAttr_t app_main_attr = {
  .stack_mem  = &app_main_stk[0],
  .stack_size = sizeof(app_main_stk)
};

extern GLCD_FONT GLCD_Font_6x8;
extern GLCD_FONT GLCD_Font_16x24;

extern uint16_t AD_in          (uint32_t ch);
extern uint8_t  get_button     (void);
extern void     netDHCP_Notify (uint32_t if_num, uint8_t option, const uint8_t *val, uint32_t len);

extern bool LEDrun;
extern char lcd_text[2][20+1];

extern osThreadId_t TID_Display;
extern osThreadId_t TID_Led;

bool LEDrun;
char lcd_text[2][20+1] = { "LCD line 1",
                           "LCD line 2" };

/* Thread IDs */
osThreadId_t TID_Display;
osThreadId_t TID_Led;

// --- NUEVO: Timer para SNTP (3 minutos) ---
osTimerId_t tim_id_sntp;                    // timer id
static uint32_t exec_sntp;                   // argument for timer callback
static void Timer_SNTP_Callback(void const *arg);
													 
// --- DECLARACIONES DE VARIABLES EXTERNAS DE SNTP.C ---
extern const NET_ADDR4 ntp_server;        // Servidor NTP
extern void time_callback(uint32_t seconds, uint32_t seconds_fraction);  // Callback SNTP
// --- TIMER PARA LED (200ms) ---
osTimerId_t tim_id_led;                      // timer id
static uint32_t exec_led;                     // argument for timer callback
static void Timer_LED_Callback(void const *arg);
uint8_t cnt_led2 = 0;                          // contador para parpadeos


/* Thread declarations */
static void BlinkLed (void *arg);
static void Display  (void *arg);

__NO_RETURN void app_main (void *arg);

/* Read analog inputs */
uint16_t AD_in (uint32_t ch) {
  static uint16_t value ;
	static float val=0;
  ADC_HandleTypeDef adchandle; //handler definition

  if (ch == 0) {
		ADC_Init_Single_Conversion(&adchandle , ADC1); //ADC1 configuration
//    ADC_StartConversion();
//    while (ADC_ConversionDone () < 0);
//    
		
  }
	
	val=ADC_getVoltage(&adchandle , 10 ); 
	value = (uint16_t)val;	 
  return (uint16_t)(val*1250);
}

/* Read digital inputs */
uint8_t get_button (void) {
  return ((uint8_t)Buttons_GetState ());
}

/* IP address change notification */
void netDHCP_Notify (uint32_t if_num, uint8_t option, const uint8_t *val, uint32_t len) {

  (void)if_num;
  (void)val;
  (void)len;

  if (option == NET_DHCP_OPTION_IP_ADDRESS) {
    /* IP address change, trigger LCD update */
    osThreadFlagsSet (TID_Display, 0x01);
  }
}

/*----------------------------------------------------------------------------
  Thread 'Display': LCD display handler
 *---------------------------------------------------------------------------*/
static __NO_RETURN void Display (void *arg) {
//  static uint8_t ip_addr[NET_ADDR_IP6_LEN];
//  static char    ip_ascii[40];
  static char    buf[24];
//  uint32_t x = 0;
    MSGQUEUE_LCD_t msg_lcd;

  while(1) {

//		LCD_Print(lcd_text[0], 1);
//		LCD_Print(lcd_text[1], 2);
//		LCD_update();
			strcpy (msg_lcd.buffer,lcd_text[0]);
			msg_lcd.linea = 1;
			msg_lcd.clean_line = 1;
			msg_lcd.reset = 0;
      osMessageQueuePut(mid_MsgQueue_LCD, &msg_lcd, NULL, 0U);
			strcpy (msg_lcd.buffer,lcd_text[1]);
			msg_lcd.linea = 2;
			msg_lcd.clean_line = 2;
			msg_lcd.reset = 0;
      osMessageQueuePut(mid_MsgQueue_LCD, &msg_lcd, NULL, 0U);

  }
}

/*----------------------------------------------------------------------------
  Thread 'BlinkLed': Blink the LEDs on an eval board
 *---------------------------------------------------------------------------*/
static __NO_RETURN void BlinkLed (void *arg) {
  const uint8_t led_val[16] = { 0x48,0x88,0x84,0x44,0x42,0x22,0x21,0x11,
                                0x12,0x0A,0x0C,0x14,0x18,0x28,0x30,0x50 };
  uint32_t cnt = 0U;

  (void)arg;

  LEDrun = true;
  while(1) {
    /* Every 100 ms */
    if (LEDrun == true) {
      LED_SetOut (led_val[cnt]);
      if (++cnt >= sizeof(led_val)) {
        cnt = 0U;
      }
    }
    osDelay (100);
  }
}
/*----------------------------------------------------------------------------
  Callback del timer SNTP (se ejecuta cada 3 minutos)
 *---------------------------------------------------------------------------*/
static void Timer_SNTP_Callback(void const *arg) {
    (void)arg;
    // Llamar a netSNTPc_GetTime directamente (sin Init_sntp)
    netSNTPc_GetTime ((NET_ADDR *)&ntp_server, time_callback);
	// Iniciar parpadeo del LED (200ms = 5Hz)
    cnt_led2 = 0;
    osTimerStart(tim_id_led, 200U);
}
/*----------------------------------------------------------------------------
  Callback del timer LED (200ms) - Parpadeo 4 segundos (20 toggles)
 *---------------------------------------------------------------------------*/
static void Timer_LED_Callback(void const *arg) {
    (void)arg;
    HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_14);  // LED rojo
    
    if(cnt_led2 == 19) {  // 20 toggles = 4 segundos
        cnt_led2 = 0;
        osTimerStop(tim_id_led);
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_14, GPIO_PIN_RESET);
    } else {
        cnt_led2++;
    }
}
/*----------------------------------------------------------------------------
  Main Thread 'main': Run Network
 *---------------------------------------------------------------------------*/
__NO_RETURN void app_main (void *arg) {
  (void)arg;

  LED_Initialize();
  Buttons_Initialize();
	ADC1_pins_F429ZI_config(); //specific PINS configuration
 // ADC_Initialize();
	Init_LCD();
  netInitialize ();
	
	RTC_init();
	Init_sntp();
	
	// --- NUEVO: Crear y arrancar timer SNTP (3 minutos) ---
  exec_sntp = 1U;
  tim_id_sntp = osTimerNew((osTimerFunc_t)&Timer_SNTP_Callback, osTimerPeriodic, &exec_sntp, NULL);
  
  // --- Crear timer LED (200ms) ---
  exec_led = 2U;
  tim_id_led = osTimerNew((osTimerFunc_t)&Timer_LED_Callback, osTimerPeriodic, &exec_led, NULL);
  if (tim_id_sntp != NULL && tim_id_led != NULL) {
      // Esperar 5 segundos antes de la primera sincronización
      osDelay(5000);
			 // Primera sincronización manual
      netSNTPc_GetTime ((NET_ADDR *)&ntp_server, time_callback);
      osTimerStart(tim_id_led, 200U);  // Inicia LED
      
      // Arrancar timer periódico (3 minutos)
      osTimerStart(tim_id_sntp, 180000U);
	}
	
  TID_Led     = osThreadNew (BlinkLed, NULL, NULL);
  TID_Display = osThreadNew (Display,  NULL, NULL);

  osThreadExit();
}
