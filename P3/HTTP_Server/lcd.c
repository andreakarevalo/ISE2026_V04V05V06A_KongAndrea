#include "cmsis_os2.h"                          // CMSIS RTOS header file
#include "lcd.h"
#include "Arial12x12.h"
 
/*----------------------------------------------------------------------------
 *      Thread 1 'Thread_Name': Sample thread
 *---------------------------------------------------------------------------*/
 
osThreadId_t tid_ThLCD;                        // thread id
 
void ThLCD (void *argument);                   // thread function

void Reset_Signal(void);
void Pin_Init(void);
void SPIdrv_Init(void);
void LCD_wr_data(unsigned char data);
void LCD_wr_cmd(unsigned char cmd);
void LCD_Init(void);
//void LCD_update(void);
void printPruebaTexto(uint8_t line,char texto[]);
void symbolToLocalBuffer_L1(uint8_t symbol);
void symbolToLocalBuffer_L2(uint8_t symbol);
//void LCD_print(const char* texto, char line);

static GPIO_InitTypeDef GPIO_InitStruct;
extern ARM_DRIVER_SPI Driver_SPI1;//Inicializar SPI1 y ponerlo en RTE_Device.h
static ARM_DRIVER_SPI* SPIdrv = &Driver_SPI1;	

unsigned char buffer[512];
static uint16_t positionL1=0;
static uint16_t positionL2 = 0;

 /* Definimos cola de mensajes */
osMessageQueueId_t mid_MsgQueue_LCD;
 
 /*Inicializacion del sistema LCD*/
int Init_LCD (void) {
 
  tid_ThLCD = osThreadNew(ThLCD, NULL, NULL);
  if (tid_ThLCD == NULL) {
    return(-1);
  }
   mid_MsgQueue_LCD = osMessageQueueNew(16, sizeof(MSGQUEUE_LCD_t), NULL);


  return(0);
}

 // Hilo que recibe mensajes y llama a LCD_write
void ThLCD (void *argument) {
 
	SPIdrv_Init();
	Pin_Init();
	Reset_Signal();	
	
	MSGQUEUE_LCD_t msg;

	LCD_Init();
	
	LCD_Clean();


  while (1) {
		  // Esperar mensaje en la cola (timeout 100ms)
        if(osMessageQueueGet(mid_MsgQueue_LCD, &msg, NULL, 100) == osOK) {
            
            // Procesar reset completo
            if(msg.reset) {
                LCD_Clean();
            }
            
            // Procesar limpieza de línea específica
            if(msg.clean_line && (msg.linea == 1 || msg.linea == 2)) {
                LCD_CleanLine(msg.linea);
            }
						// Procesar escritura de texto
            if(msg.buffer[0] != '\0') {
                // Limpiar la línea antes de escribir si se solicita
                if(msg.clean_line) {
                    LCD_CleanLine(msg.linea);
                }
                
                // Escribir el texto en la línea correspondiente
                LCD_print(msg.buffer, msg.linea);
                LCD_update(); // Actualizar display después de escribir
            }
        }
  }
}


void Reset_Signal(){
	HAL_Delay(1);//Aseguramos que este 1ms a nivel alto para que le llegue el pulso de reinicio
	HAL_GPIO_WritePin(GPIOA,GPIO_PIN_6,GPIO_PIN_RESET);
	//Esperamos 2 ms (necesitamos 1) para que se reinicie
	HAL_Delay(2);
	HAL_GPIO_WritePin(GPIOA,GPIO_PIN_6,GPIO_PIN_SET);
	HAL_Delay(2);
}

void Pin_Init(){
	//Identifico y CONFIGURO los pines PA6,PD14,PF12 como RESET, CS y A0
	__HAL_RCC_GPIOF_CLK_ENABLE();
	__HAL_RCC_GPIOD_CLK_ENABLE();
	__HAL_RCC_GPIOA_CLK_ENABLE();
	
	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStruct.Pull = GPIO_PULLUP;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
	
	//PinA0
	GPIO_InitStruct.Pin = GPIO_PIN_13;
	HAL_GPIO_Init(GPIOF, &GPIO_InitStruct);
	
	//PinCS
	GPIO_InitStruct.Pin = GPIO_PIN_14;
	HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);
	
	//PinReset
	GPIO_InitStruct.Pin = GPIO_PIN_6;
	HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
	
	//Los ponemos a 1
	HAL_GPIO_WritePin(GPIOA,GPIO_PIN_6,GPIO_PIN_SET);//GPIO_PIN_RESET para clear el pin
	HAL_GPIO_WritePin(GPIOD,GPIO_PIN_14,GPIO_PIN_SET);
	HAL_GPIO_WritePin(GPIOF,GPIO_PIN_13,GPIO_PIN_SET);
}

void SPIdrv_Init(){
	//CONFIGURAR EL SPI
	
	//Inicializar el driver
	SPIdrv->Initialize(NULL);
	//Powerup el periferico SPI
	SPIdrv->PowerControl(ARM_POWER_FULL);
	//Configurar el SPI como Master, modo 8bits, 20000Kb/s
	SPIdrv->Control(ARM_SPI_MODE_MASTER | ARM_SPI_CPOL1_CPHA1 | ARM_SPI_MSB_LSB | ARM_SPI_DATA_BITS(8), 1000000);
	//Linea SS - Inactiva- high
	SPIdrv->Control(ARM_SPI_CONTROL_SS, ARM_SPI_SS_INACTIVE);
}

