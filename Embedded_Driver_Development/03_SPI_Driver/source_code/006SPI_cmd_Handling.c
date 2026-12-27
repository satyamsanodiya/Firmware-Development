/*
 * 006SPI_cmd_Handling.c
 *
 *  Created on: Dec 9, 2026
 *      Author: satya
 */


#include<stdio.h>
#include "stm32f446x.h"
#include<string.h>

#define LOW         0
#define BUTTON_PRESSED LOW

//macros for COMMAND code
#define CMD_LED_CONTROL      0x50
#define CMD_LED_READ         0x51
#define CMD_SENSOR_READ      0x52
#define CMD_PRINT            0x53
#define CMD_ID_READ          0x54

//macros for arduino pins
#define ANALOG_PIN0          0
#define ANALOG_PIN1          1
#define ANALOG_PIN2          2
#define ANALOG_PIN3          3
#define ANALOG_PIN4          4
#define ANALOG_PIN5          5

#define LED_PIN              9

#define LED_OFF              0
#define LED_ON               1

#define ACK                  0x20
#define NACK                 0x10

/*
 * PB14 --> SPI2_MISO
 * PB15 --> SPI2_MOSI
 * PB13 -> SPI2_SCLK
 * PB12 --> SPI2_NSS
 * ALT function mode : 5
 */
extern void initialise_monitor_handles(void);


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
		Spi_Pin.GPIO_PinConfig.GPIO_PinNumber = 14;
		GPIO_Init(&Spi_Pin);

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

uint8_t SPI_VerifyResponse(uint8_t ackbyte){
		//we got a response from slave
	if(ackbyte == ACK){
		//ack
		return 1;
	}else{
		return 0;
	}
}


