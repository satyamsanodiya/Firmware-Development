/*
 * 004I2C_Tx_tesing.c
 *
 *  Created on: Nov 11, 2026
 *      Author: satya
 */

#include "stm32f446x.h"
#include<string.h>

I2C_Handle_t I2C1Handle;

#define SLAVE_ADDR   	(uint8_t)0x54
#define MSTR_ADDR       (uint8_t)0x56

#define LOW            0
#define BUTTON_PRESSED LOW


void delay(void){
	// software delay
	for(uint32_t i=0; i < 500000/2; i++);

}

void I2C1_GpioInit(void){

	//First configure GPIO pins for their AF as I2C1
	GPIO_Handle_t i2c_Pin;
	i2c_Pin.pGPIOx = GPIOB;
	i2c_Pin.GPIO_PinConfig.GPIO_PinMode = GPIO_MODE_ALTFN;
	i2c_Pin.GPIO_PinConfig.GPIO_PinAltFunMode = AF4;
	i2c_Pin.GPIO_PinConfig.GPIO_PinOPTType = GPIO_OP_TYPE_OD; // I2C output type must be open drain
	i2c_Pin.GPIO_PinConfig.GPIO_PinPuPdControl = GPIO_PIN_PU; // internal pull can activate
	i2c_Pin.GPIO_PinConfig.GPIO_PinSpeed =GPIO_SPEED_FAST;

	// Before initilization enable clock for GPIOB/ already did in GPIO_Init fn
	//GPIO_PeriClockControl(GPIOB, ENABLE);

	//let configure for I2C1_SDA
	i2c_Pin.GPIO_PinConfig.GPIO_PinNumber = 7;
	GPIO_Init(&i2c_Pin);
	//let configure for I2C1_SCL
	i2c_Pin.GPIO_PinConfig.GPIO_PinNumber = 6;
	GPIO_Init(&i2c_Pin);

}

void I2C_BtnInit(void){
	GPIO_Handle_t GpioBtn;

	// now setup for user button
	GpioBtn.pGPIOx = GPIOC; // Select GPIO C for config
	GpioBtn.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_NO_13;
	GpioBtn.GPIO_PinConfig.GPIO_PinMode   = GPIO_MODE_IN;
	GpioBtn.GPIO_PinConfig.GPIO_PinSpeed  = GPIO_SPEED_FAST;
	GpioBtn.GPIO_PinConfig.GPIO_PinPuPdControl = GPIO_NO_PUPD;

	//Before initilization Clock must be On for that peripheral
	//GPIO_PeriClockControl(GPIOC, ENABLE);
	//Now to actual implementation for the register
	GPIO_Init(&GpioBtn);
}



void I2C1_Init(void){

	// setup the peripheral

	I2C1Handle.pI2Cx = I2C1;
	I2C1Handle.I2C_Config.I2C_ACKControl = I2C_ACK_ENABLE;
	I2C1Handle.I2C_Config.I2C_DeviceAddress = MSTR_ADDR; // 7bit device address
	I2C1Handle.I2C_Config.I2C_SCLSpeed  = I2C_SCL_SPEED_SM;
	I2C1Handle.I2C_Config.I2C_FMDutyCycle = I2C_FM_DUTY_2; //Only configurable in Fast mode
	// 2.Init and De-init

	I2C_Init(&I2C1Handle); //Init and De-init


}

int main(void){

	uint8_t message[] = " I2C testing first\n";
    // user button init
	I2C_BtnInit();

	// I2C GPIO configuration
	I2C1_GpioInit();

	// I2C Peripheral Configuration
	I2C1_Init();

	// Enable I2C peripheral
	I2C_PeripheralControl(I2C1, ENABLE);

	// Enable acking again after PE = 1
	//I2C_ManageACK(I2C1, ENABLE);

	while(1){

		if(GPIO_ReadFromInputPin(GPIOC, GPIO_PIN_NO_13) == BUTTON_PRESSED){
			//To avoid button debouncing we need some delay
			delay();
			//when button is pressed
			I2C_MasterSendData(&I2C1Handle,message,strlen((char*)message),SLAVE_ADDR);
		}

	}

}
