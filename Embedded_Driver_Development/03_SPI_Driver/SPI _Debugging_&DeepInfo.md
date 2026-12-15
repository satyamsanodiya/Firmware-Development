# SPI Driver Development – Advanced Concepts and Debugging

## Overview

This document covers advanced concepts encountered during SPI driver development using the STM32F446RE (ARM Cortex-M4).

The objective is to understand how the SPI peripheral operates internally, how the processor handles interrupts, how non-blocking APIs are developed, how communication errors are detected, and how to debug real hardware-level issues.

### Topics Covered

1. SPI Status Register (SR) Flags
2. Processor Architecture and Exception Handling
3. FPU and Software Floating-Point Operations
4. Embedded Debugging Techniques
   - Semihosting
   - SWV/ITM
   - UART Debugging
   - SEGGER RTT
   - ETM Trace
5. Blocking vs Non-Blocking APIs
6. SPI Interrupt Architecture
7. SPI Interrupt-Based Send and Receive APIs
8. SPI Overrun Error (OVR)
9. Practical Exercise: STM32 Master – Arduino Slave
10. Debugging Experience: MODF Error and Logic Analyzer
11. Interview Preparation Questions

---

# 1. SPI Status Register (SR) Flags

The SPI Status Register (SPI_SR) contains flags that indicate the current state of the SPI peripheral.

These flags help the processor determine whether data is available, whether transmission is complete, or whether an error has occurred.

### Important SPI Status Flags

| Flag | Bit | Description |
|---|---:|---|
| RXNE | 0 | Receive buffer not empty |
| TXE | 1 | Transmit buffer empty |
| CHSIDE | 2 | Channel side (I2S) |
| UDR | 3 | Underrun error (I2S) |
| CRCERR | 4 | CRC error |
| MODF | 5 | Mode fault |
| OVR | 6 | Overrun error |
| BSY | 7 | SPI peripheral busy |
| FRE | 8 | Frame format error |

### 1.1 TXE – Transmit Buffer Empty

TXE indicates whether the SPI transmit buffer can accept new data.

- TXE = 1: Transmit buffer is ready for new data.
- TXE = 0: Transmit buffer is not ready.

```c
while (!(SPI2->SR & (1 << SPI_SR_TXE)));

SPI2->DR = data;
```

The processor waits until the transmit buffer is ready before writing the next byte.

**Important:** TXE does not necessarily mean that the previous byte has completely left the SPI peripheral. It only indicates that the transmit buffer can accept another data item.

### 1.2 RXNE – Receive Buffer Not Empty

RXNE indicates whether received data is available in the SPI data register.

- RXNE = 1: Received data is available.
- RXNE = 0: No unread received data is available.

```c
while (!(SPI2->SR & (1 << SPI_SR_RXNE)));

uint8_t received_data = (uint8_t)SPI2->DR;
```

Reading the data register consumes the received data and clears RXNE under normal operation.

### 1.3 BSY – Busy Flag

BSY indicates whether the SPI peripheral is currently performing a communication operation.

- BSY = 1: SPI is busy.
- BSY = 0: SPI is not busy.

```c
while (SPI2->SR & (1 << SPI_SR_BSY));
```

This is useful when checking whether the final transmission has completed.

**Interview point:**

- TXE: Transmit buffer availability.
- BSY: SPI peripheral communication activity.

### 1.4 MODF – Mode Fault

MODF indicates that the SPI peripheral has detected a mode fault.

It is particularly important when SPI operates in master mode with hardware NSS management.

In a typical hardware-NSS master configuration, if the NSS input becomes LOW unexpectedly, the SPI peripheral detects a mode fault.

When MODF occurs:

- MODF flag is set.
- MSTR is cleared by hardware.
- SPE is cleared by hardware.
- Master operation is disrupted.

This can make it appear that the STM32 has unexpectedly switched to slave mode.

**Important:** MODF does not mean that the processor intentionally reconfigured SPI as a slave. It means that the master configuration was disrupted by a mode-fault condition.

The STM32F446 reference manual specifies the clearing sequence:

1. Read SPI_SR.
2. Write SPI_CR1.

The NSS configuration must then be checked before resuming communication.

### 1.5 OVR – Overrun Error

OVR occurs when new received data arrives before the previous received data has been read.

For example:

1. STM32 receives byte A.
2. RXNE becomes 1.
3. The processor does not read the data register.
4. Another byte B arrives.
5. OVR becomes 1.

This is particularly important in full-duplex SPI because every transmitted byte also generates a received byte.

---

# 2. Processor Architecture and Exception Handling

The STM32F446RE uses an ARM Cortex-M4 processor.

The Cortex-M4 has a Nested Vectored Interrupt Controller (NVIC), which manages interrupt requests and exceptions.

### 2.1 What is an Exception?

An exception is an event that causes the processor to temporarily stop its normal execution and execute a dedicated exception handler.

Examples include:

- Reset
- NMI
- HardFault
- Memory Management Fault
- BusFault
- UsageFault
- Supervisor Call (SVC)
- PendSV
- SysTick
- External peripheral interrupts

