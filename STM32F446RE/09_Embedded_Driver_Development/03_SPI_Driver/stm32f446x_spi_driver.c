/*
 * stm32f446x_spi_driver.c
 *
 *  Created on: Nov 3, 2026
 *      Author: satya
 */


#include "stm32f446x_SPI_driver.h"

// APIs or Functions supported by SPI_Driver


/**************************************************************************
 * @fn          - SPI_PeriClockControl
 *
 * @brief       - Enables or disables the peripheral clock for the
 *                specified SPI peripheral using the RCC registers.
 *
 * @param[in]   - pSPIx: Base address of the SPI peripheral (SPI1, SPI2,
 *                SPI3, etc.).
 *
 * @param[in]   - EnorDi: ENABLE or DISABLE macro to control the
 *                peripheral clock.
 *
 * @return      - none
 *
 * @Note        - The SPI peripheral clock must be enabled before
 *                accessing or configuring its registers.
 *                SPI1 and SPI4 are connected to APB2, whereas
 *                SPI2 and SPI3 are connected to APB1.
 *
 **************************************************************************/

// 1.Peripheral Clock setup

void SPI_PeriClockControl(SPI_RegDef_t *pSPIx, uint8_t EnorDi) // Peripheral clk setup
{
	 if(EnorDi == ENABLE)
		    {
		        if(pSPIx == SPI1)
		        {
		            SPI1_PCLK_EN();
		        }
		        else if(pSPIx == SPI2)
		        {
		            SPI2_PCLK_EN();
		        }
		        else if(pSPIx == SPI3)
		        {
		            SPI3_PCLK_EN();
		        }
		        else if(pSPIx == SPI4)
		        {
		            SPI4_PCLK_EN();
		        }

		    }
		    else
		    {
		        // Disable SPI peripheral clock
		        if(pSPIx == SPI1)
		        {
		            SPI1_PCLK_DI();
		        }
		        else if(pSPIx == SPI2)
		        {
		            SPI2_PCLK_DI();
		        }
		        else if(pSPIx == SPI3)
		        {
		            SPI3_PCLK_DI();
		        }
		        else if(pSPIx == SPI4)
		        {
		            SPI4_PCLK_DI();
		        }

		    }
}
/**************************************************************************
 * @fn          - SPI_Init
 *
 * @brief       - Initializes and configures the specified SPI peripheral
 *                according to the configuration parameters provided
 *                through the SPI handle structure.
 *
 * @param[in]   - pSPIHandle: Pointer to the SPI handle structure
 *                containing the SPI peripheral address and its
 *                configuration parameters.
 *
 * @return      - none
 *
 * @Note        - The SPI peripheral clock must be enabled before
 *                calling this function.
 *
 *                Configuration may include:
 *                1. SPI device mode (Master/Slave).
 *                2. SPI bus configuration (Full duplex/Half duplex/
 *                   Simplex_TXONLY and Simplex_RXONLY).
 *                3. Serial clock speed (Baud-rate prescaler).
 *                4. Clock polarity (CPOL).
 *                5. Clock phase (CPHA).
 *                6. Data frame format (8-bit/16-bit).
 *                7. Software or hardware slave management.
 *
 **************************************************************************/

// 2.Init and De-init

