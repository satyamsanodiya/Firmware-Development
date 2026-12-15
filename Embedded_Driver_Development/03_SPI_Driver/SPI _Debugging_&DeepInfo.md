# SPI Driver Development – Advanced Concepts and Debugging

## Overview

This document covers advanced concepts encountered during SPI driver development using the STM32F446RE (ARM Cortex-M4).

The objective is to understand not only how SPI works, but also how the processor handles interrupts, how non-blocking driver APIs are developed, how communication errors are detected, and how to debug real hardware-level issues.

### Topics Covered

1. SPI Status Register (SR) Flags
2. Processor Architecture and Exception Handling
3. FPU and Software Floating-Point Operations
4. Semihosting and SWV/ITM Debugging
5. Blocking vs Non-Blocking APIs
6. SPI Interrupt Architecture
7. SPI Interrupt-Based Send and Receive APIs
8. SPI Overrun Error (OVR)
9. Practical Exercise: Arduino-to-STM32 SPI Communication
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

- TXE = 1: Transmit buffer is empty and new data can be written.
- TXE = 0: Transmit buffer is not ready for new data.

Example:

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

Example:

```c
while (!(SPI2->SR & (1 << SPI_SR_RXNE)));

uint8_t received_data = SPI2->DR;
```

Reading the data register consumes the received data and clears RXNE under normal operation.

### 1.3 BSY – Busy Flag

BSY indicates whether the SPI peripheral is currently performing a communication operation.

- BSY = 1: SPI is busy.
- BSY = 0: SPI is not busy.

Example:

```c
while (SPI2->SR & (1 << SPI_SR_BSY));
```

This is useful when checking whether the final transmission has completed.

**Interview point:** TXE and BSY are different.

TXE = The transmit buffer can accept another byte.

BSY = The SPI peripheral is still performing a communication operation.

### 1.4 MODF – Mode Fault

MODF indicates a mode fault condition.

It is particularly important when SPI operates in master mode with hardware NSS management.

In a typical hardware-NSS master configuration, if the NSS input becomes LOW unexpectedly, the SPI peripheral detects a mode fault.

When MODF occurs:

- MODF flag is set.
- SPI master mode is cleared by hardware.
- The SPE bit is cleared by hardware.
- The peripheral can stop operating as the intended master.

This can make it appear that the STM32 has unexpectedly switched to slave mode.

**Important:** MODF does not mean that the SPI peripheral has intentionally reconfigured itself as a slave. It means that the master configuration was disrupted by a mode fault.

To clear MODF, the STM32 reference manual specifies reading SPI_SR followed by writing SPI_CR1.

### 1.5 OVR – Overrun Error

OVR occurs when new received data arrives before the previous received data has been read.

For example:

1. STM32 receives byte A.
2. RXNE becomes 1.
3. The processor does not read the data register.
4. Another byte B arrives.
5. The previous unread data is overwritten or lost.
6. OVR becomes 1.

This is particularly important in full-duplex SPI because every transmitted byte also generates a received byte.

We'll discuss this in detail later.

---

# 2. Processor Architecture and Exception Handling

Before developing interrupt-based drivers, it is important to understand how the processor handles interrupts.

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

For example:

```text
SPI Peripheral
      |
      | Interrupt Request
      v
     NVIC
      |
      | Interrupt Accepted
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

For example:

```c
void SPI2_IRQHandler(void)
{
    // SPI2 interrupt handling code
}
```

The interrupt handler must have the correct name corresponding to the interrupt vector defined by the STM32 startup file.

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

This mechanism is known as hardware exception entry and return.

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

This is called nested interrupt handling.

**Interview point:** Lower numerical priority values represent higher urgency in the Cortex-M NVIC.

---

# 3. FPU and Software Floating-Point Operations

The STM32F446RE uses the ARM Cortex-M4F processor.

The F indicates that the processor includes a hardware Floating-Point Unit (FPU).

### 3.1 What is an FPU?

An FPU is a hardware unit designed to perform floating-point mathematical operations.

Examples:

```c
float a = 10.5f;
float b = 2.5f;

