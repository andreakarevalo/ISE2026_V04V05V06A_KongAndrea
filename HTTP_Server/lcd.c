#include "Driver_SPI.h"
#include "Arial12x12.h"
#include "lcd.h"

static void SPI_Init(void);
static void GPIO_init_Reset(void);
static void GPIO_init_CS(void);
static void GPIO_init_A0(void);
//static void LCD_reset(void);
 void LCD_clear1(void);
 void LCD_clear2(void);


/* Funciones*/
void LCD_wr_data(unsigned char data);
void LCD_wr_cmd(unsigned char cmd);

//void LCD_init(void);
//void LCD_update(void);

void symbolToLocalBuffer_L1(uint8_t symbol);
void symbolToLocalBuffer_L2(uint8_t symbol);
//void symbolToLocalBuffer(uint8_t line,uint8_t symbol);

  //Variables globales
	 unsigned char buffer[512];
	 
	 extern ARM_DRIVER_SPI Driver_SPI1;
   ARM_DRIVER_SPI* SPIdrv = &Driver_SPI1;
   
	
	// Variables locales 
static GPIO_InitTypeDef GPIO_InitStruct;
static  uint16_t positionL1= 0;
static  uint16_t positionL2 = 0;
	
	/* Funcion para inicializar y configurar SPI*/
	void SPI_Init(void){
		/* Initialize the SPI driver*/
		SPIdrv ->Initialize(NULL);	//Preparamos el SPI, Null porque de momento no tenemos ninguna CallBack
		/* Power up the SPI peripheral*/
		SPIdrv ->PowerControl(ARM_POWER_FULL);	//Encendemos el SPI
		/* Configure the SPI to Master, 8-bit mode */
		SPIdrv ->Control(ARM_SPI_MODE_MASTER | ARM_SPI_CPOL1_CPHA1 | ARM_SPI_MSB_LSB | ARM_SPI_DATA_BITS(8), 1000000);
	}
	
	/* Funcion para inicializar pin de reset*/
	void GPIO_init_Reset(void){
		__HAL_RCC_GPIOA_CLK_ENABLE();
		GPIO_InitStruct.Pin = GPIO_PIN_6;
		GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
		HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
	}
	
	/* Funcion para inicializar pin de CS*/
	void GPIO_init_CS(void){
		__HAL_RCC_GPIOD_CLK_ENABLE();
		GPIO_InitStruct.Pin = GPIO_PIN_14;
		GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
		HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);
	}
	
	/* Funcion para inicializar pin de A0*/
	void GPIO_init_A0(void){
		__HAL_RCC_GPIOF_CLK_ENABLE();
		GPIO_InitStruct.Pin = GPIO_PIN_13;
		GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
		HAL_GPIO_Init(GPIOF, &GPIO_InitStruct);
		HAL_GPIO_WritePin(GPIOF, GPIO_PIN_13, GPIO_PIN_SET);
	}
	
	/* Funcion para la inicializacion del LCD*/
	void LCD_reset(void){
		SPI_Init();
		GPIO_init_Reset();
		GPIO_init_CS();
		GPIO_init_A0();
		HAL_GPIO_WritePin(GPIOF, GPIO_PIN_13, 1);
	  HAL_GPIO_WritePin(GPIOD, GPIO_PIN_14, 1);
	  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_6, 1);

	  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_6, GPIO_PIN_RESET);
	  HAL_Delay(1);//Espera de 1ms
	  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_6, GPIO_PIN_SET);
	  HAL_Delay(1); //Espera de 1ms
	}
	
	/*********** Apartado 2*********/
	/* Funcion que escribe un dato en el LCD */
	void LCD_wr_data(unsigned char data){
		// Seleccionar CS = 0
		HAL_GPIO_WritePin(GPIOD, GPIO_PIN_14, GPIO_PIN_RESET);
		// Seleccionar A0 = 1
		HAL_GPIO_WritePin(GPIOF, GPIO_PIN_13, GPIO_PIN_SET);
		// Escribir un dato (data) usando la funcion SPIDrv->send(..);
		SPIdrv -> Send(&data, sizeof(data));
		// Esperar a que se libere el bus SPI
		while(SPIdrv->GetStatus().busy);
		// Seleccionar CS = 1
		HAL_GPIO_WritePin(GPIOD, GPIO_PIN_14, GPIO_PIN_SET);
	}
	
	/* Funcion que escribe un comando en el LCD*/
	void LCD_wr_cmd(unsigned char cmd){
		// Seleccionar CS = 0;
		HAL_GPIO_WritePin(GPIOD, GPIO_PIN_14, GPIO_PIN_RESET);
		// Seleccionar A0 = 0;
		HAL_GPIO_WritePin(GPIOF, GPIO_PIN_13, GPIO_PIN_RESET);
		// Escribir un comando (cmd) usando la funcion SPIDriv -> Send(..);
		SPIdrv -> Send(&cmd, sizeof(cmd));
		// Esperar a que se libere el bus SPI
		while(SPIdrv->GetStatus().busy);
		// Seleccionar CS = 1;
		HAL_GPIO_WritePin(GPIOD, GPIO_PIN_14, GPIO_PIN_SET);
	}
	
	
	/*********** Apartado 3*********/
	
	void LCD_init(void){
		LCD_wr_cmd(0xAE);	//Display off
		LCD_wr_cmd(0xA2);	//Fija el valor de la relacion de la tension de polarizacion del LCD a 1/9
		LCD_wr_cmd(0xA0); //El direccionamiento de la RAM de datos del display es normal
		LCD_wr_cmd(0xC8); //El scan en las salidas COM es el normal
		LCD_wr_cmd(0x22); //Fija a relacion de resistencias internas a 2
		LCD_wr_cmd(0x2F); //Power on
		LCD_wr_cmd(0x40); //Display comienza en la linea 0
		LCD_wr_cmd(0xAF); //Display ON
		LCD_wr_cmd(0x81); //Contraste
		LCD_wr_cmd(0x0F);	//Valor Contraste
		LCD_wr_cmd(0xA4);	//Display all points normal
		LCD_wr_cmd(0xA6); //LCD Display normal
	}
	
	/*********** Apartado 4*********/
	void LCD_update(void){
		int i;
		LCD_wr_cmd(0x00);		//4 bits de la parte baja de la direccion a 0
		LCD_wr_cmd(0x10);		//4 bits de la parte alta de la direccion a 0
		LCD_wr_cmd(0xB0);		//Pagina 0
		
		for(i=0;i<128;i++){
			LCD_wr_data(buffer[i]);
		}
		
		LCD_wr_cmd(0x00);		//4 bits de la parte baja de la direccion a 0
		LCD_wr_cmd(0x10);		//4 bits de la parte alta de la direccion a 0
		LCD_wr_cmd(0xB1);		//Pagina 1
		
		for(i=128;i<256;i++){
			LCD_wr_data(buffer[i]);
		}
		
		LCD_wr_cmd(0x00);		//4 bits de la parte baja de la direccion a 0
		LCD_wr_cmd(0x10);		//4 bits de la parte alta de la direccion a 0
		LCD_wr_cmd(0xB2);		//Pagina 2
		
		for(i=256;i<384;i++){
			LCD_wr_data(buffer[i]);
		}
		
		LCD_wr_cmd(0x00);		//4 bits de la parte baja de la direccion a 0
		LCD_wr_cmd(0x10);		//4 bits de la parte alta de la direccion a 0
		LCD_wr_cmd(0xB3);		//Pagina 3
		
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
	
	void LCD_print(const char* texto, char line){
		int i=0;
	positionL1=0;
	positionL2=256;
	
	if(line == 1){
		LCD_clear1();
	}else if(line == 2){
		LCD_clear2();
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
	void LCD_clear1(){
	 uint16_t i;
	 for(int i=0;i<256;i++){
		 buffer[i]=0x00;
	 }
	 LCD_update();
	}
	void LCD_clear2(){
		uint16_t i;
		for(int i=256;i<512;i++){
		buffer[i]=0x00;
	  }
	 LCD_update();
	}
	