void SPI_Init(SPI_Handle_t *pSPIHandle)//Init and De-init
{
	// Peripheral Clock must be enable before initilization

		   SPI_PeriClockControl(pSPIHandle->pSPIx, ENABLE); // Peripheral clk setup

    // Here instead of pointing SPI_CR1 mul times we can use temp veri then will assign its value to CR1
	// Configure SPI_Device mode(MASTER OR SLAVE)
	pSPIHandle->pSPIx->SPI_CR1 |= (pSPIHandle->SPI_Config.SPI_DeviceMode << SPI_CR1_MSTR); // Set MSTR bit

	// Configure SPI_Bus mode ( Full duplex, half duplex and simplex)
	if(pSPIHandle->SPI_Config.SPI_BusConfig == SPI_BUS_CONFIG_FD)
	{
		pSPIHandle->pSPIx->SPI_CR1 &= ~(1 << SPI_CR1_RXONLY);//Clear bit 10(RXONLY) & 15 BIDIMODE
		pSPIHandle->pSPIx->SPI_CR1 &= ~(1 << SPI_CR1_BIDIMODE);

	}else if(pSPIHandle->SPI_Config.SPI_BusConfig == SPI_BUS_CONFIG_HD)
	{
		//Set Bit 15 BIDIMODE, 14 BIDIOE and Clear Bit 10 RXONLY
		pSPIHandle->pSPIx->SPI_CR1 &= ~(1 << SPI_CR1_RXONLY);
		pSPIHandle->pSPIx->SPI_CR1 |=  (1 << SPI_CR1_BIDIMODE);
		//pSPIHandle->pSPIx->SPI_CR1 &= ~(1 << SPI_CR1_BIDI_OE); //BIDIOE to select TX OR RX mode for Bidirectional pin

	}else if(pSPIHandle->SPI_Config.SPI_BusConfig == SPI_BUS_CONFIG_SIMPLEX_RXONLY)
	{
		//SET Bit 10 RXONLY and clear 15 BIDIMODE
		//SPI_BUS_CONFIG_SIMPLEX_TXONLY   we can ignore it bec its FD without MISO pin conn
		pSPIHandle->pSPIx->SPI_CR1 |=  (1 << SPI_CR1_RXONLY);
		pSPIHandle->pSPIx->SPI_CR1 &= ~(1 << SPI_CR1_BIDIMODE);
		//pSPIHandle->pSPIx->SPI_CR1 &= ~(1 << 14); no need bec it works only when BIDIMODE is 1
	}

	// Configure SPI_Clk speed or Baud rate prescaler
	pSPIHandle->pSPIx->SPI_CR1 |= (pSPIHandle->SPI_Config.SPI_SclkSpeed << SPI_CR1_BR);

	// Configure the SCLK Polarity CPOL
	pSPIHandle->pSPIx->SPI_CR1 |= (pSPIHandle->SPI_Config.SPI_CPOL << SPI_CR1_CPOL);

	// Configure the SCLK Phase CPHA
	pSPIHandle->pSPIx->SPI_CR1 |= (pSPIHandle->SPI_Config.SPI_CPHA << SPI_CR1_CPHA);

	// Configure Data frame formet DFF
	pSPIHandle->pSPIx->SPI_CR1 |= (pSPIHandle->SPI_Config.SPI_DFF << SPI_CR1_DFF);

	// Configure SSM( type of slave management)
	pSPIHandle->pSPIx->SPI_CR1 |= (pSPIHandle->SPI_Config.SPI_SSM << SPI_CR1_SSM);
}

/**************************************************************************
 * @fn          - SPI_DeInit
 *
 * @brief       - De-initializes the specified SPI peripheral by
 *                resetting its registers to their default hardware
 *                reset values using the RCC peripheral reset mechanism.
 *
 * @param[in]   - pSPIx: Base address of the SPI peripheral to be reset.
 *
 * @return      - none
 *
 * @Note        - This function resets the selected SPI peripheral.
 *                It does not reset the entire microcontroller.
 *                SPI_Init() must be called again before using the
 *                peripheral after de-initialization.
 *
 **************************************************************************/
void SPI_DeInit(SPI_RegDef_t *pSPIx)// to releasr the peri
{
	// FOR DEINITILIZATION WE HAVE RCC_RST REGISTER FOR PERIPHERAL RESET (needs to be clear by software)
	if(pSPIx == SPI1)
	{
		SPI1_REG_RESET(); // set and clear bit 12 of RCC_APB2RSTR

	}else if(pSPIx == SPI2)
	{
		SPI2_REG_RESET(); // set and clear bit 14 of RCC_APB1RSTR

	}else if(pSPIx == SPI3)
	{
		SPI3_REG_RESET(); // set and clear bit 15 of RCC_APB1RSTR

	}else if(pSPIx == SPI4)
	{
		SPI4_REG_RESET(); // // set and clear bit 13 of RCC_APB2RSTR
	}
}