float result = a + b;
```

With hardware floating-point support, the processor can execute floating-point operations using dedicated FPU instructions.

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

Conceptually:

```c
SCB->CPACR |= (0xF << 20);
```

The exact initialization sequence should follow the STM32 startup and compiler configuration.

### 3.4 Lazy Stacking

The Cortex-M4F also supports lazy floating-point context stacking.

When an interrupt occurs, the processor does not necessarily save the entire floating-point context immediately.

If the interrupt handler actually uses floating-point registers, the processor can save the additional context when needed.

This reduces interrupt-entry overhead when floating-point operations are not used inside interrupt handlers.

**Interview point:** The FPU improves floating-point performance, but it does not make every mathematical operation faster. Integer operations do not automatically benefit from the FPU.

---

# 4. Semihosting and SWV/ITM Debugging

Debug output is extremely useful during embedded development.

There are different ways to send debugging information from an STM32 to a PC.

Two important concepts are:

1. Semihosting
2. Serial Wire Viewer (SWV) using Instrumentation Trace Macrocell (ITM)

They are related to debugging, but they work differently.

## 4.1 What is Semihosting?

Semihosting allows an embedded application to communicate with the debugger running on the host computer.

It can be used for:

- Printing messages to the debugger console.
- Reading or writing files on the host.
- Basic input/output operations.
- Debugging applications without implementing a UART interface.

For example:

```c
printf("Hello from STM32\n");
```

When semihosting is configured, the output can be redirected through the debugger to the host PC.

### 4.2 How Semihosting Works Internally

Semihosting uses a special instruction to request a service from the debugger.

On ARM Cortex-M, the instruction commonly used is BKPT.

The basic flow:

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
 Debug Monitor / Debugger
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

**Important limitation:** Semihosting depends on debugger support. If the debugger is not connected or semihosting is not configured correctly, the application may block or encounter a fault.

It is therefore generally unsuitable for production firmware or timing-critical applications.

## 4.3 What is SWV?

Serial Wire Viewer (SWV) is a debugging and trace technology supported by Cortex-M processors.

It can provide:

- ITM software-generated messages.
- Event tracing.
- Exception tracing.
- Data tracing.
- Profiling information.

SWV uses the Serial Wire Debug (SWD) infrastructure and the trace output mechanism.

The STM32F446RE supports SWV debugging.

## 4.4 What is ITM?

Instrumentation Trace Macrocell (ITM) is a trace component inside the ARM Cortex-M processor.

It provides stimulus ports through which software can send trace information.

For example:

```c
ITM_SendChar('A');
```

This sends a character through an ITM stimulus port.

A typical debugging flow:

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
   TPIU / SWO
       |
       v
 ST-LINK Debugger
       |
       v
 SWV ITM Data Console
```

The ITM output is transmitted through the SWO pin when the trace infrastructure is configured.

### 4.5 Semihosting vs SWV/ITM

| Feature | Semihosting | SWV/ITM |
|---|---|---|
| Communication | Debugger-mediated requests | Trace output |
| Mechanism | BKPT instruction | ITM stimulus ports |
| Requires debugger | Yes | Debug probe required for viewing |
| Output speed | Generally slower | Generally faster |
| Application blocking | Can block significantly | Usually lower overhead |
| Typical use | Debug output and host I/O | Runtime tracing and debug messages |
| Production suitability | Poor | Better, but still debug infrastructure |

**Important distinction:** SWV/ITM is not semihosting. They are separate debugging mechanisms.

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

The application can continue performing other work while the SPI peripheral handles communication.

Example:

```c
SPI_SendDataIT(SPI2, TxBuffer, Len);
```

The function:

1. Stores the transmit buffer address.
2. Stores the transfer length.
3. Changes the SPI driver state.
4. Enables the required SPI interrupt.
5. Returns immediately.

The actual data transfer is handled by the SPI interrupt handler.

### Example execution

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

### Important difference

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

For example, the processor can respond to:

- Overrun errors.
- Mode faults.
- Frame format errors.

Error handling is important because an interrupt-driven application should not silently continue after a communication failure.

---