Exceptions can originate internally from the processor or externally from peripherals.

```text
       SPI Peripheral
              |
              | Interrupt Request
              v
             NVIC
              |
              v
      Cortex-M4 Processor
              |
              v
       SPI Interrupt Handler
              |
              v
       Resume Previous Execution
```

### 2.2 Exception Vector Table

The processor uses a vector table to identify the address of the corresponding exception handler.

The vector table contains:

- Initial Main Stack Pointer (MSP)
- Reset Handler address
- NMI Handler address
- HardFault Handler address
- Other system exception handlers
- External interrupt handlers

Example:

```c
void SPI2_IRQHandler(void)
{
    // SPI2 interrupt handling code
}
```

The handler name must match the interrupt vector defined in the STM32 startup file.

### 2.3 What Happens During an Interrupt?

When an interrupt is accepted:

1. The processor completes the current instruction.
2. It automatically saves part of the processor context onto the stack.
3. The NVIC provides the corresponding exception number.
4. The processor obtains the ISR address from the vector table.
5. The interrupt handler executes.
6. The processor restores the previous context.
7. Normal program execution resumes.

The automatically stacked Cortex-M exception frame normally contains:

- R0
- R1
- R2
- R3
- R12
- LR
- PC
- xPSR

### 2.4 Interrupt Priority and Nesting

NVIC supports interrupt prioritization.

Higher-priority interrupts can preempt lower-priority interrupts, provided the processor's priority and masking rules allow it.

For example:

```text
Main Application
       |
       v
 SPI Interrupt (Priority 2)
       |
       | Preempted by
       v
 Timer Interrupt (Priority 1)
       |
       v
 Timer ISR Completed
       |
       v
 SPI ISR Resumes
       |
       v
 Main Application Resumes
```

**Interview point:** Lower numerical priority values represent higher urgency in the Cortex-M NVIC.

---

# 3. FPU and Software Floating-Point Operations

The STM32F446RE uses the ARM Cortex-M4F processor.

The F indicates that the processor includes a hardware Floating-Point Unit (FPU).

### 3.1 What is an FPU?

An FPU is a hardware unit designed to perform floating-point mathematical operations.

Example:

```c
float a = 10.5f;
float b = 2.5f;

float result = a + b;
```

The Cortex-M4F supports IEEE 754 single-precision floating-point operations.

### 3.2 Hardware FPU vs Software FPU

**Hardware FPU:**

- Uses dedicated hardware.
- Performs floating-point calculations efficiently.
- Supports single-precision floating-point operations on Cortex-M4F.

**Software FPU:**

- Floating-point operations are implemented using software routines.
- Uses ordinary processor instructions to perform calculations.
- Usually requires more CPU cycles than hardware FPU operations.

### 3.3 What Happens When FPU Is Disabled?

If the compiler generates floating-point instructions but the processor's FPU is not enabled, executing those instructions can cause a UsageFault.

The FPU is enabled through the Coprocessor Access Control Register (CPACR).

For Cortex-M4F, CP10 and CP11 must be granted full access.

```c
SCB->CPACR |= (0xF << 20);
```

The exact initialization sequence should follow the STM32 startup and compiler configuration.

### 3.4 Lazy Stacking

The Cortex-M4F supports lazy floating-point context stacking.

When an interrupt occurs, the processor does not necessarily save the entire floating-point context immediately.

If the interrupt handler actually uses floating-point registers, the processor can save the additional context when needed.

This reduces interrupt-entry overhead when floating-point operations are not used inside interrupt handlers.

**Interview point:** The FPU improves floating-point performance, but it does not make every mathematical operation faster. Integer operations do not automatically benefit from the FPU.

---

# 4. Embedded Debugging Techniques

Debugging is an essential part of embedded development.

Unlike desktop applications, embedded systems often have limited resources and may not provide a conventional console or display.

Different debugging techniques allow the firmware to communicate information to the developer.

The important techniques include:

1. Semihosting
2. SWV/ITM
3. UART debugging
4. SEGGER RTT
5. ETM trace
6. GPIO-based debugging

## 4.1 Semihosting

### What is Semihosting?

Semihosting allows an embedded application to communicate with the debugger running on the host computer.

It can be used for:

- Printing messages to the debugger console.
- Reading or writing files on the host.
- Basic input/output operations.
- Debugging applications without implementing a UART interface.

Example:

```c
printf("Hello from STM32\n");
```

When semihosting is configured, the output can be redirected through the debugger to the host PC.

### How Semihosting Works Internally

Semihosting uses a special instruction to request a service from the debugger.

On ARM Cortex-M, the instruction commonly used is BKPT.

```text
STM32 Application
       |
       v
    printf()
       |
       v
   Semihosting
       |
       v
   BKPT Instruction
       |
       v
 Debugger recognizes request
       |
       v
 Performs requested operation
       |
       v
     PC Console
```

Detailed operation:

1. Application calls a semihosting function.
2. The function prepares the operation number and arguments.
3. A special BKPT instruction is executed.
4. The processor enters a debug-related exception path.
5. The debugger recognizes the semihosting request.
6. The debugger performs the requested operation.
7. The result is returned to the application.

**Limitations:**

- Requires debugger support.
- Can significantly slow down execution.
- May block the application while waiting for debugger interaction.
- Not suitable for production firmware or timing-critical applications.

## 4.2 SWV and ITM

### What is SWV?

Serial Wire Viewer (SWV) is a debugging and trace technology supported by Cortex-M processors.

It can provide:

- ITM software-generated messages.
- Event tracing.
- Exception tracing.
- Data tracing.
- Profiling information.

SWV uses the Serial Wire Debug infrastructure and trace output mechanism.

### What is ITM?

Instrumentation Trace Macrocell (ITM) is a trace component inside the ARM Cortex-M processor.

It provides stimulus ports through which software can send trace information.

Example:

```c
ITM_SendChar('A');
```

This sends a character through an ITM stimulus port.

### How ITM/SWV Works

```text
STM32 Application
       |
       v
 ITM_SendChar()
       |
       v
 ITM Stimulus Port
       |
       v
      TPIU
       |
       v
      SWO
       |
       v
    ST-LINK
       |
       v
 STM32CubeIDE
 SWV ITM Data Console
```

The ITM output is transmitted through the SWO pin when the trace infrastructure is configured.

### What Must Be Configured?

- Enable the trace infrastructure.
- Configure the ITM stimulus port.
- Configure the trace clock and SWO output.
- Configure the debugger's SWV settings.
- Set the correct core clock frequency.
- Enable the required ITM port in the IDE.

**Important:** ITM/SWV is not semihosting. They are separate debugging mechanisms.

## 4.3 UART Debugging

UART is one of the most common debugging methods in embedded development.

The microcontroller sends debugging messages through a UART peripheral to a USB-to-UART converter or an onboard ST-LINK virtual COM port.

Example:

```text
STM32
  |
  | UART TX
  v
USB-to-UART Converter
  |
  v
PC Serial Terminal
```

Example code:

```c
printf("SPI initialized successfully\r\n");
```

The standard library's `printf()` output must be redirected to the UART transmit function.

### Advantages

- Simple to implement.
- Works without a debugger.
- Can be used in production firmware.
- Supported by almost every microcontroller.

### Limitations

- Requires UART configuration and hardware connections.
- Consumes UART bandwidth.
- Large amounts of output can affect timing.
- Blocking UART transmission can delay other tasks.

## 4.4 SEGGER RTT

RTT stands for Real-Time Transfer.

It is a debugging communication mechanism developed by SEGGER.

It allows the target application to exchange data with the host through the debug interface.

Unlike UART, it does not require a separate serial communication peripheral or additional TX/RX wiring.

### How RTT Works

```text
STM32 Application
       |
       v
    RTT API
       |
       v
   RTT Control Block
       |
       v
     RAM Buffer
       |
       v
  Debug Probe / ST-LINK*
       |
       v
     PC Terminal
```

RTT uses memory buffers in the target RAM.

The debugger accesses these buffers through the debug interface.

*Probe support depends on the debugger and configuration. SEGGER J-Link provides native RTT support; do not assume every ST-LINK setup supports it directly.*

### Advantages

- High-speed debugging communication.
- No additional UART pins required.
- Supports bidirectional communication.
- Useful for logging and interactive debugging.

## 4.5 ETM – Embedded Trace Macrocell

ETM provides instruction-level execution tracing.

Unlike ITM, which can send software-generated messages, ETM can provide information about the processor's instruction execution flow.

It is useful for:

- Instruction execution tracing.
- Understanding complex program behavior.
- Finding timing-related problems.
- Analyzing unexpected execution paths.

### How ETM Works

```text
Cortex-M Processor
       |
       v
      ETM
       |
       v
Trace Output Interface
       |
       v
External Trace Probe
       |
       v
Trace Analysis Software
```

ETM is more advanced than basic ITM logging and generally requires suitable trace hardware and probe support.

**Important:** STM32F446RE has SWV/ITM support, but do not assume that it exposes an ETM instruction-trace facility. Check the specific MCU and debug-probe capabilities before planning ETM-based debugging.

## 4.6 GPIO-Based Debugging

GPIO debugging is a simple but powerful technique.

A GPIO pin is toggled at important points in the firmware. An oscilloscope or logic analyzer measures the pin.

Example:

```c
GPIO_WriteToOutputPin(GPIOA, 5, SET);

// Critical operation

GPIO_WriteToOutputPin(GPIOA, 5, RESET);
```

The pulse width indicates how long the operation took.

### Applications

- Measuring ISR execution time.
- Checking whether an interrupt occurs.
- Measuring execution latency.
- Finding timing bottlenecks.
- Debugging communication sequences.

## 4.7 Comparison of Debugging Techniques

