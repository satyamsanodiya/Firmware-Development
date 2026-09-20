#include "stm32f446x.h"
#include "stm32f446x_gpio_driver.h"

#define LOW            0
#define BUTTON_PRESSED LOW

void delay(void){
	// software delay
	for(uint32_t i=0; i < 500000/2; i++);

}
int main(void){

  GPIO_Handle_t GpioLed, GpioBtn;
  GpioLed.pGPIOx = GPIOA; // Select GPIO A for config
  GpioLed.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_NO_5;
  GpioLed.GPIO_PinConfig.GPIO_PinMode   = GPIO_MODE_OUT;
  GpioLed.GPIO_PinConfig.GPIO_PinSpeed  = GPIO_SPEED_FAST;
  GpioLed.GPIO_PinConfig.GPIO_PinOPTType     = GPIO_OP_TYPE_PP;
  GpioLed.GPIO_PinConfig.GPIO_PinPuPdControl = GPIO_NO_PUPD;

  // now setup for user button
  GpioBtn.pGPIOx = GPIOC; // Select GPIO C for config
  GpioBtn.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_NO_13;
  GpioBtn.GPIO_PinConfig.GPIO_PinMode   = GPIO_MODE_IN;
  GpioBtn.GPIO_PinConfig.GPIO_PinSpeed  = GPIO_SPEED_FAST;
  GpioBtn.GPIO_PinConfig.GPIO_PinPuPdControl = GPIO_NO_PUPD;

  //Before initilization Clock must be On for that peripheral
  GPIO_PeriClockControl(GPIOA, ENABLE);
  GPIO_PeriClockControl(GPIOC, ENABLE);
  //Now to actual implementation for the register
  GPIO_Init(&GpioLed);
  GPIO_Init(&GpioBtn);

  //Now toggle Pin if button is pressed
  while(1){
         if(GPIO_ReadFromInputPin(GPIOC, GPIO_PIN_NO_13) == BUTTON_PRESSED){
        	 //To avoid button debouncing we need some delay
        	 delay();
        	 //when button is pressed
        	 GPIO_ToggleOutputPin(GPIOA, GPIO_PIN_NO_5);
         }

  }

}