# 7. SPI Interrupt-Based Send and Receive APIs

Now we can understand how the SPI driver uses interrupts to perform non-blocking communication.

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

        // Enable TXE interrupt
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

        // Enable RXNE interrupt
        pSPIHandle->pSPIx->CR2 |= (1 << SPI_CR2_RXNEIE);
    }

    return state;
}
```

This is a conceptual implementation. A production driver must also account for master/slave operation, full/half duplex, transfer size, and error conditions.

### 7.4 SPI Interrupt Handler

The interrupt handler checks the status flags and performs the required operation.

Conceptually:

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

### 7.5 Transmit Handling

When TXE is set:

1. Check whether transmission is active.
2. Write the next byte to SPI_DR.
3. Increment the transmit buffer pointer.
4. Decrement the remaining length.
5. Disable TXEIE when all bytes have been loaded.

The final transfer must still be allowed to complete before reporting transmission completion.

### 7.6 Receive Handling

When RXNE is set:

1. Read SPI_DR.
2. Store the received byte in the receive buffer.
3. Increment the receive buffer pointer.
4. Decrement the remaining length.
5. Disable RXNEIE when the requested data has been received.

### 7.7 Application Callback

After the transfer completes, the driver can notify the application through a callback.

For example:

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
STM32 Master                 SPI Peripheral

Transmit Byte A  --------->  Slave

Receive Byte A  <---------   Slave

Transmit Byte B  --------->  Slave

Receive Byte B  <---------   Slave
```

Even if the application only wants to transmit data, the receive side is still active.

If the processor does not read incoming data, the receive buffer can become full.

When another frame arrives before the previous data is read, OVR can occur.

### 8.2 Example Scenario

Suppose the STM32 sends five bytes:

```text
Byte 1 → 0x48
Byte 2 → 0x65
Byte 3 → 0x6C
Byte 4 → 0x6C
Byte 5 → 0x6F
```

If the receiver does not read the incoming data:

1. First byte arrives.
2. RXNE becomes 1.
3. Second byte arrives before the first is read.
4. OVR becomes 1.
5. The receive sequence is no longer reliable.

### 8.3 How to Clear OVR?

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

This sequence clears the OVR condition.

**Important:** Follow the reference manual for the exact flag-clearing sequence. Different SPI peripheral implementations may have different requirements.

### 8.4 How to Prevent OVR?

There are several approaches:

- Enable RXNE interrupt and read received data.
- Use DMA for high-speed or large transfers.
- Read and discard unwanted received bytes during transmit-only operations.
- Ensure the application processes incoming data at an appropriate rate.

**Interview point:** In SPI full-duplex operation, transmitting data without handling received data can cause an overrun error.

---

# 9. Practical Exercise: Arduino-to-STM32 SPI Communication

This exercise combines SPI interrupt handling, debugging output, and practical hardware communication.

### Objective

Develop an application in which:

- Arduino acts as the SPI master.
- STM32F446RE acts as the SPI slave.
- The user sends a message through Arduino IDE Serial Monitor.
- Arduino receives the message from the Serial Monitor.
- Arduino transfers the message to STM32 through SPI.
- STM32 receives the message using interrupt-based SPI communication.
- STM32 prints the received message through SWV/ITM.

### System Architecture

```text
              USER
                |
                v
       Arduino IDE Serial Monitor
                |
                v
          Arduino UNO
          SPI MASTER
                |
                |
          SPI Communication
                |
                v
         STM32F446RE
          SPI SLAVE
                |
                v
         SPI Interrupt
                |
                v
       Receive Buffer (RAM)
                |
                v
          ITM / SWV
                |
                v
         STM32CubeIDE
         SWV ITM Console
```

### 9.1 Hardware Connections

| Arduino UNO | STM32F446RE |
|---|---|
| D13 – SCK | PB13 – SPI2_SCK |
| D11 – MOSI | PB15 – SPI2_MOSI |
| D12 – MISO | PB14 – SPI2_MISO |
| D10 – CS | PB12 – SPI2_NSS |
| GND | GND |

Use a suitable level shifter if connecting 5 V Arduino UNO signals to the 3.3 V STM32.