| Technique | Main Purpose | Communication Method | Additional Hardware |
|---|---|---|---|
| Semihosting | Host input/output | Debugger-mediated BKPT | Debug probe |
| SWV/ITM | Software trace messages | SWO | Compatible debug probe |
| UART | Serial logging | UART TX/RX | UART interface or VCP |
| SEGGER RTT | High-speed logging | Debug interface + RAM buffers | Compatible debug probe |
| ETM | Instruction-level trace | Dedicated trace interface | Compatible trace probe |
| GPIO debugging | Timing and event monitoring | GPIO electrical signal | Oscilloscope/logic analyzer |

### Which Technique Should Be Used?

- **Quick debugging:** UART or ITM.
- **Debugging without UART pins:** ITM/SWV, if supported.
- **High-speed logging:** RTT with a compatible probe.
- **Timing measurement:** GPIO + oscilloscope.
- **SPI protocol investigation:** Logic analyzer.
- **Instruction execution tracing:** ETM, where supported.
- **Host file/input/output services:** Semihosting.

---

# 5. Blocking vs Non-Blocking APIs

This is one of the most important concepts in embedded driver development.

A driver API can be designed to operate in either blocking or non-blocking mode.

## 5.1 Blocking API

A blocking function does not return until the requested operation is completed.

Example:

```c
void SPI_SendData(SPI_RegDef_t *pSPIx,
                  uint8_t *pTxBuffer,
                  uint32_t Len)
{
    while (Len > 0)
    {
        while (!(pSPIx->SR & (1 << SPI_SR_TXE)));

        pSPIx->DR = *pTxBuffer;

        pTxBuffer++;
        Len--;
    }

    while (pSPIx->SR & (1 << SPI_SR_BSY));
}
```

The processor continuously checks the SPI status register.

This is called polling or busy-waiting.

### Advantages

- Simple implementation.
- Easy to debug.
- Suitable for small data transfers.

### Disadvantages

- CPU remains occupied.
- Other application tasks cannot execute efficiently during the wait.
- Not suitable for long transfers or responsive applications.

## 5.2 Non-Blocking API

A non-blocking function starts an operation and returns without waiting for the entire transfer to finish.

Example:

```c
SPI_SendDataIT(&SPI2Handle, TxBuffer, Len);
```

The function:

1. Stores the transmit buffer address.
2. Stores the transfer length.
3. Changes the SPI driver state.
4. Enables the required SPI interrupt.
5. Returns immediately.

The actual transfer is handled by the SPI interrupt handler.

```text
Main Application
       |
       v
 SPI_SendDataIT()
       |
       | Returns immediately
       v
 Continue Application
       |
       v
 SPI Interrupt Occurs
       |
       v
 Transfer Next Byte
       |
       v
 Transfer Completed
       |
       v
 Callback Function
```

### Important Difference

| Blocking | Non-Blocking |
|---|---|
| Waits for operation | Returns immediately |
| Usually polling | Usually interrupts or DMA |
| CPU occupied while waiting | CPU can perform other tasks |
| Simpler implementation | More complex implementation |
| Suitable for simple transfers | Suitable for responsive systems |

**Interview point:** Non-blocking does not mean that the SPI hardware operates faster. It means that the processor is not forced to wait for the entire operation.

---

# 6. SPI Interrupt Architecture

SPI supports interrupt-driven communication.

Instead of continuously checking status flags, the processor can respond when a particular SPI event occurs.

### Important SPI Interrupt Sources

| Interrupt | Enable Bit | Status Flag | Purpose |
|---|---|---|---|
| TXE | TXEIE | TXE | Transmit buffer empty |
| RXNE | RXNEIE | RXNE | Receive data available |
| Error | ERRIE | OVR/MODF/FRE/CRCERR | Error detection |

These interrupt-enable bits are located in SPI_CR2.

The corresponding status flags are located in SPI_SR.

### 6.1 TXE Interrupt

When TXEIE is enabled and TXE becomes 1, the SPI peripheral generates an interrupt request.

The processor enters the SPI interrupt handler.

Inside the handler, the next byte can be written to the data register.

```c
if ((pSPIx->SR & (1 << SPI_SR_TXE)) &&
    (pSPIx->CR2 & (1 << SPI_CR2_TXEIE)))
{
    // Write next byte
}
```

### 6.2 RXNE Interrupt

When RXNEIE is enabled and RXNE becomes 1, the processor receives an interrupt request.

The interrupt handler reads the received data register.

```c
if ((pSPIx->SR & (1 << SPI_SR_RXNE)) &&
    (pSPIx->CR2 & (1 << SPI_CR2_RXNEIE)))
{
    uint8_t data = (uint8_t)pSPIx->DR;
}
```

### 6.3 Error Interrupt

Error interrupts can be enabled using ERRIE.

The processor can respond to errors such as:

- Overrun.
- Mode fault.
- Frame format error.

Error handling is important because an interrupt-driven application should not silently continue after a communication failure.

---

# 7. SPI Interrupt-Based Send and Receive APIs