/**************************************************************************
 * @fn          - SPI_SendData
 *
 * @brief       - Transmits data through the specified SPI peripheral
 *                using the transmit buffer provided by the application.
 *
 * @param[in]   - pSPIx: Base address of the SPI peripheral used for
 *                data transmission.
 *
 * @param[in]   - pTxBuffer: Pointer to the memory buffer containing
 *                the data to be transmitted.
 *
 * @param[in]   - len: Number of data units to be transmitted.
 *
 * @return      - none
 *
 * @Note        - In a polling-based(Blocking Call) implementation, the function checks
 *                the TXE (Transmit Data Register Empty) flag before
 *                writing the next data unit into the SPI data register.
 *
 *                The BSY (Busy) flag can be checked to determine
 *                whether the SPI peripheral has completed transmission.
 *
 *                The data unit size must be consistent with the
 *                configured SPI frame format.
 *
 **************************************************************************/
void SPI_SendData(SPI_RegDef_t *pSPIx, uint8_t *pTxBuffer, uint32_t len){
	// Write on DR until len become 0 ( No byte to send )
	while(len > 0)
	{  // Before writing on SPI_DR Check TXE flag in SPI_SR and wait until it become set
		while(!(pSPIx->SPI_SR & (1 << SPI_SR_TXE)));

		// select DFF
		if(pSPIx->SPI_CR1 & (1 << SPI_CR1_DFF))
		{
			// Data frame format is 16bit
			// Now write data on SPI_DR
			pSPIx->SPI_DR = *((uint16_t *)pTxBuffer);
			pTxBuffer++;
			pTxBuffer++;
			len--;
			len--;

		}else
		{
			// DFF is 8bit
			pSPIx->SPI_DR = *(pTxBuffer);
			pTxBuffer++;
			len--;
		}
	}

}


/**************************************************************************
 * @fn          - SPI_ReceiveData
 *
 * @brief       - Receives data through the specified SPI peripheral
 *                and stores the received data in the application
 *                receive buffer.
 *
 * @param[in]   - pSPIx: Base address of the SPI peripheral used for
 *                data reception.
 *
 * @param[out]  - pRxBuffer: Pointer to the memory buffer where the
 *                received data will be stored.
 *
 * @param[in]   - len: Number of data units to be received.
 *
 * @return      - none
 *
 * @Note        - In a polling-based implementation, the function checks
 *                the RXNE (Receive Data Register Not Empty) flag before
 *                reading the SPI data register.
 *
 *                SPI is a full-duplex communication protocol. Data
 *                transmission and reception occur simultaneously when
 *                clock pulses are generated.
 *
 *                In master mode, dummy data may need to be transmitted
 *                to generate clock pulses for receiving data.
 *
 **************************************************************************/
void SPI_ReceiveData(SPI_RegDef_t *pSPIx, uint8_t *pRxBuffer, uint32_t len)
{
	// Check the len of byte remaining to read
	while(len > 0)
	{
		// first check RXNE flag or SPI_SR is high or not otherwise wait
		while(!(pSPIx->SPI_SR & (1 << SPI_SR_RXNE)));

		// Now check DFF
		if(pSPIx->SPI_CR1 & (1 << SPI_CR1_DFF))
		{
			// 16bit DFF
			// read 16 bit from SPI_DR
			*(uint16_t *)pRxBuffer = pSPIx->SPI_DR;
			pRxBuffer++;
			pRxBuffer++;
			len--;
			len--;

		}else
		{
			// 8bit DFF
			// read 8bit from SPI_DR
			*pRxBuffer = pSPIx->SPI_DR;
			pRxBuffer++;
			len--;

		}

	}
}