### 9.2 Application Workflow

1. User opens Arduino IDE Serial Monitor.
2. User enters a message.
3. Arduino reads the message from its UART interface.
4. Arduino pulls CS LOW.
5. Arduino transmits the message through SPI.
6. STM32 receives each byte through SPI interrupts.
7. STM32 stores the incoming bytes in a receive buffer.
8. After the complete message is received, STM32 sends it to the ITM stimulus port.
9. The message appears in the STM32CubeIDE SWV ITM Data Console.

### 9.3 Why Use Interrupt-Based Reception?

In polling mode, the processor continuously checks RXNE.

In interrupt mode, the SPI peripheral generates an interrupt whenever received data becomes available.

This allows the application to perform other operations while waiting for incoming SPI data.

### 9.4 Important Design Considerations

- Configure STM32 SPI2 as slave.
- Configure Arduino as SPI master.
- Ensure both devices use the same SPI mode.
- Ensure both devices use the same bit order.
- Configure CS correctly.
- Make sure the STM32 receive buffer has sufficient capacity.
- Handle message termination using a newline, fixed length, or another defined protocol.
- Read the SPI data register when RXNE becomes set.
- Handle OVR and other error flags.

A useful improvement is to include a message length or delimiter in the communication protocol rather than assuming that every transfer contains a fixed number of bytes.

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
         |
         v
     SPI Master
         |
         v
    STM32 SPI Slave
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

The problem could have originated from:

- Arduino serial reception.
- Arduino SPI transmission.
- Hardware connections.
- STM32 SPI configuration.
- SPI interrupt configuration.
- Receive API implementation.
- Receive buffer management.
- ITM/SWV configuration.

Instead of immediately modifying the code, the debugging process focused on checking the peripheral configuration and communication behavior.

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

This helped narrow down the problem to the SPI receive and configuration handling.

## 10.3 Step 2: Investigating the MODF Error

During debugging, the MODF flag was found to be HIGH.

This was a critical observation.

MODF indicates that the SPI peripheral has detected a mode fault.

In hardware-NSS master mode, an unexpected LOW level on NSS can cause this condition.

When MODF occurs:

- The MODF flag is set.
- SPE is cleared by hardware.
- MSTR is cleared by hardware.
- The STM32 can no longer operate as the intended SPI master.

This explains why the peripheral can appear to enter slave mode unexpectedly.

### Important debugging observation

During investigation, the problem was traced to the receive function implementation.

The receive function was not working correctly, and the resulting configuration/state handling was associated with the MODF condition.

This highlighted the importance of verifying not only the SPI initialization function but also the implementation of individual driver APIs.

**Technical note:** A receive function does not inherently cause MODF. MODF is caused by the peripheral's mode-fault conditions. Therefore, when documenting or debugging this issue, verify the actual NSS configuration, CR1 values, and register changes before concluding that a receive API directly generated the fault.

## 10.4 Step 3: Why Register Inspection Was Not Enough

Checking the configuration registers is important, but it does not always prove that the physical communication is correct.

For example:

- GPIO alternate functions can be configured incorrectly.
- The SPI clock may not be generated.
- MOSI may not contain the expected data.
- CS may not be asserted correctly.
- Clock polarity and phase may not match.

Therefore, the next step was to inspect the actual communication signals.

## 10.5 Step 4: Protocol Decoding Using Saleae Logic Analyzer

The Saleae Logic Analyzer was used to inspect the SPI communication.

This was an important step because it allowed the physical signals to be verified independently of the firmware's interpretation.

The following signals were monitored:

- SCK
- MOSI
- MISO
- CS/NSS

The SPI protocol decoder was configured according to the communication settings.

Important decoder settings:

| Parameter | Configuration |
|---|---|
| Clock | SCK |
| MOSI | MOSI |
| MISO | MISO |
| Enable | CS/NSS |
| Clock polarity | According to SPI configuration |
| Clock phase | According to SPI configuration |
| Bit order | MSB first |
| Data width | 8 bits |

### What Protocol Decoding Helped Verify