The driver maintains a handle containing the peripheral configuration, buffer pointers, transfer lengths, and current state.

### 7.1 Driver Handle Concept

A simplified structure:

```c
typedef struct
{
    SPI_RegDef_t *pSPIx;

    SPI_Config_t SPI_Config;

    uint8_t *pTxBuffer;
    uint8_t *pRxBuffer;

    uint32_t TxLen;
    uint32_t RxLen;

    uint8_t TxState;
    uint8_t RxState;

} SPI_Handle_t;
```

The handle stores the information required to continue a transfer after the initial API call returns.

### 7.2 SPI_SendDataIT()

This API initiates an interrupt-driven transmission.

Conceptually:

```c
uint8_t SPI_SendDataIT(SPI_Handle_t *pSPIHandle,
                       uint8_t *pTxBuffer,
                       uint32_t Len)
{
    uint8_t state = pSPIHandle->TxState;

    if (state != SPI_BUSY_IN_TX)
    {
        pSPIHandle->pTxBuffer = pTxBuffer;
        pSPIHandle->TxLen = Len;

        pSPIHandle->TxState = SPI_BUSY_IN_TX;

        pSPIHandle->pSPIx->CR2 |= (1 << SPI_CR2_TXEIE);
    }

    return state;
}
```

The actual implementation must also check whether the SPI peripheral is enabled and correctly configured.

### 7.3 SPI_ReceiveDataIT()

Similarly, the receive API initializes the receive operation.

```c
uint8_t SPI_ReceiveDataIT(SPI_Handle_t *pSPIHandle,
                          uint8_t *pRxBuffer,
                          uint32_t Len)
{
    uint8_t state = pSPIHandle->RxState;

    if (state != SPI_BUSY_IN_RX)
    {
        pSPIHandle->pRxBuffer = pRxBuffer;
        pSPIHandle->RxLen = Len;

        pSPIHandle->RxState = SPI_BUSY_IN_RX;

        pSPIHandle->pSPIx->CR2 |= (1 << SPI_CR2_RXNEIE);
    }

    return state;
}
```

This is a conceptual implementation. A production driver must also account for master/slave operation, full/half duplex, transfer size, clock generation, and error conditions.

### 7.4 Important: Master Receive Requires Clock Generation

SPI is synchronous. The slave cannot independently generate SCK.

When STM32 is the master:

- STM32 generates SCK.
- Arduino responds to the clock.
- Both devices exchange one bit at a time.
- Each transmitted frame also generates a received frame.

Therefore, if STM32 wants to receive a message from Arduino, it must generate clock pulses.

A common approach is to transmit dummy bytes:

```c
uint8_t dummy = 0xFF;
```

The STM32 transmits dummy data while simultaneously receiving the Arduino's data.

This is called clocking out the receive data.

**Important:** An interrupt-based receive API that only enables RXNEIE cannot independently initiate a master-mode receive operation. It must be coordinated with transmission or another mechanism that generates SCK.

### 7.5 SPI Interrupt Handler

The interrupt handler checks the status flags and performs the required operation.

```c
void SPI2_IRQHandler(void)
{
    SPI_IRQHandling(&SPI2Handle);
}
```

The IRQ handling function can process:

1. TXE interrupt.
2. RXNE interrupt.
3. Error interrupt.

### 7.6 Transmit Handling

When TXE is set:

1. Check whether transmission is active.
2. Write the next byte to SPI_DR.
3. Increment the transmit buffer pointer.
4. Decrement the remaining length.
5. Disable TXEIE when all bytes have been loaded.

The final transfer must still be allowed to complete before reporting transmission completion.

### 7.7 Receive Handling

When RXNE is set:

1. Read SPI_DR.
2. Store the received byte in the receive buffer.
3. Increment the receive buffer pointer.
4. Decrement the remaining length.
5. Disable RXNEIE when the requested data has been received.

### 7.8 Application Callback

After the transfer completes, the driver can notify the application through a callback.

```c
void SPI_ApplicationEventCallback(SPI_Handle_t *pSPIHandle,
                                  uint8_t AppEv)
{
    if (AppEv == SPI_EVENT_TX_CMPLT)
    {
        // Transmission completed
    }

    else if (AppEv == SPI_EVENT_RX_CMPLT)
    {
        // Reception completed
    }

    else if (AppEv == SPI_EVENT_OVR_ERR)
    {
        // Overrun error
    }
}
```

This separates low-level peripheral handling from application-level functionality.

**Important:** Keep interrupt handlers short. Avoid lengthy processing, blocking delays, or printing large messages inside an ISR.

---

# 8. SPI Overrun Error (OVR)

Overrun is one of the most important errors to understand when implementing full-duplex SPI.

### 8.1 Why Does OVR Occur?

SPI is a full-duplex protocol.

For every transmitted frame, the SPI peripheral simultaneously receives a frame.

Consider this example:

```text
STM32 Master                 Arduino Slave

Transmit Byte A  --------->  Receives Byte A

Receive Byte A   <---------  Transmits Byte A

Transmit Byte B  --------->  Receives Byte B

Receive Byte B   <---------  Transmits Byte B
```

Even if the application only wants to transmit data, the receive side is still active.

If the processor does not read incoming data, the receive buffer can become full.

When another frame arrives before the previous data is read, OVR can occur.

### 8.2 How to Clear OVR?

For the STM32F446 SPI peripheral, the documented clearing sequence is:

1. Read SPI_DR.
2. Read SPI_SR.

Example:

```c
volatile uint32_t temp;

temp = SPI2->DR;
temp = SPI2->SR;

(void)temp;
```

### 8.3 How to Prevent OVR?

- Enable RXNE interrupt and read received data.
- Use DMA for high-speed or large transfers.
- Read and discard unwanted received bytes during transmit-only operations.
- Ensure the application processes incoming data at an appropriate rate.

**Interview point:** In SPI full-duplex operation, transmitting data without handling received data can cause an overrun error.

---

# 9. Practical Exercise: STM32 Master – Arduino Slave Communication

This exercise combines SPI interrupt handling, debugging output, and practical hardware communication.

## Objective

Develop an application in which:

- STM32F446RE acts as SPI master.
- Arduino UNO acts as SPI slave.
- User enters a message through Arduino IDE Serial Monitor.
- Arduino receives the message through its UART interface.
- Arduino stores the message in a buffer.
- STM32 initiates SPI communication and generates SCK.
- STM32 receives the Arduino message using interrupt-based SPI communication.
- STM32 displays the received message through SWV/ITM.

## 9.1 System Architecture

```text
               USER
                 |
                 v
       Arduino IDE Serial Monitor
                 |
                 v
          Arduino UNO
            UART RX
                 |
                 v
           Message Buffer
                 |
                 v
          Arduino SPI Slave
                 |
                 |
           SPI Communication
                 |
                 v
          STM32F446RE
           SPI MASTER
                 |
                 v
           SPI Interrupt
                 |
                 v
           Receive Buffer
                 |
                 v
             ITM / SWV
                 |
                 v
          STM32CubeIDE
          SWV ITM Console
```

## 9.2 Hardware Connections

| Arduino UNO | STM32F446RE |
|---|---|
| D13 – SCK | PB13 – SPI2_SCK |
| D11 – MOSI | PB15 – SPI2_MOSI |
| D12 – MISO | PB14 – SPI2_MISO |
| D10 – CS | Dedicated STM32 GPIO output |
| GND | GND |

Use a suitable level shifter because Arduino UNO uses 5 V logic and STM32F446RE uses 3.3 V logic.

The STM32 master controls CS. The Arduino slave monitors CS to determine when a transaction begins and ends.

## 9.3 Application Workflow

1. User opens Arduino IDE Serial Monitor.
2. User enters a message.
3. Arduino reads the message from its UART interface.
4. Arduino stores the message in its transmit buffer.
5. STM32 asserts CS LOW.
6. STM32 starts SPI communication and generates SCK.
7. STM32 transmits dummy bytes while receiving the Arduino's buffered message.
8. Arduino shifts out its stored message.
9. STM32 receives each byte through SPI interrupts.
10. STM32 stores the incoming bytes in a receive buffer.
11. After the complete message is received, STM32 sends it to the ITM stimulus port.
12. The message appears in the STM32CubeIDE SWV ITM Data Console.

### Important Design Considerations

- Configure STM32 SPI2 as master.
- Configure Arduino as SPI slave.
- Ensure both devices use the same SPI mode.
- Ensure both devices use the same bit order.
- Configure CS correctly.
- Ensure STM32 generates sufficient clock pulses.
- Make sure the STM32 receive buffer has sufficient capacity.
- Handle message termination using a fixed length, delimiter, or defined protocol.
- Read the SPI data register when RXNE becomes set.
- Handle OVR and other error flags.

**Important protocol consideration:** Arduino cannot spontaneously transmit a message through SPI while acting as a slave. It must first receive the message through UART, buffer it, and then shift it out when the STM32 master generates clock pulses.

---

# 10. Debugging Experience: MODF Error and Logic Analyzer

This section documents the actual debugging challenges encountered during the Arduino-to-STM32 communication exercise.

The objective is to preserve the debugging process and the reasoning behind each investigation.

## 10.1 Initial Problem

The intended application was:

```text
Arduino Serial Monitor
         |
         v
      Arduino
       SPI Slave
         |
         v
      STM32
      SPI Master
         |
         v
     SPI Interrupt
         |
         v
     Receive Buffer
         |
         v
      ITM / SWV
         |
         v
    ITM Data Console
```

However, the expected message was not appearing in the SWV ITM Data Console.

This meant that the complete communication path needed to be investigated.

Possible problem areas included:

- Arduino serial reception.
- Arduino SPI slave configuration.
- STM32 SPI master configuration.
- CS/NSS handling.
- SPI clock generation.
- SPI interrupt configuration.
- Receive API implementation.
- Receive buffer management.
- ITM/SWV configuration.