int main(void){

	  uint8_t dummyWrite = 0xFF;
	  uint8_t dummyRead;
	initialise_monitor_handles();

	// printf must be end with \n in semihosting
	printf("Application is running\n");
	// for initiating the respose of slave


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

      // Send first CMD CMD_LED_CONTROL <pin no> <value>
      uint8_t cmd_code = CMD_LED_CONTROL;
      SPI_SendData(SPI2, &cmd_code, 1);

      // now do a dummyRead to clear garbage data byte and clear RXNE
      SPI_ReceiveData(SPI2, &dummyRead, 1);

      //now send the dummy data bit(1 byte) to get the response from slave(ack or nack)
      SPI_SendData(SPI2, &dummyWrite, 1);
      uint8_t ackbyte; // could be ack or nack
      uint8_t args[2];
      SPI_ReceiveData(SPI2, &ackbyte, 1);

      //now using verify fn to see whether we got the ack or not r
      if(SPI_VerifyResponse(ackbyte)){
    	  // now send CMD arguments value and pin num
    	  args[0] = LED_PIN;
    	  args[1] = LED_ON;
    	  SPI_SendData(SPI2,args, 2);

    	  // dummy read
    	  SPI_ReceiveData(SPI2,args,2);
    	  printf("COMMAND_LED_CTRL Executed\n");

      }
       // END of CMD_LED_CONTROL




      //2. CMD_SENSOR_READ <analog pin num>
      while(GPIO_ReadFromInputPin(GPIOC, GPIO_PIN_NO_13));

      //  Data Send after a dealy for avoiding debouncing
      delay();
      // Send first CMD CMD_SENSOR_READ <analog pin no>
           cmd_code = CMD_SENSOR_READ;
           SPI_SendData(SPI2, &cmd_code, 1);

           // now do a dummyRead to clear garbage data byte and clear RXNE
           SPI_ReceiveData(SPI2, &dummyRead, 1);

           //now send the dummy data bit(1 byte) to get the response from slave(ack or nack)
           SPI_SendData(SPI2, &dummyWrite, 1);

           uint8_t Sensor_Data;
           SPI_ReceiveData(SPI2, &ackbyte, 1);

           //now using verify fn to see whether we got the ack or not r
           if(SPI_VerifyResponse(ackbyte)){
         	  // now send CMD arguments value and pin num
        	   args[0] = ANALOG_PIN0;
         	  SPI_SendData(SPI2, args, 1);

              //DUMMY READ AFTER SENDING 1 BYTE OF DATA
              SPI_ReceiveData(SPI2, &dummyRead, 1);

              // TO GET SENSOR DATA DUMMY WRITE FOR 1 BYTE
              // but slave need some time for sensor data coversion ADC
              // asking for data immideatly can causes an error
              delay();
              SPI_SendData(SPI2, &dummyWrite, 1);

              // NOW READ SENSOR DATA FROM RXBUFFER
              SPI_ReceiveData(SPI2, &Sensor_Data, 1);
              printf("COMMAND_SENSOR_READ %d\n", Sensor_Data);

           }
           // END of CMD_SENSOR_READ




          //3. CMD_LED_READ <pin nomber>
          while(GPIO_ReadFromInputPin(GPIOC, GPIO_PIN_NO_13));

          //  Data Send after a dealy for avoiding debouncing
          delay();
          // Send first CMD CMD_LED_READ <pin no>
               cmd_code = CMD_LED_READ;
               SPI_SendData(SPI2, &cmd_code, 1);

               // now do a dummyRead to clear garbage data byte and clear RXNE
               SPI_ReceiveData(SPI2, &dummyRead, 1);

               //now send the dummy data bit(1 byte) to get the response from slave(ack or nack)
               SPI_SendData(SPI2, &dummyWrite, 1);

               uint8_t led_status;
               SPI_ReceiveData(SPI2, &ackbyte, 1);

               //now using verify fn to see whether we got the ack or not r
               if(SPI_VerifyResponse(ackbyte)){
             	  // now send CMD arguments value and pin num
            	   args[0] = LED_PIN;
             	  SPI_SendData(SPI2,args, 1);

                  //DUMMY READ AFTER SENDING 1 BYTE OF DATA
                  SPI_ReceiveData(SPI2, &dummyRead, 1);

                  // TO GET LED_PIN value, DUMMY WRITE FOR 1 BYTE
                  delay();
                  SPI_SendData(SPI2, &dummyWrite, 1);

                  // NOW READ SENSOR DATA FROM RXBUFFER
                  SPI_ReceiveData(SPI2, &led_status, 1);
                  printf("COMMAND_READ_LED %d\n",led_status);


               }
               // END of CMD_LED_READ




              //3. CMD_PRINT <len><messsage>
              while(GPIO_ReadFromInputPin(GPIOC, GPIO_PIN_NO_13));

              //  Data Send after a dealy for avoiding debouncing
              delay();
              // Send first . CMD_PRINT <len><messsage>
                   cmd_code = CMD_PRINT;
                   SPI_SendData(SPI2, &cmd_code, 1);

                   // now do a dummyRead to clear garbage data byte and clear RXNE
                   SPI_ReceiveData(SPI2, &dummyRead, 1);

                   //now send the dummy data bit(1 byte) to get the response from slave(ack or nack)
                   SPI_SendData(SPI2, &dummyWrite, 1);
                   SPI_ReceiveData(SPI2, &ackbyte, 1);

                   //now using verify fn to see whether we got the ack or not r
                   if(SPI_VerifyResponse(ackbyte))
                   {
                       char usr_msg[] = "Hello arduino im stm";

                       // 1. Send message length (1 byte)
                       args[0] = strlen(usr_msg);
                       SPI_SendData(SPI2, args, 1);
                       SPI_ReceiveData(SPI2, &dummyRead, 1); // clear RXNE

                       // now we are going to send actual data and read each incoming byte to avoid OVR
                       for(uint8_t i=0; i< args[0] ; i++ ){

                    	   SPI_SendData(SPI2, (uint8_t *)&usr_msg[i], 1);
                    	   SPI_ReceiveData(SPI2, &dummyRead, 1);

                       }
                       printf("COMMAND_PRINT Executed\n");
                   }
                   // END OF CMD_PRINT



                   //now for CMD_ID_READ
                   while(GPIO_ReadFromInputPin(GPIOC, GPIO_PIN_NO_13));

                   //  Data Send after a dealy for avoiding debouncing
                   delay();
                   // Send first . CMD_PRINT <len><messsage>
                        cmd_code = CMD_ID_READ;
                        SPI_SendData(SPI2, &cmd_code, 1);

                        // now do a dummyRead to clear garbage data byte and clear RXNE
                        SPI_ReceiveData(SPI2, &dummyRead, 1);

                        //now send the dummy data bit(1 byte) to get the response from slave(ack or nack)
                        SPI_SendData(SPI2, &dummyWrite, 1);
                        SPI_ReceiveData(SPI2, &ackbyte, 1);

                        //now using verify fn to see whether we got the ack or not r
                        if(SPI_VerifyResponse(ackbyte))
                        {
                            uint8_t id[11]; // 11 byte id of slave device

                            // here we need to send 1 byte dummydata to get 1 byte of 11bit id
                            for(uint32_t i=0; i<11; i++ ){

                            	SPI_SendData(SPI2, &dummyWrite, 1);
                            	//just after we would get 1 byte of id in RxBuffer
                            	SPI_ReceiveData(SPI2, &id[i], 1);
                            }
                            id[10]='\0'; //termination of string
                            printf("COMMAND_ID_READ %s \n", id);


                           }

                        // END OF CMD_ID_READ



         // but before disabling  we needs to confirm that all data has transferred
      while(SPI_GetFlagStatus(SPI2, SPI_SR_BSY)){
    	  // hang untill flag reset then only dis peri
      }

	  SPI_PeripheralControl(SPI2, DISABLE);
}
}
