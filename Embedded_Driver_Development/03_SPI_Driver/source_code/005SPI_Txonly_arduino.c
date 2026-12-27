/*
 * 005SPI_Txonly_arduino.c
 *
 *  Created on: Dec 8, 2026
 *      Author: satya
 */



#include "stm32f446x.h"
#include<string.h>

#define LOW         0
#define BUTTON_PRESSED LOW

void delay(void){

	for(uint32_t i=0; i<500000; i++){

	}
}

void SPI2_GpioInit(void){

	//First configure GPIO pins for their AF as SPI2
		GPIO_Handle_t Spi_Pin;
		Spi_Pin.pGPIOx = GPIOB;
		Spi_Pin.GPIO_PinConfig.GPIO_PinMode = GPIO_MODE_ALTFN;
		Spi_Pin.GPIO_PinConfig.GPIO_PinAltFunMode = AF5;
		Spi_Pin.GPIO_PinConfig.GPIO_PinOPTType = GPIO_OP_TYPE_PP;
		Spi_Pin.GPIO_PinConfig.GPIO_PinPuPdControl = GPIO_NO_PUPD;
		Spi_Pin.GPIO_PinConfig.GPIO_PinSpeed =GPIO_SPEED_FAST;

		// Before initilization enable clock for GPIOB/ already did in GPIO_Init fn
		//GPIO_PeriClockControl(GPIOB, ENABLE);

		//let configure for SPI2_NSS
		Spi_Pin.GPIO_PinConfig.GPIO_PinNumber = 12;
		GPIO_Init(&Spi_Pin);
		//let configure for SPI2_SCK
		Spi_Pin.GPIO_PinConfig.GPIO_PinNumber = 13;
		GPIO_Init(&Spi_Pin);
		//let configure for SPI2_MISO
		//Spi_Pin.GPIO_PinConfig.GPIO_PinNumber = 14;
		//GPIO_Init(&Spi_Pin);
		//let configure for SPI2_MOSI
		Spi_Pin.GPIO_PinConfig.GPIO_PinNumber = 15;
		GPIO_Init(&Spi_Pin);

}

void SPI2_Init(void){

	 // setup the peripheral
		SPI_Handle_t SPI_test;

		SPI_test.pSPIx = SPI2;
		SPI_test.SPI_Config.SPI_DeviceMode = SPI_DEVICE_MODE_MASTER;
		SPI_test.SPI_Config.SPI_BusConfig  = SPI_BUS_CONFIG_FD;
		SPI_test.SPI_Config.SPI_SclkSpeed  = SPI_SCLK_SPEED_DIV8; // we need 2mhz
		SPI_test.SPI_Config.SPI_CPOL       = SPI_SCLK_IDLE_LOW;
		SPI_test.SPI_Config.SPI_CPHA       = SPI_SCLK_FIRST_EDGE_CAP;
		SPI_test.SPI_Config.SPI_DFF        = SPI_EIGTH_BIT_DFF;
		SPI_test.SPI_Config.SPI_SSM        = SPI_SSM_DISABLE;

	// 2.Init and De-init

	    SPI_Init(&SPI_test); //Init and De-init


}

void GPIOBtnInit(void){

	  GPIO_Handle_t GpioBtn;
	 // now setup for user button
	  GpioBtn.pGPIOx = GPIOC; // Select GPIO C for config
	  GpioBtn.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_NO_13;
	  GpioBtn.GPIO_PinConfig.GPIO_PinMode   = GPIO_MODE_IN;
	  GpioBtn.GPIO_PinConfig.GPIO_PinSpeed  = GPIO_SPEED_FAST;
	  GpioBtn.GPIO_PinConfig.GPIO_PinPuPdControl = GPIO_NO_PUPD; // press GND

	  GPIO_Init(&GpioBtn);

}

int main(void){

	// send HELLO WORLD
	char TxBuffer[] = "Hello World";

	// configure gpio's for SPI2
	   SPI2_GpioInit();

	// configure user button
	   GPIOBtnInit();

	// Now using API, configure and send the data
	   SPI2_Init();

	// To make NSS signal high using SSI (before enabling SPI) only in SSM mode
	 //  SPI_SSIConfig(SPI2, ENABLE);

	/* Now making SSOE bit high before enabling prtipheral
	 * that will allow NSS bit to produce output and
	 * automaticlly become LOW when SPE = 1
	 */
	   SPI_SSOEConfig(SPI2, ENABLE);

while(1){

	  while(GPIO_ReadFromInputPin(GPIOC, GPIO_PIN_NO_13));

	  // 3. Data Send after a dealy for avoiding debouncing
      delay();

      // 5. EN and DIS SPI Peripheral
      SPI_PeripheralControl(SPI2, ENABLE);

      // before sending data we need to inform length info to slave
      uint8_t datalen = strlen(TxBuffer);
      SPI_SendData(SPI2, &datalen, 1);

      SPI_SendData(SPI2,(uint8_t *) TxBuffer, strlen(TxBuffer));

	// 5. EN and DIS SPI Peripheral
     // but before disabling  we needs to confirm that all data has transferred
      while(SPI_GetFlagStatus(SPI2, SPI_SR_BSY)){
    	  // hang untill flag reset then only dis peri
      }

	  SPI_PeripheralControl(SPI2, DISABLE);
}
}
