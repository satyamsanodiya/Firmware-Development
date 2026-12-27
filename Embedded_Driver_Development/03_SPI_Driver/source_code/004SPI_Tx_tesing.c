/*
 * 004SPI_Tx_tesing.c
 *
 *  Created on: Nov 11, 2026
 *      Author: satya
 */

#include "stm32f446x.h"
#include<string.h>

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
	// 	Spi_Pin.GPIO_PinConfig.GPIO_PinNumber = 14;
		//GPIO_Init(&Spi_Pin);
		//let configure for SPI2_MOSI
		Spi_Pin.GPIO_PinConfig.GPIO_PinNumber = 15;
		GPIO_Init(&Spi_Pin);

}

void SPI2_Init(void){

	 // setup the peripheral
		SPI_Handle_t SPI_test;

		SPI_test.pSPIx = SPI2;
		SPI_test.SPI_Config.SPI_BusConfig = SPI_BUS_CONFIG_FD;
		SPI_test.SPI_Config.SPI_DeviceMode = SPI_DEVICE_MODE_MASTER;
		SPI_test.SPI_Config.SPI_SclkSpeed  = SPI_SCLK_SPEED_DIV8;
		SPI_test.SPI_Config.SPI_CPOL       = SPI_SCLK_IDLE_HIGH;
		SPI_test.SPI_Config.SPI_CPHA       = SPI_SCLK_FIRST_EDGE_CAP;
		SPI_test.SPI_Config.SPI_DFF        = SPI_EIGTH_BIT_DFF;
		SPI_test.SPI_Config.SPI_SSM        = SPI_SSM_ENABLE;

	// 2.Init and De-init

	    SPI_Init(&SPI_test); //Init and De-init


}
int main(void){

	// send HELLO WORLD
	char TxBuffer[] = "Hello World";

	// configure gpio's for SPI2
	SPI2_GpioInit();

	// Now using API, configure and send the data
	SPI2_Init();

	// To make NSS signal high using SSI (before enabling SPI)
	SPI_SSIConfig(SPI2, ENABLE);

	// 5. EN and DIS SPI Peripheral
	SPI_PeripheralControl(SPI2, ENABLE);

	// 3. Data Send and Receive

	SPI_SendData(SPI2,(uint8_t *) TxBuffer, strlen(TxBuffer));

	// now to check SPI is busy or not
	while(SPI_GetFlagStatus(SPI2, SPI_SR_BSY)){
		// hang untill flag reset then only dis peri
	}

	//  SPI_PeripheralControl(SPI2, DISABLE);
	//Disable the SPI2 peripheral
	SPI_PeripheralControl(SPI2,DISABLE);


	while(1); //hang

      return 0;

}