1. Whether Arduino was actually transmitting data.
2. Whether SCK pulses were present.
3. Whether MOSI contained the expected message.
4. Whether CS was asserted correctly.
5. Whether the decoded bytes matched the Serial Monitor input.

This separated physical communication problems from STM32 software problems.

## 10.6 Step 5: Resolving the Problem

The debugging process involved:

1. Rechecking SPI configuration registers.
2. Investigating the MODF status flag.
3. Examining the SPI receive API implementation.
4. Checking the actual communication signals with the logic analyzer.
5. Using protocol decoding to verify transmitted data.
6. Identifying and resolving the receive-side/configuration issue.

The key lesson was that peripheral debugging requires both register-level investigation and physical signal-level verification.

### Debugging Lessons Learned

| Problem | Debugging Approach |
|---|---|
| Message not appearing in ITM | Verify the complete data path |
| SPI communication failure | Inspect CR1, CR2 and SR |
| MODF flag HIGH | Check NSS management and MSTR/SPE |
| Receive API not working | Inspect RXNE handling and buffer updates |
| Uncertain SPI transmission | Use a logic analyzer |
| Incorrect decoded message | Check SPI mode, bit order and data width |
| Missing receive data | Verify CS, SCK, MOSI and interrupt handling |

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

## Interrupts and Processor

**Q6. What is an exception?**

An exception is an event that causes the processor to execute a dedicated exception handler.

**Q7. What is the NVIC?**

The Nested Vectored Interrupt Controller manages interrupt requests, priorities, and exception entry.

**Q8. What is interrupt nesting?**

It is the ability of a higher-priority interrupt to preempt a lower-priority interrupt.

**Q9. What happens when an interrupt occurs?**

The processor saves its exception context, executes the corresponding handler, restores the context, and resumes normal execution.

## Driver Development

**Q10. What is the difference between blocking and non-blocking APIs?**

Blocking APIs wait for an operation to complete. Non-blocking APIs initiate the operation and return while it continues through interrupts or DMA.

**Q11. Why use interrupt-based SPI communication?**

It reduces CPU busy-waiting and allows the application to perform other tasks while communication is in progress.

**Q12. Why do we maintain a driver handle?**

The handle stores the peripheral configuration, buffer pointers, transfer lengths, and driver state required to manage asynchronous operations.

**Q13. Why should an ISR be short?**

Long interrupt handlers increase interrupt latency, delay other interrupts, and reduce overall system responsiveness.

## Debugging

**Q14. What causes MODF?**

A mode fault can occur when the SPI peripheral detects an invalid master-mode NSS condition, particularly when hardware NSS management is used.

**Q15. What happens when MODF occurs?**

The hardware clears SPE and MSTR, disrupting master operation.

**Q16. What is semihosting?**

Semihosting allows an embedded application to request input/output services from a debugger running on the host computer.

**Q17. What is SWV/ITM?**

SWV is a trace mechanism, and ITM provides software-generated trace messages through stimulus ports.

**Q18. Why use a logic analyzer during SPI debugging?**

It allows physical SPI signals to be captured and decoded, helping distinguish hardware/protocol problems from firmware problems.

---

# 12. Key Takeaways

Through this advanced SPI driver development exercise, the following concepts were explored:

- Understanding SPI status flags at register level.
- Understanding Cortex-M4 exception handling.
- Understanding FPU and software floating-point operations.
- Understanding semihosting and SWV/ITM debugging.
- Differentiating blocking and non-blocking APIs.
- Developing interrupt-driven SPI transmission and reception.
- Understanding RXNE, TXE, MODF, OVR and BSY.
- Implementing Arduino-to-STM32 SPI communication.
- Investigating receive API implementation issues.
- Debugging mode faults through register inspection.
- Verifying communication through Saleae protocol decoding.

**Most important lesson:**

Embedded debugging should never depend on firmware assumptions alone.

A reliable debugging process combines:

1. Register-level inspection.
2. Interrupt and processor-state analysis.
3. Driver API verification.
4. Physical signal measurement.
5. Protocol decoding.

Understanding all five levels is essential for developing reliable embedded firmware.