## 10.2 Step 1: Rechecking SPI Configuration Registers

The first investigation involved checking the configurable SPI registers.

Important registers:

| Register | Purpose |
|---|---|
| SPI_CR1 | SPI master/slave mode, CPOL, CPHA, prescaler, SSM, SPE |
| SPI_CR2 | Interrupt enables, DMA enables, frame configuration |
| SPI_SR | TXE, RXNE, BSY, MODF, OVR |
| SPI_DR | Transmit and receive data |

The following parameters were rechecked:

- Master/slave configuration.
- SPI clock polarity.
- SPI clock phase.
- Software and hardware NSS management.
- SPI peripheral enable.
- RXNE interrupt enable.
- NVIC interrupt enable.
- SPI status flags.

## 10.3 Step 2: Investigating the MODF Error

During debugging, the MODF flag was found to be HIGH.

This was a critical observation.

### Why Was MODF Occurring?

The STM32 was intended to operate as the SPI master, while Arduino was the SPI slave.

However, the STM32 master must manage its NSS/CS configuration correctly.

When software slave management is disabled (SSM = 0), the STM32 monitors its hardware NSS input for master-mode fault detection.

If NSS becomes LOW unexpectedly while the peripheral is configured for hardware NSS input management, MODF can be generated.

This is especially important when the same physical NSS line is being used as the chip-select signal for the Arduino slave.

### How Software NSS Management Solves This

One common solution is to use software NSS management on the STM32:

```c
SPI_SSMConfig(SPI2, ENABLE);
SPI_SSIConfig(SPI2, ENABLE);
```

Conceptually:

- SSM = 1 enables software slave management.
- SSI = 1 keeps the internal NSS state HIGH.
- Hardware NSS monitoring is no longer used to determine master-mode validity.

The external CS signal for Arduino should then be controlled separately through a normal STM32 GPIO output.

For example:

```text
STM32 PB12 (GPIO Output) ------> Arduino CS
```

This allows the STM32 to assert the Arduino's CS LOW without causing its own SPI peripheral to interpret that external LOW level as a master-mode fault.

**Important:** This is one possible explanation for the observed MODF. The exact cause must be verified using the CR1 configuration, NSS pin configuration, and register values at the time of the fault.

### What Happens When MODF Occurs?

- MODF flag is set.
- MSTR is cleared by hardware.
- SPE is cleared by hardware.
- Master operation is disrupted.

Consequently, the STM32 may appear to have entered slave mode automatically.

This was an important clue during the debugging process.

## 10.4 Step 3: Investigating the Receive API

During the investigation, the receive function was also found not to be working correctly.

This highlighted an important distinction between SPI transmission and reception in master mode.

When the STM32 master wants to receive data:

1. It must generate SCK.
2. It must transmit dummy data to generate clock pulses.
3. Arduino shifts out its stored data.
4. STM32 receives the incoming data.
5. RXNE becomes HIGH.
6. The SPI interrupt handler reads SPI_DR.
7. The received byte is stored in the buffer.

Simply enabling RXNEIE does not generate SCK.

Therefore, an interrupt-based receive API must be designed to coordinate the transmit and receive operations in master mode.

## 10.5 Step 4: Protocol Decoding Using Saleae Logic Analyzer

Register inspection alone was not sufficient to establish whether the physical communication was correct.

The Saleae Logic Analyzer was used to inspect the SPI communication.

The following signals were monitored:

- SCK
- MOSI
- MISO
- CS/NSS

The SPI protocol decoder was configured according to the communication settings.

| Parameter | Configuration |
|---|---|
| Clock | SCK |
| MOSI | MOSI |
| MISO | MISO |
| Enable | CS |
| Clock polarity | According to SPI configuration |
| Clock phase | According to SPI configuration |
| Bit order | MSB first |
| Data width | 8 bits |

### What Protocol Decoding Helped Verify

1. Whether STM32 was generating SCK.
2. Whether CS was asserted correctly.
3. Whether STM32 was transmitting dummy data.
4. Whether Arduino was shifting out the expected message on MISO.
5. Whether the decoded bytes matched the original Serial Monitor message.

This separated physical communication problems from firmware-level problems.

## 10.6 Step 5: Resolution and Debugging Approach

The debugging process involved:

1. Rechecking SPI configuration registers.
2. Investigating the MODF status flag.
3. Examining the NSS management configuration.
4. Inspecting the SPI receive API implementation.
5. Checking whether the master was generating sufficient clock pulses.
6. Verifying the actual SPI signals using the logic analyzer.
7. Using protocol decoding to verify the transmitted and received bytes.
8. Resolving the receive-side and configuration issues.

### Debugging Lessons Learned

