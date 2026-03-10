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
#include "sntp.h"

#include "rl_net.h"                     // Keil.MDK-Pro::Network:CORE

#include "stm32f4xx_hal.h"              // Keil::Device:STM32Cube HAL:Common
#include "Board_LED.h"                  // ::Board Support:LED
#include "Board_Buttons.h"              // ::Board Support:Buttons
//#include "Board_ADC.h"                  // ::Board Support:A/D Converter
#include "Board_GLCD.h"                 // ::Board Support:Graphic LCD
//#include "GLCD_Config.h"                // Keil.MCBSTM32F400::Board Support:Graphic LCD
#include "rtc.h"
RTC_HandleTypeDef RtcHandle;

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
extern osThreadId_t TID_Rtc;

bool LEDrun;
char lcd_text[2][20+1] = { "LCD line 1",
                           "LCD line 2" };
extern void rtc_init(void);
													 
/* Thread IDs */
osThreadId_t TID_Display;
osThreadId_t TID_Led;
osThreadId_t TID_Rtc;

													 
/* Thread declarations */
static void BlinkLed (void *arg);
static void Display  (void *arg);
static void Rtc  (void *arg);

													 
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

 // static char    buf[24];
  char lcd_text_aux[2][20+1];
	
  while(1) {
    /* Wait for signal from DHCP */
    osThreadFlagsWait (0x01U, osFlagsWaitAny, osWaitForever);

	if(strcmp(lcd_text[0],lcd_text_aux[0])){
			LCD_print(lcd_text[0], 1);
			strcpy(lcd_text_aux[0], lcd_text[0]);
		}
	
		if(strcmp(lcd_text[1],lcd_text_aux[1])){
			LCD_print(lcd_text[1], 2);
			strcpy(lcd_text_aux[1], lcd_text[1]);
		}
		
//		LCD_print(lcd_text[0], 1);
//		LCD_print(lcd_text[1], 2);
		LCD_update();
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

  LEDrun = false; // Quitamos que parpadeen los leds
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
  Thread 'RTC':
 *---------------------------------------------------------------------------*/
static __NO_RETURN void Rtc (void *arg) {
	uint8_t aShowTime[50] = {0};
	uint8_t aShowDate[50] = {0};

  (void)arg;

	RTC_init(&RtcHandle);
		
	while(1) {
		RTC_CalendarShow(&RtcHandle, aShowTime, aShowDate);
		LCD_print(aShowTime, 1);
		LCD_print(aShowDate, 2);
		osDelay (100);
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
	LCD_reset();
	LCD_init();
  netInitialize ();
	RTC_init(&RtcHandle);
	Init_sntp();
	
  TID_Led     = osThreadNew (BlinkLed, NULL, NULL);
  TID_Display = osThreadNew (Display,  NULL, NULL);
  TID_Rtc = osThreadNew (Rtc,  NULL, NULL);

  osThreadExit();
}
