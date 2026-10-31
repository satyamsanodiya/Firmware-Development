
#include<string.h> // for memset fn
#include "stm32f446x.h"
#include "stm32f446x_gpio_driver.h"

#define LOW            0
#define BUTTON_PRESSED LOW

void delay(void){
	// software delay around 200ms if 16Mhz crystal is used
	for(uint32_t i=0; i < 500000/2; i++);

}
int main(void){

  GPIO_Handle_t GpioLed, GpioBtn;
  //Clearing the structure before using for local variable
  memset(&GpioLed,0,sizeof(GpioLed));
  memset(&GpioBtn,0,sizeof(GpioLed));

  GpioLed.pGPIOx = GPIOA; // Select GPIO A for config
  GpioLed.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_NO_4;
  GpioLed.GPIO_PinConfig.GPIO_PinMode   = GPIO_MODE_OUT;
  GpioLed.GPIO_PinConfig.GPIO_PinSpeed  = GPIO_SPEED_LOW;
  GpioLed.GPIO_PinConfig.GPIO_PinOPTType     = GPIO_OP_TYPE_PP;
  GpioLed.GPIO_PinConfig.GPIO_PinPuPdControl = GPIO_NO_PUPD;

  // now setup for user button
  GpioBtn.pGPIOx = GPIOC; // Select GPIO C for config
  GpioBtn.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_NO_13;
  GpioBtn.GPIO_PinConfig.GPIO_PinMode   = GPIO_MODE_IT_FT;
  GpioBtn.GPIO_PinConfig.GPIO_PinSpeed  = GPIO_SPEED_FAST;
  GpioBtn.GPIO_PinConfig.GPIO_PinPuPdControl = GPIO_NO_PUPD;

  //Before initilization Clock must be On for that peripheral
  GPIO_PeriClockControl(GPIOA, ENABLE);
  GPIO_PeriClockControl(GPIOC, ENABLE);
  //Now to actual implementation for the register
  GPIO_Init(&GpioLed);
  GPIO_Init(&GpioBtn);

  //Now configure GPIO IRQ and set the priority (optional)
  GPIO_IRQPriorityConfig(IRQ_NO_EXTI15_10, IRQ_NVIC_PRIO15);
  GPIO_IRQInterruptConfig(IRQ_NO_EXTI15_10, ENABLE);


  while(1);

  }

//Now implementing ISR for EXTI 13
void EXTI15_10_IRQHandler(void){

     //to remove button debouncing
	 delay();// 200ms delay

	//calling IRQ handler driver API to handle interrupt automatically
	GPIO_IRQHandling(GPIO_PIN_NO_13);

	//now after trigger INTT we wannna toggle the led at pin GPIOA 4
	GPIO_ToggleOutputPin(GPIOA, GPIO_PIN_NO_4);

}
