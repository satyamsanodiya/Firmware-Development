/*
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

// Possiable states of SPI application
#define SPI_IS_READY       0
#define SPI_BUSY_IN_TX     1
#define SPI_BUSY_IN_RX     2

// Possiable SPI application Events
#define SPI_EVENT_TX_CMPLT       1
#define SPI_EVENT_RX_CMPLT       2
#define SPI_EVENT_OVR_ERR        3
#define SPI_EVENT_CRC_ERR        4   // not implemented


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

// same extra pointers which are going to reuse
	uint8_t *pTxBuffer; // to store the app. tx buffer addr
	uint8_t *pRxBuffer; // to store the app. Rx buffer addr
	uint32_t Txlen;    // to store Tx data length in byte
	uint32_t Rxlen;    // to store Rx data length in byte
	uint8_t TxState;   // to store the state of Tx
	uint8_t RxState;   // to store the state of Rx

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

// 5. Data Send and Receive using SPI_Interrupt

uint8_t SPI_SendDataWithInterrupt(SPI_Handle_t *pSPIHandle, uint8_t *pTxBuffer, uint32_t len);
uint8_t SPI_ReceiveDataWithInterrupt(SPI_Handle_t *pSPIHandle, uint8_t *pRxBuffer, uint32_t len);

// 6. EN and DIS SPI Peripheral

void SPI_PeripheralControl(SPI_RegDef_t *pSPIx, uint8_t EnorDi);

// 7. EN and DIS multimaster mode using SSI bit which affect MODF

void SPI_SSIConfig(SPI_RegDef_t *pSPIx, uint8_t EnorDi);

// 8. EN and DIS slave selection output using SSOE bit

void SPI_SSOEConfig(SPI_RegDef_t *pSPIx, uint8_t EnorDi);

// 9.API to get Flag status from SR register

uint8_t SPI_GetFlagStatus(SPI_RegDef_t *pSPIx, uint8_t flag);


/*
 * 10. For app to handle the events
 */

void SPI_Clear_OVRFlag(SPI_RegDef_t *pSPI);
void SPI_Close_Reception(SPI_Handle_t *pSPIHandle);
void SPI_Close_Transmission(SPI_Handle_t *pSPIHandle);


/*
 *  For application Event callback
 */

void SPI_ApplicationEventCallback(SPI_Handle_t *pSPIHandle,uint8_t AppEvent);


#endif /* INC_STM32F446X_SPI_DRIVER_H_ */

uint8_t SPI_GetFlagStatus(SPI_RegDef_t *pSPIx, uint8_t flag);

#endif /* INC_STM32F446X_SPI_DRIVER_H_ */
