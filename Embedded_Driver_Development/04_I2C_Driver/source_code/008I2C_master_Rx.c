/*
 * 008I2C_master_Rx.c
 *
 *  Created on: Dec 26, 2026
 *      Author: satya
 */



#include "stm32f446x.h"
#include<string.h>
#include<stdio.h>

I2C_Handle_t I2C1Handle;
extern void initialise_monitor_handles(void);


#define SLAVE_ADDR   	(uint8_t)0x54
#define MSTR_ADDR       (uint8_t)0x56

#define CMD_LENGTH      (uint8_t)0x50
#define CMD_DATA        (uint8_t)0x51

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



	uint8_t cmd_length = CMD_LENGTH;
	uint8_t cmd_data = CMD_DATA;

	uint8_t Rxbuffer[32]; // in i2c one trasaction can be upto 32 byte not more then that
	uint8_t length;
	initialise_monitor_handles();

	// I2C GPIO configuration
	I2C1_GpioInit();

	// User btn Configuration'
	I2C_BtnInit();

	// I2C Peripheral Configuration
	I2C1_Init();

	// Enable I2C peripheral
	I2C_PeripheralControl(I2C1, ENABLE);

	// Enable acking again after PE = 1
	//I2C_ManageACK(I2C1, ENABLE);

	while(1){

		//wait untill button is not presssd
		while(!(GPIO_ReadFromInputPin(GPIOC, GPIO_PIN_NO_13) == BUTTON_PRESSED));

		delay();

		// First we need length of data we are gonna receive
		// for that we are going to send length cmd to slave
		I2C_MasterSendData(&I2C1Handle, &cmd_length, 1, SLAVE_ADDR);
		printf("CMD FOR LENGTH IS SEND \n");

		//delay(); // give time to load length

		I2C_MasterReceiveData(&I2C1Handle, &length , 1, SLAVE_ADDR);
		printf("length of data is %d\n",length);

		// Now master send cmd for read all data
		I2C_MasterSendData(&I2C1Handle, &cmd_data, 1, SLAVE_ADDR);
		printf("CMD FOR DATA IS SEND \n");

		//delay();
		// Now receive data of len = length
		I2C_MasterReceiveData(&I2C1Handle, Rxbuffer , length, SLAVE_ADDR);

		Rxbuffer[length] = '\0';
		printf("Received data: %s\n", Rxbuffer);



		}

}