void LCD_wr_data(unsigned char data){
	HAL_GPIO_WritePin(GPIOD,GPIO_PIN_14,GPIO_PIN_RESET);
	HAL_GPIO_WritePin(GPIOF,GPIO_PIN_13,GPIO_PIN_SET);
	SPIdrv->Send(&data,sizeof(data));//Enviamos un puntero como primer argumento porque es un buffer.
	
	while(SPIdrv->GetStatus().busy){}
	
	HAL_GPIO_WritePin(GPIOD,GPIO_PIN_14,GPIO_PIN_SET);
}

void LCD_wr_cmd(unsigned char cmd){
	HAL_GPIO_WritePin(GPIOD,GPIO_PIN_14,GPIO_PIN_RESET);
	HAL_GPIO_WritePin(GPIOF,GPIO_PIN_13,GPIO_PIN_RESET);
	SPIdrv->Send(&cmd,sizeof(cmd));
	
	while(SPIdrv->GetStatus().busy){}
	
	HAL_GPIO_WritePin(GPIOD,GPIO_PIN_14,GPIO_PIN_SET);
}

void LCD_Init(){
	LCD_wr_cmd(0xAE);//Comando para apagar el display
	LCD_wr_cmd(0xA2);//Relacion Tensión polarización LCD a 1/9
	LCD_wr_cmd(0xA0);//Direccionamiento de la RAM de datos del display normal
	LCD_wr_cmd(0xC8);//scan en las salidas COM normal
	LCD_wr_cmd(0x22);//Relación resist interna a 2
	LCD_wr_cmd(0x2F);//Power On
	LCD_wr_cmd(0x40);//Display que empiece en la linea 0
	LCD_wr_cmd(0xAF);//Display On
	LCD_wr_cmd(0x81);//Contraste
	LCD_wr_cmd(0x17);//Valor de contraste 
	LCD_wr_cmd(0xA4);//Enseñar todos los puntos del display normal
	LCD_wr_cmd(0xA6);//LCD display normal
	}

void LCD_update(void){
		int i;
		LCD_wr_cmd(0x00);//4 bits de la parte baja de la direccion a 0
		LCD_wr_cmd(0x10);//4 bits de la parte baja de la direccion a 0
		LCD_wr_cmd(0xB0);//Pagina 0
		
		for(i=0;i<128;i++){
			LCD_wr_data(buffer[i]);
		}
		
		LCD_wr_cmd(0x00);
		LCD_wr_cmd(0x10);
		LCD_wr_cmd(0xB1);//Pagina 1
	 	
		for(i=128;i<256;i++){
			LCD_wr_data(buffer[i]);
		}
		LCD_wr_cmd(0x00);
		LCD_wr_cmd(0x10);
		LCD_wr_cmd(0xB2);//Pagina 2
		
		for(i=256;i<384;i++){
			LCD_wr_data(buffer[i]);
		}
		LCD_wr_cmd(0x00);
		LCD_wr_cmd(0x10);
		LCD_wr_cmd(0xB3);//Pagina 3
	
		for(i=384;i<512;i++){
			LCD_wr_data(buffer[i]);
		}
}

void symbolToLocalBuffer_L1(uint8_t symbol){
	
	uint8_t i, value1, value2;
	uint16_t offset=0;
	
	offset=25*(symbol - ' ');
	
	if (positionL1+Arial12x12[offset] >= 128){  
		positionL1 = 0;
	}
	
	for(i=0; i<12; i++){
		value1=Arial12x12[offset+i*2+1];
		value2=Arial12x12[offset+i*2+2];
		
		buffer[i+positionL1]=value1;
		buffer[i+128+positionL1]=value2;
	}
	positionL1=positionL1+Arial12x12[offset];
}
	void symbolToLocalBuffer_L2(uint8_t symbol){
	
	uint8_t i, value1, value2;
	uint16_t offset=0;
	
	offset=25*(symbol - ' ');
	
	if (positionL2+Arial12x12[offset] >= 128){  
		positionL2 = 0;
	}
	
	for(i=0; i<12; i++){
		value1=Arial12x12[offset+i*2+1];
		value2=Arial12x12[offset+i*2+2];
		
		buffer[i+positionL2+256]=value1;
		buffer[i+128+positionL2+256]=value2;
	}
	positionL2=positionL2+Arial12x12[offset];
}

void symbolToLocalBuffer(uint8_t line,uint8_t symbol){
	if(line == 1){
		symbolToLocalBuffer_L1(symbol);
	}else if (line ==2){
		symbolToLocalBuffer_L2(symbol);
	}
}

void LCD_print(const char* texto, uint8_t line){
		int i=0;
	positionL1=0;
	positionL2=256;
	
	if(line == 1){
		LCD_CleanLine(1);
	}else if(line == 2){
		LCD_CleanLine(2);
	}

	do{	
		if(line == 1){
			symbolToLocalBuffer_L1(texto[i]);
		}else if(line == 2){
			symbolToLocalBuffer_L2(texto[i]);
		}
		i++;
	}while(texto[i]!=NULL);

	LCD_update();
}

	
// Limpia completamente ambas líneas del display
void LCD_Clean(void) {
    uint16_t i;
    // Limpia toda la memoria buffer (512 bytes)
    for(i = 0; i < 512; i++) {
        buffer[i] = 0x00;
    }
    positionL1 = 0;
    positionL2 = 256;
    LCD_update();
}
// Limpia una línea específica (1 o 2)
void LCD_CleanLine(uint8_t line) {
    uint16_t i;
    uint16_t start, end;
    
    if(line == 1) {
        start = 0;
        end = 256;
        positionL1 = 0;
    } else if(line == 2) {
        start = 256;
        end = 512;
        positionL2 = 256;
    } else {
        return; // Línea no válida
    }
    
    for(i = start; i < end; i++) {
     buffer[i] = 0x00;
    }
    
    LCD_update();
}