| Problem | Debugging Approach |
|---|---|
| Message not appearing in ITM | Verify the complete data path |
| SPI communication failure | Inspect CR1, CR2 and SR |
| MODF flag HIGH | Check SSM, SSI and NSS configuration |
| Unexpected master-mode loss | Inspect MSTR and SPE |
| Receive API not working | Inspect RXNE handling and clock generation |
| Missing SCK | Verify master transmission |
| Missing Arduino response | Check slave configuration, CS and MISO |
| Incorrect decoded message | Check SPI mode, bit order and data width |
| Missing receive data | Verify CS, SCK, MISO and interrupt handling |

### Most Important Debugging Lesson

A successful embedded communication system requires verification at multiple levels:

1. **Register level:** Are peripheral registers configured correctly?
2. **Processor level:** Are interrupts and NVIC configured correctly?
3. **Driver level:** Are APIs managing buffers and peripheral states correctly?
4. **Hardware level:** Are the electrical signals correct?
5. **Protocol level:** Are the transmitted and received bytes correct?

---

# 11. Important Interview Questions

## SPI Fundamentals

**Q1. What is the difference between TXE and RXNE?**

TXE indicates that the transmit buffer is ready for new data, whereas RXNE indicates that received data is available to be read.

**Q2. What is the difference between TXE and BSY?**

TXE indicates transmit-buffer availability. BSY indicates whether the SPI peripheral is currently busy.

**Q3. Why does SPI require a receive buffer even during transmission?**

SPI is full duplex. Every transmitted frame simultaneously generates a received frame.

**Q4. What is an SPI overrun error?**

It occurs when new receive data arrives before the previous received data has been read.

**Q5. How do you clear OVR on STM32F446RE?**

Read SPI_DR followed by SPI_SR, according to the peripheral reference manual.

**Q6. Why does an SPI master need to transmit dummy bytes to receive data?**

Because the master generates the SPI clock. Transmitting dummy bytes generates clock pulses that allow the slave to shift out its data.

## Interrupts and Processor

**Q7. What is an exception?**

An exception is an event that causes the processor to execute a dedicated exception handler.

**Q8. What is the NVIC?**

The Nested Vectored Interrupt Controller manages interrupt requests, priorities, and exception entry.

**Q9. What is interrupt nesting?**

It is the ability of a higher-priority interrupt to preempt a lower-priority interrupt.

**Q10. Why should an ISR be short?**

Long interrupt handlers increase interrupt latency, delay other interrupts, and reduce overall system responsiveness.

## Driver Development

**Q11. What is the difference between blocking and non-blocking APIs?**

Blocking APIs wait for an operation to complete. Non-blocking APIs initiate the operation and return while it continues through interrupts or DMA.

**Q12. Why use interrupt-based SPI communication?**

It reduces CPU busy-waiting and allows the application to perform other tasks while communication is in progress.

**Q13. Why do we maintain a driver handle?**

The handle stores the peripheral configuration, buffer pointers, transfer lengths, and driver state required to manage asynchronous operations.

**Q14. Can an SPI slave generate the clock?**

No. In conventional SPI operation, the master generates SCK.

## Debugging

**Q15. What causes MODF?**

A mode fault can occur when the SPI peripheral detects an invalid master-mode NSS condition, particularly when hardware NSS management is used.

**Q16. What happens when MODF occurs?**

The hardware clears SPE and MSTR, disrupting master operation.

**Q17. How can software NSS management help prevent MODF?**

With SSM enabled and SSI set appropriately, the peripheral uses internal software NSS management instead of monitoring the external NSS input for master-mode validity.

**Q18. What is semihosting?**

Semihosting allows an embedded application to request input/output services from a debugger running on the host computer.

**Q19. What is SWV/ITM?**

SWV is a trace mechanism, and ITM provides software-generated trace messages through stimulus ports.

**Q20. What is the difference between ITM and UART debugging?**

ITM uses the processor's trace infrastructure and SWO output, whereas UART uses a dedicated serial peripheral and TX/RX communication lines.

**Q21. Why use a logic analyzer during SPI debugging?**

It allows physical SPI signals to be captured and decoded, helping distinguish hardware/protocol problems from firmware problems.

---

# 12. Key Takeaways

Through this advanced SPI driver development exercise, the following concepts were explored:

- Understanding SPI status flags at register level.
- Understanding Cortex-M4 exception handling.
- Understanding FPU and software floating-point operations.
- Understanding semihosting and alternative debugging techniques.
- Differentiating blocking and non-blocking APIs.
- Developing interrupt-driven SPI transmission and reception.
- Understanding RXNE, TXE, MODF, OVR and BSY.
- Implementing STM32-master and Arduino-slave SPI communication.
- Understanding why the SPI master must generate clock pulses for reception.
- Investigating receive API implementation issues.
- Debugging mode faults through register inspection.
- Verifying communication through Saleae protocol decoding.
- Understanding the difference between software debugging and hardware-level debugging.

## Final Lesson

Embedded debugging should never depend on firmware assumptions alone.

A reliable debugging process combines:

1. Register-level inspection.
2. Interrupt and processor-state analysis.
3. Driver API verification.
4. Physical signal measurement.
5. Protocol decoding.

Understanding all five levels is essential for developing reliable embedded firmware.
