*
 * stm32f446x_spi_driver.h
 *
 *  Created on: Nov 3, 2026
 *      Author: satya
 */

#ifndef INC_STM32F446X_SPI_DRIVER_H_
#define INC_STM32F446X_SPI_DRIVER_H_

#include "stm32f446x.h"

#define FLAG_RESET    0
#define FLAG_SET      1

// This is configuration structure for SPI
typedef struct {

	uint8_t SPI_DeviceMode;
	uint8_t SPI_SclkSpeed;
	uint8_t SPI_BusConfig;
	uint8_t SPI_DFF;
	uint8_t SPI_CPHA; // these are optional by default 0
	uint8_t SPI_CPOL;
	uint8_t SPI_SSM;

}SPI_Config_t;


// SPI peripheral handle structure
typedef struct{

// pointer to hold the base addr of SPIx peripheral
	SPI_RegDef_t *pSPIx;

// Struc variable to configure SPIx Peripheral
	SPI_Config_t SPI_Config;

}SPI_Handle_t;


//**************API's supported by this SPI_driver(fun definition for more info)********************

// 1.Peripheral Clock setup

void SPI_PeriClockControl(SPI_RegDef_t *pSPIx, uint8_t EnorDi); // Peripheral clk setup

// 2.Init and De-init

void SPI_Init(SPI_Handle_t *pSPIHandle); //Init and De-init
void SPI_DeInit(SPI_RegDef_t *pSPIx);// to releasr the peri

// 3. Data Send and Receive

void SPI_SendData(SPI_RegDef_t *pSPIx, uint8_t *pTxBuffer, uint32_t len);
void SPI_ReceiveData(SPI_RegDef_t *pSPIx, uint8_t *pRxBuffer, uint32_t len);

// 4. IRQ Configuration and ISR Handling

void SPI_IRQInterruptConfig(uint8_t IRQNumber, uint8_t EnorDi);// Interrupt Handling and config
void SPI_IRQPriorityConfig(uint8_t IRQNumber,uint8_t IRQPriority);
void SPI_IRQHandling(SPI_Handle_t *pSPIHandle);

// 5. EN and DIS SPI Peripheral
void SPI_PeripheralControl(SPI_RegDef_t *pSPIx, uint8_t EnorDi);

// 5. EN and DIS multimaster mode using SSI bit which affect MODF
void SPI_SSIConfig(SPI_RegDef_t *pSPIx, uint8_t EnorDi);

// 5. EN and DIS slave selection output using SSOE bit
void SPI_SSOEConfig(SPI_RegDef_t *pSPIx, uint8_t EnorDi);

// API to get Flag status from SR register
uint8_t SPI_GetFlagStatus(SPI_RegDef_t *pSPIx, uint8_t flag);

#endif /* INC_STM32F446X_SPI_DRIVER_H_ */