/*********************************************************************
 * @fn                - SPI_GetFlagStatus
 *
 * @brief             - Reads the status of a specified flag bit in the
 *                      SPI Status Register (SPI_SR) for the given SPI
 *                      peripheral.
 *
 * @param[in]         - pSPIx: Base address of the SPI peripheral
 *                      (SPI1, SPI2, SPI3, or SPI4).
 * @param[in]         - flag: Bit position of the flag in SPI_SR
 *                      (such as SPI_SR_RXNE, SPI_SR_TXE, SPI_SR_BSY,
 *                      or SPI_SR_FRE).
 *
 * @return            - uint8_t: FLAG_SET (1) if the specified flag bit
 *                      is set, or FLAG_RESET (0) if cleared.
 *
 * @Note              - This helper function is commonly used in blocking
 *                      (polling) send and receive APIs to wait until
 *                      TXE, RXNE, or BSY reaches the expected state.
 *
 *********************************************************************/
uint8_t  SPI_GetFlagStatus(SPI_RegDef_t *pSPIx, uint8_t flag)
{
	if(pSPIx->SPI_SR>>flag & 1)// flag is like 0,1,2 ....
	{
	    return FLAG_SET; // 1

	}else{

		return FLAG_RESET; // 0
	}
}

/**************************************************************************
 * @fn          - SPI_IRQInterruptConfig
 *
 * @brief       - Enables or disables a specified SPI-related interrupt
 *                request in the Nested Vectored Interrupt Controller
 *                (NVIC).
 *
 * @param[in]   - IRQNumber: Interrupt request number associated with
 *                the SPI peripheral interrupt.
 *
 * @param[in]   - EnorDi: ENABLE or DISABLE macro to enable or disable
 *                the corresponding interrupt in the NVIC.
 *
 * @return      - none
 *
 * @Note        - Enabling an interrupt in the NVIC does not automatically
 *                enable the corresponding interrupt source inside
 *                the SPI peripheral.
 *
 *                The required SPI interrupt-enable bits must also
 *                be configured in the SPI_CR2 register.
 *
 **************************************************************************/
// IRQ Configuration and ISR Handling

void SPI_IRQInterruptConfig(uint8_t IRQNumber, uint8_t EnorDi);// Interrupt Handling and config



/**************************************************************************
 * @fn          - SPI_IRQPriorityConfig
 *
 * @brief       - Configures the interrupt priority of the specified
 *                SPI-related interrupt in the NVIC priority registers.
 *
 * @param[in]   - IRQNumber: Interrupt request number whose priority
 *                needs to be configured.
 *
 * @param[in]   - IRQPriority: Priority value assigned to the specified
 *                interrupt request.
 *
 * @return      - none
 *
 * @Note        - On the STM32F446RE, four priority bits are implemented.
 *                A lower numerical priority value represents a higher
 *                interrupt urgency.
 *
 *                Priority configuration affects interrupt arbitration
 *                and preemption behavior.
 *
 **************************************************************************/
void SPI_IRQPriorityConfig(uint8_t IRQNumber,uint8_t IRQPriority);


/**************************************************************************
 * @fn          - SPI_IRQHandling
 *
 * @brief       - Handles interrupt events generated by the specified
 *                SPI peripheral by examining its status and interrupt
 *                configuration registers and performing the required
 *                interrupt handling operations.
 *
 * @param[in]   - pSPIHandle: Pointer to the SPI handle structure
 *                containing the SPI peripheral address and its
 *                configuration information.
 *
 * @return      - none
 *
 * @Note        - This function is generally called from the corresponding
 *                SPI peripheral interrupt service routine (ISR).
 *
 *                Depending on the driver implementation, it may handle
 *                events such as:
 *                1. Receive Data Register Not Empty (RXNE).
 *                2. Transmit Data Register Empty (TXE).
 *                3. Overrun (OVR) error.
 *
 **************************************************************************/
void SPI_IRQHandling(SPI_Handle_t *pSPIHandle);

// to enable and disable SPI peripheral
/*********************************************************************
 * @fn                - SPI_PeripheralControl
 *
 * @brief             - Enables or disables the specified SPI peripheral
 *                      by setting or clearing the SPE (SPI Enable) bit
 *                      in the SPI_CR1 register.
 *
 * @param[in]         - pSPIx: Base address of the SPI peripheral
 *                      (SPI1, SPI2, SPI3, or SPI4).
 * @param[in]         - EnorDi: ENABLE or DISABLE macro value.
 *
 * @return            - none
 *
 * @Note              - All SPI configuration parameters (such as mode,
 *                      baud rate, DFF, CPOL, CPHA, and SSM) must be
 *                      configured while the peripheral is disabled
 *                      (SPE = 0) before calling this function with ENABLE.
 *
 *********************************************************************/
void SPI_PeripheralControl(SPI_RegDef_t *pSPIx, uint8_t EnorDi)
{
    if(EnorDi == ENABLE)
    {
        pSPIx->SPI_CR1 |= (1 << SPI_CR1_SPE);    // Set SPE of CR1
    }
    else
    {
        pSPIx->SPI_CR1 &= ~(1 << SPI_CR1_SPE);   // Clear SPE
    }
}


/*********************************************************************
 * @fn                - SPI_SSIConfig
 *
 * @brief             - Configures the Internal Slave Select (SSI) bit
 *                      in the SPI_CR1 register for the specified SPI
 *                      peripheral.
 *
 * @param[in]         - pSPIx: Base address of the SPI peripheral
 *                      (SPI1, SPI2, SPI3, or SPI4).
 * @param[in]         - EnorDi: ENABLE or DISABLE macro value.
 *
 * @return            - none
 *
 * @Note              - This setting applies only when Software Slave
 *                      Management (SSM = 1) is enabled.
 *
 *                      In master mode, SSI must be set (ENABLE) before
 *                      enabling the SPI peripheral (SPE = 1) to pull the
 *                      internal NSS signal high and prevent a Mode Fault
 *                      (MODF) error that forces the device into slave mode.
 *
 *********************************************************************/
void SPI_SSIConfig(SPI_RegDef_t *pSPIx, uint8_t EnorDi)
	{  // becuse by defalut SSI is low which force device to work in slave mode
	    // so make it high before enabling SPI peripheral using SPE

	    if(EnorDi == ENABLE)
	    {
	        pSPIx->SPI_CR1 |= (1 << SPI_CR1_SSI);    // Set SSI of CR1
	    }
	    else
	    {
	        pSPIx->SPI_CR1 &= ~(1 << SPI_CR1_SSI);   // Clear SSi
	    }
	}


/*********************************************************************
 * @fn                - SPI_SSOEConfig
 *
 * @brief             - Configures the Slave Select Output Enable (SSOE)
 *                      bit in the SPI_CR2 register to control hardware
 *                      NSS output management in master mode.
 *
 * @param[in]         - pSPIx: Base address of the SPI peripheral
 *                      (SPI1, SPI2, SPI3, or SPI4).
 * @param[in]         - EnorDi: ENABLE or DISABLE macro value.
 *
 * @return            - none
 *
 * @Note              - When hardware slave management is used (SSM = 0)
 *                      and SSOE is enabled (SSOE = 1), the NSS pin is
 *                      automatically pulled low when the SPI peripheral is
 *                      enabled (SPE = 1) and released high when disabled
 *                      (SPE = 0). Multi-master operation is disabled in
 *                      this configuration.
 *
 *********************************************************************/
void SPI_SSOEConfig(SPI_RegDef_t *pSPIx, uint8_t EnorDi)
{
	  if(EnorDi == ENABLE)
		    {
		        pSPIx->SPI_CR2 |= (1 << SPI_CR2_SSOE);    // Set SSI of CR1
		    }
		    else
		    {
		        pSPIx->SPI_CR2 &= ~(1 << SPI_CR2_SSOE);   // Clear SSi
		    }

}
