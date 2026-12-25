# Bare-Metal SPI Command-Based Communication | STM32F446RE & Arduino Uno

## 1. Project Overview

This project demonstrates the implementation of a command-based communication system between an STM32F446RE microcontroller operating as an SPI Master and an Arduino Uno operating as an SPI Slave.

The application is developed using custom register-level GPIO and SPI peripheral drivers written in Embedded C, without relying on STM32 HAL peripheral drivers.

The STM32 generates predefined commands through user-button interactions. The Arduino receives these commands, interprets their purpose, performs the requested operation, and returns the appropriate response to the STM32.

The project combines bare-metal firmware development with practical hardware interfacing, communication protocol design, peripheral configuration, debugging, signal analysis, and system-level validation.

The primary objective is not simply to establish SPI communication, but to understand how independently developed peripheral drivers can be integrated into a functional embedded system and how communication failures can be identified and resolved using professional debugging techniques.

---

## 2. Project Objectives

- Apply bare-metal driver development knowledge to a practical embedded application.
- Establish full-duplex SPI communication between two different microcontroller architectures.
- Develop a command-based communication protocol over SPI.
- Implement software-level ACK and NACK mechanisms.
- Perform remote LED control and LED status monitoring.
- Acquire analog sensor data from a peripheral device.
- Transfer strings and retrieve peripheral identification information.
- Understand SPI transmission and reception synchronization.
- Interface 3.3 V and 5 V microcontroller systems using a logic level shifter.
- Implement firmware debugging through semihosting.
- Capture, analyze, and decode SPI signals using a logic analyzer.
- Identify and resolve hardware-level and firmware-level communication problems.
- Establish a foundation for future FreeRTOS-based application development.

---

## 3. Hardware and Software Requirements

### Hardware Components

| Component | Purpose |
|---|---|
| STM32 Nucleo-F446RE | SPI Master and application controller |
| Arduino Uno | SPI Slave and command execution device |
| 4-channel logic level shifter | Voltage-level translation |
| 8-channel logic analyzer | Digital signal capture and protocol analysis |
| LED | Remote output control and status monitoring |
| Current-limiting resistor | LED protection |
| Breadboard | External circuit implementation |
| Jumper wires | Hardware interconnections |
| USB cables | Programming and debugging |

### Software and Development Tools

| Tool | Purpose |
|---|---|
| STM32CubeIDE | STM32 firmware development and debugging |
| Arduino IDE | Arduino slave firmware development |
| Embedded C | Register-level driver and application development |
| Saleae Logic 2 | SPI signal analysis and protocol decoding |
| OpenOCD | Debug server and semihosting support |
| ARM GNU Toolchain | Compilation and linking |
| Git and GitHub | Version control and project documentation |

---

## 4. System Architecture

The system consists of two microcontrollers communicating through a full-duplex SPI interface.

The STM32 acts as the main application controller, while the Arduino acts as a remote peripheral responsible for executing commands and returning requested information.

```text
                    User Button
                         |
                         v
              +----------------------+
              |   STM32F446RE        |
              |     SPI Master       |
              |                      |
              |  Application Layer   |
              |  Custom SPI Driver   |
              |  Custom GPIO Driver  |
              +----------+-----------+
                         |
                 SPI Communication
                         |
              +----------+-----------+
              | 4-Channel Logic      |
              | Level Shifter        |
              |     3.3V <-> 5V      |
              +----------+-----------+
                         |
              +----------+-----------+
              |     Arduino Uno      |
              |      SPI Slave       |
              |                      |
              |   Command Handling   |
              +-----+----------+-----+
                    |          |
                    v          v
                   LED     Analog Input
                   D9           A0
```

### Debugging and Monitoring Architecture

```text
STM32F446RE
     |
     +---- ST-LINK / OpenOCD
     |             |
     |       STM32CubeIDE Console
     |          (Semihosting)
     |
     +---- SPI Communication ---- Arduino Uno
                 |                     |
                 |                USB Serial
                 |                     |
          Logic Analyzer         Serial Monitor
                 |
           Saleae Logic 2
```

This architecture provides three different levels of system observation:

- **Master-side debugging:** STM32CubeIDE console.
- **Slave-side debugging:** Arduino Serial Monitor.
- **Communication-level debugging:** Logic analyzer and SPI protocol decoder.

Combining these debugging methods makes it possible to distinguish application errors from peripheral configuration and physical communication problems.

---

## 5. Hardware Interfacing and Pin Configuration

The SPI2 peripheral of the STM32F446RE is used for communication.

### SPI Pin Mapping

| SPI Signal | STM32F446RE | Arduino Uno | Direction |
|---|---|---|---|
| NSS / SS | PB12 | D10 | Master to Slave |
| SCK | PB13 | D13 | Master to Slave |
| MISO | PB14 | D12 | Slave to Master |
| MOSI | PB15 | D11 | Master to Slave |
| GND | GND | GND | Common reference |

All STM32 SPI2 pins are configured using Alternate Function 5 (AF5).

### Additional Pin Configuration

| Pin | Device | Function |
|---|---|---|
| PC13 | STM32 | User-button input |
| D9 | Arduino | External LED control |
| A0 | Arduino | Analog input acquisition |

### Voltage-Level Compatibility

The STM32F446RE operates with 3.3 V logic, whereas the Arduino Uno operates with 5 V logic.

A four-channel logic level shifter is used to provide appropriate voltage-level translation between the two devices.

```text
 STM32F446RE        Level Shifter       Arduino Uno
  3.3V Side                              5V Side

 PB13 (SCK)  -------> [ CH1 ] ---------> D13 (SCK)

 PB15 (MOSI) -------> [ CH2 ] ---------> D11 (MOSI)

 PB14 (MISO) <------- [ CH3 ] <--------- D12 (MISO)

 PB12 (NSS)  -------> [ CH4 ] ---------> D10 (SS)

 GND         -------------------------- GND
```

A common ground reference is maintained between the microcontrollers, level shifter, and logic analyzer.

The propagation delay and switching characteristics of the level shifter are also important considerations when selecting the SPI operating frequency.

---

## 6. Firmware Architecture

The STM32 application follows a layered firmware architecture.

```text
+--------------------------------------+
|          Application Layer           |
|                                      |
|  Command generation                  |
|  User-button handling                |
|  Response verification               |
|  Debug messages                      |
+--------------------------------------+
                   |
+--------------------------------------+
|       Peripheral Driver Layer        |
|                                      |
|  GPIO Driver                         |
|  SPI Driver                          |
|  Peripheral clock control            |
|  Transmission and reception APIs     |
+--------------------------------------+
                   |
+--------------------------------------+
|        Device-Specific Layer         |
|                                      |
|  Peripheral base addresses           |
|  Register definitions                |
|  Bit-position definitions            |
|  Memory-mapped register structures   |
+--------------------------------------+
                   |
+--------------------------------------+
|          STM32F446RE Hardware        |
|                                      |
|  GPIO | RCC | SPI2 | Cortex-M4        |
+--------------------------------------+
```

The application layer uses the previously developed GPIO and SPI driver APIs instead of directly configuring peripheral registers for every operation.

This approach provides:

- Separation between application logic and hardware configuration.
- Reusability of peripheral drivers.
- Improved firmware readability and maintainability.
- Easier peripheral-level debugging.
- Better understanding of hardware abstraction.
- Easier integration with future embedded applications and RTOS-based systems.

---

## 7. SPI Peripheral Configuration

The SPI2 peripheral is configured with the following parameters:

| Configuration Parameter | Selected Configuration |
|---|---|
| SPI peripheral | SPI2 |
| Device mode | Master |
| Bus configuration | Full Duplex |
| Data frame format | 8-bit |
| Bit order | MSB First |
| Clock polarity (CPOL) | 0 |
| Clock phase (CPHA) | 0 |
| SPI mode | Mode 0 |
| Initial clock prescaler | DIV2 |
| Final clock prescaler | DIV32 |
| Final SPI clock frequency | 500 kHz |
| Slave management | Hardware NSS |
| SSM | Disabled |
| SSOE | Enabled |
| Communication methodology | Polling-based |

### SPI Mode 0

In SPI Mode 0:

- The clock remains LOW during the idle state.
- Data is sampled on the rising edge of the clock.
- Subsequent data bits are shifted on the falling edge.
- Both master and slave must use compatible clock polarity and phase configurations.

```text
          Sample       Sample       Sample
             |            |            |
             v            v            v
SCK  _______|‾‾‾|________|‾‾‾|________|‾‾‾|____
 
DATA -------< D7 >-------< D6 >-------< D5 >----

             Rising edge sampling
             Falling edge shifting
```

Incorrect CPOL or CPHA configuration can result in incorrect data interpretation even when clock and data signals are physically present.

### Hardware Slave Selection

Hardware slave management is implemented using the NSS output of the STM32 SPI peripheral.

With software slave management disabled and SSOE enabled, the SPI peripheral controls the slave-select signal.

```text
NSS  ‾‾‾‾‾‾‾|________________________|‾‾‾‾‾‾

SCK  _________|‾|_|‾|_|‾|_|‾|___________

              <--- Communication --->
```

In the current application, SPI is enabled before the first command and remains enabled throughout the five-command sequence. NSS therefore remains active across the sequence.

After the final command, the application checks the BSY flag before disabling SPI and releasing the slave-select signal.

---

## 8. Command-Based Communication Protocol

SPI defines the mechanism for transferring data between devices, but it does not define the meaning of the transferred data.

An application-level communication protocol is therefore required to allow the Arduino to identify the operation requested by the STM32.

The implemented protocol consists of:

- Command code.
- Acknowledgment or negative acknowledgment.
- Command arguments.
- Optional data payload.
- Optional response data.

### Supported Commands

| Command | Command Code | Function |
|---|---|---|
| CMD_LED_CONTROL | `0x50` | Control an external LED |
| CMD_SENSOR_READ | `0x51` | Read analog input data |
| CMD_LED_READ | `0x52` | Read LED status |
| CMD_PRINT | `0x53` | Transfer a text message |
| CMD_ID_READ | `0x54` | Retrieve slave identification |

### Command Frame Format

```text
+--------------+--------------+------------------+
| Command Code |  Argument 1  |    Argument 2    |
+--------------+--------------+------------------+
     1 Byte       Optional         Optional
```

The arguments and response length depend on the selected command.

### Command Arguments

| Command | Argument 1 | Argument 2 | Response |
|---|---|---|---|
| LED Control | Digital pin number | ON/OFF value | LED operation |
| Sensor Read | Analog pin number | None | 1-byte sensor data |
| LED Read | Digital pin number | None | 1-byte LED status |
| Print | Message length | Message bytes | Message displayed on slave |
| ID Read | None | None | Device identification string |

The current implementation uses a one-byte message-length field and a ten-character device identification response.

---

## 9. ACK and NACK Mechanism

Unlike I2C, SPI does not provide a dedicated hardware acknowledgment mechanism.

The master cannot automatically determine whether the slave has correctly interpreted a command.

To overcome this limitation, a custom software acknowledgment mechanism is implemented.

| Response | Hexadecimal Value | Meaning |
|---|---|---|
| ACK | `0xF5` | Command recognized and accepted |
| NACK | `0xA5` | Command not recognized or rejected |
| Dummy byte | `0xFF` | Used to generate clock pulses for reception |

### Communication Sequence

```text
STM32 Master                         Arduino Slave
     |                                     |
     |---------- Command Code ------------>|
     |                                     |
     |                            Decode Command
     |                                     |
     |---------- Dummy Byte -------------->|
     |<--------- ACK / NACK ---------------|
     |                                     |
 Verify Response                           |
     |                                     |
     |---------- Command Arguments ------->|
     |                                     |
     |                             Execute Command
     |                                     |
     |---------- Dummy Byte -------------->|
     |<--------- Response Data ------------|
     |                                     |
```

When the master receives a valid ACK, it proceeds with the command arguments and any additional data transfers.

When the response does not match the expected ACK, the current application skips the corresponding command operation.

This mechanism improves communication reliability by preventing the master from sending command arguments before the slave has recognized the command.

However, command acknowledgment alone does not guarantee complete payload integrity. Additional error-detection mechanisms such as checksums or CRC can be implemented in future versions.

---

## 10. Full-Duplex Communication and Dummy Data

One of the important concepts applied during this project is the simultaneous transmission and reception behavior of SPI.

Whenever the master transmits a byte through MOSI, another byte is simultaneously received through MISO.

```text
             MOSI
Master --------------------> Slave
        Transmitted Byte

             MISO
Master <-------------------- Slave
         Received Byte

        Same clock pulses
```

Even when the master is interested only in transmitting data, the receive buffer may contain an incoming byte.

Similarly, when the master wants to receive data from the slave, it must generate clock pulses by transmitting another byte.

### Dummy Write

A dummy byte of `0xFF` is transmitted whenever the master needs to receive an acknowledgment, sensor value, LED status, or device identification byte.

The purpose of the dummy byte is to generate the required SPI clock pulses rather than to communicate meaningful command information.

### Dummy Read

During command transmission, the simultaneously received byte may not contain useful information.

A dummy read is performed to remove unwanted data from the receive buffer and clear the RXNE condition.

If incoming data is not read before another received frame arrives, an overrun condition may occur.

### Important SPI Status Flags

| Flag | Description |
|---|---|
| TXE | Transmit buffer is empty and can accept new data |
| RXNE | Receive buffer contains unread data |
| BSY | SPI communication is currently in progress |
| OVR | Receive buffer overrun has occurred |
| MODF | SPI mode fault has occurred |

Understanding these flags is essential for reliable polling-based SPI communication.

In particular, TXE does not necessarily indicate that the final bit has been transmitted on the physical bus. The BSY flag is checked before disabling the SPI peripheral.

---

## 11. Application Execution Flow

The application executes five predefined commands sequentially through user-button interactions.

```text
                 START
                   |
                   v
       Initialize Semihosting
                   |
                   v
       Initialize GPIO and SPI2
                   |
                   v
          Configure Hardware NSS
                   |
                   v
           Wait for User Button
                   |
                   v
           Enable SPI Peripheral
                   |
                   v
            CMD_LED_CONTROL
                   |
                   v
           Wait for User Button
                   |
                   v
            CMD_SENSOR_READ
                   |
                   v
           Wait for User Button
                   |
                   v
              CMD_LED_READ
                   |
                   v
           Wait for User Button
                   |
                   v
                CMD_PRINT
                   |
                   v
           Wait for User Button
                   |
                   v
              CMD_ID_READ
                   |
                   v
           Wait Until BSY = 0
                   |
                   v
          Disable SPI Peripheral
                   |
                   v
             Repeat Sequence
```

Software delays are included to reduce button-bounce effects and provide the slave with sufficient processing time.

The current implementation uses polling and blocking delays. A dedicated button-release detection mechanism and non-blocking timing system can improve the application in future versions.

---

## 12. Implemented Application Features

### 12.1 Remote LED Control

The STM32 sends the LED control command to the Arduino.

| Parameter | Value |
|---|---|
| Command code | `0x50` |
| LED pin | D9 |
| LED ON | `0x01` |
| LED OFF | `0x00` |

After receiving a valid command and its arguments, the Arduino controls the external LED connected to digital pin D9.

```text
Command        ACK       Pin Number     LED State

  0x50         0xF5         0x09          0x01
```

This operation demonstrates remote GPIO control through an SPI communication interface.

The illuminated external LED provides physical confirmation of successful command execution.

### 12.2 Analog Sensor Data Acquisition

The sensor-read command allows the STM32 to request analog input data from the Arduino.

| Parameter | Value |
|---|---|
| Command code | `0x51` |
| Analog channel | A0 |
| Applied test voltage | Approximately 3.3 V |
| Response format | 8-bit data |

For initial testing, Arduino analog pin A0 is connected to a known 3.3 V reference signal instead of an external sensor.

This provides a controlled analog input for validating the complete data acquisition and communication process.

```text
3.3V Test Input
       |
       v
 Arduino A0
       |
       v
  ADC Conversion
       |
       v
  Sensor Data Byte
       |
       v
 SPI Slave Response
       |
       v
 STM32 Master
       |
       v
 Semihosting Console
```

The Arduino Uno contains a 10-bit ADC, which normally produces values between 0 and 1023.

For a nominal 5 V ADC reference:

```text
10-bit ADC value = (Vin / Vref) x 1023

                 = (3.3 / 5.0) x 1023

                 = Approximately 675
```

If this result is scaled to an 8-bit range:

```text
8-bit value = (3.3 / 5.0) x 255

            = Approximately 168
```

During hardware testing, values around 165–167 were observed, with a value of 167 recorded in the STM32CubeIDE console.

These readings are consistent with an approximately 8-bit representation of the applied voltage. The precise scaling method depends on the Arduino firmware implementation.

This experiment validates analog data acquisition, peripheral processing, SPI response generation, and master-side data reception.

### 12.3 LED Status Readback

The LED-read command allows the STM32 to retrieve the current digital state of the Arduino LED pin.

| Parameter | Value |
|---|---|
| Command code | `0x52` |
| Pin number | D9 |
| Expected ON response | `0x01` |
| Expected OFF response | `0x00` |

After turning ON the LED using the LED-control command, the master requests its status.

The received value of `1` confirms that the Arduino reports the LED pin in the HIGH state.

This feature demonstrates bidirectional communication and software-level verification of a previously executed operation.

### 12.4 String Transmission

The print command allows the STM32 to transfer a variable-length text message to the Arduino.

| Parameter | Value |
|---|---|
| Command code | `0x53` |
| Message length | 20 bytes |
| Message | Hello arduino im stm |

The master first transmits the message length, followed by the actual message bytes.

```text
+---------+--------+-----------------------+
|  0x53   |  0x14  | Hello arduino im stm  |
+---------+--------+-----------------------+
 Command    Length         Payload
```

The ACK exchange takes place between command transmission and the transmission of the length and payload.

The Arduino receives the specified number of bytes and displays the message through its Serial Monitor.

This operation demonstrates:

- Variable-length data transmission.
- Message framing.
- String handling in Embedded C.
- Receive-buffer management.
- Multi-byte SPI communication.

### 12.5 Slave Device Identification

The device-identification command allows the STM32 to request identification information from the Arduino.

| Parameter | Value |
|---|---|
| Command code | `0x54` |
| Response length | 10 characters |
| Device identification | ARDUINOUNO |

The master generates the required clock pulses using dummy transmissions and receives the identification string byte by byte.

The received string is terminated locally before being displayed in the STM32CubeIDE console.

This feature demonstrates multi-byte reception and basic peripheral identification through a custom communication protocol.

---

## 13. Semihosting for Firmware Debugging

Semihosting is used to display application execution information, received data, and command results directly in the STM32CubeIDE console.

Semihosting allows an embedded application to request certain input/output services from a connected host computer through the debugger.

It eliminates the need to configure a dedicated UART peripheral for basic debugging output.

### Semihosting Working Principle

```text
Embedded Application
        |
        v
     printf()
        |
        v
 C Library / Semihosting Runtime
        |
        v
 Cortex-M Debug Trap (BKPT)
        |
        v
      ST-LINK
        |
        v
      OpenOCD
        |
        v
 STM32CubeIDE Console
```

When a semihosting output operation is requested, the processor executes a special debug trap. The debugger handles the request, accesses the relevant target-memory information, and transfers the output to the host computer.

On Cortex-M processors, the semihosting mechanism commonly uses the `BKPT 0xAB` instruction.

### Information Monitored Through Semihosting

- Application initialization status.
- SPI peripheral initialization.
- Successful command execution.
- Received analog sensor values.
- Received LED status.
- Slave identification information.
- Communication termination status.

### Semihosting Limitations

Semihosting is primarily suitable for development and debugging rather than timing-critical production firmware.

Its limitations include:

- Dependency on an attached debugger.
- Additional execution latency.
- Temporary processor halting during debugger-mediated operations.
- Possible faults or unexpected behavior when the debugger is disconnected.
- Unsuitability for timing-sensitive interrupt handlers.

For future FreeRTOS integration, UART logging, SWV/ITM tracing, or SEGGER RTT can be considered as alternative debugging mechanisms.

---

# 14. Hardware Testing, Debugging and Problem Resolution

Debugging was one of the most significant parts of this project.

Although the SPI peripheral drivers were developed and the application was successfully compiled, several communication problems appeared during actual hardware testing.

These problems required analysis at multiple levels:

- Peripheral register configuration.
- Clock generation and frequency selection.
- Physical signal transmission.
- Master-slave synchronization.
- Command decoding.
- ACK/NACK verification.
- Debugger configuration.
- Application-level response handling.

The following sections document the major problems encountered and their resolutions.

---

## 14.1 Problem 1 — Arduino Unable to Respond at 8 MHz SPI Clock

### Problem Description

During initial testing, the STM32 SPI peripheral was configured using a baud-rate prescaler of DIV2.

With an SPI2 peripheral input clock of 16 MHz, the generated SPI clock frequency was:

```text
SPI Clock = APB1 Peripheral Clock / SPI Prescaler

          = 16 MHz / 2

          = 8 MHz
```

At this frequency, the Arduino was unable to respond reliably to the commands transmitted by the STM32.

The master was generating clock and data signals, but the expected slave response was not received correctly.

### Root Cause Analysis

The presence of SPI clock and MOSI signals does not necessarily indicate successful communication.

The slave must be capable of:

- Sampling the incoming data correctly.
- Completing reception of the command byte.
- Decoding the received command.
- Preparing the acknowledgment.
- Loading response data into its SPI data register.
- Responding within the available communication timing.

The Arduino Uno uses a 16 MHz ATmega328P microcontroller. Its guaranteed SPI slave-mode clock capability is lower than its maximum SPI master-mode clock capability.

The ATmega328P SPI slave clock is generally limited to approximately one-quarter of its CPU clock frequency for guaranteed operation.

```text
Arduino CPU Clock = 16 MHz

SPI Slave Clock Limit = 16 MHz / 4

                      = 4 MHz
```

Therefore, the initial 8 MHz SPI clock exceeded the guaranteed slave-mode operating frequency.

Additional factors such as level-shifter switching characteristics, wiring, and polling-based slave firmware can further reduce practical communication reliability.

### Resolution

The SPI2 baud-rate prescaler was changed from DIV2 to DIV32.

```text
Before:

16 MHz / 2 = 8 MHz

After:

16 MHz / 32 = 500 kHz
```

### Clock Configuration Comparison

| Parameter | Initial Configuration | Final Configuration |
|---|---|---|
| SPI2 input clock | 16 MHz | 16 MHz |
| SPI baud-rate prescaler | DIV2 | DIV32 |
| SPI clock frequency | 8 MHz | 500 kHz |
| Clock period | 125 ns | 2 us |
| Time per 8-bit frame | 1 us | 16 us |
| Communication result | Unreliable response | Successful response |

```text
8 MHz SPI Clock

     |‾|_|‾|_|‾|_|‾|_|‾|_|‾|_|‾|_|‾|


500 kHz SPI Clock

     |‾‾‾‾‾‾‾|_______|‾‾‾‾‾‾‾|_______

     <------ 2 us ------->
```

*Illustrative clock comparison; waveforms are not drawn to the same time scale.*

After reducing the SPI frequency to 500 kHz, the Arduino began responding to the STM32 commands.

### Engineering Learning

Selecting the maximum available peripheral clock frequency does not necessarily provide the best system performance.

The communication frequency must be selected according to the capabilities of both devices, the physical interface, and the firmware processing requirements.

---

## 14.2 Problem 2 — Incorrect ACK/NACK Command Decoding

### Problem Description

After reducing the SPI clock frequency, communication signals and slave responses became visible.

However, the Arduino was still not executing the requested commands correctly.

This indicated that reducing the clock frequency had resolved one communication problem, but an additional application-level problem remained.

### Debugging Approach

The following parameters were investigated:

- Command codes transmitted by the STM32.
- Command decoding logic implemented on the Arduino.
- ACK and NACK values defined on both devices.
- Actual response bytes received through MISO.
- Master-side response verification.
- Command argument transmission sequence.

The SPI protocol decoder in Saleae Logic 2 was used to compare the transmitted and received hexadecimal values.

### Root Cause

An inconsistency was identified in the Arduino sketch's ACK/NACK handling and command-decoding implementation.

The master expected the following response values:

```text
ACK  = 0xF5
NACK = 0xA5
```

When the acknowledgment handling on the slave did not match the master-side protocol, the master could not correctly verify the response.

As a result, the application did not proceed with the required command arguments and operations.

```text
Master Sends Command
         |
         v
Slave Generates Incorrect Response
         |
         v
Master ACK Verification Fails
         |
         v
Command Arguments Are Not Transmitted
         |
         v
Requested Operation Is Not Executed
```

### Resolution

The Arduino command-decoding and acknowledgment handling were corrected to match the STM32 application protocol.

After correction:

- The slave recognized the transmitted command.
- The expected acknowledgment was returned.
- The master successfully verified the response.
- Command arguments were transmitted.
- The Arduino executed the requested operation.
- Read commands returned the expected response data.

### Engineering Learning

Successful electrical communication does not guarantee successful application-level communication.

Both devices must follow the same protocol definitions, including command codes, acknowledgment values, argument formats, response lengths, and communication sequence.

---

## 14.3 Problem 3 — Master and Slave Processing Synchronization

SPI is a synchronous communication protocol, but the application processing performed by the two microcontrollers is not necessarily synchronized.

After receiving a command, the Arduino requires time to decode it and prepare the corresponding response.

If the STM32 immediately generates the next set of clock pulses, the slave may not have loaded the required acknowledgment or response data into its transmit register.

```text
Master:  [Command] [Dummy Byte]

Slave:             [Processing Command]
                                      |
                                      v
                               Response Ready
```

In this situation, the response may not be ready when the master attempts to receive it.

### Resolution

Software delays were introduced at appropriate points in the communication sequence:

- After command transmission.
- Before acknowledgment reception.
- Before requesting analog conversion results.
- Before requesting LED status.

```text
Master: [Command] ---- Delay ---- [Dummy Byte]
                                      |
Slave:       [Decode] [Load ACK]      |
                                      v
                              Valid ACK Response
```

This provides sufficient processing time for the polling-based Arduino application.

### Engineering Learning

Clock synchronization and application-level synchronization are different concepts.

SPI clock pulses synchronize the transfer of individual bits, but additional coordination may be necessary when the slave must process a command before preparing its response.

Fixed delays are useful during initial development, but a ready signal, status polling, or event-driven communication mechanism would provide a more scalable solution.

---

## 14.4 Problem 4 — Receive Buffer Management and Overrun Prevention

During full-duplex communication, every transmitted SPI frame also generates a received frame.

If the master continuously transmits data without reading the receive buffer, unread data may accumulate and cause an overrun condition.

```text
First Transmission
        |
        v
Receive Buffer Contains Data
        |
        v
Data Is Not Read
        |
        v
Another Frame Is Received
        |
        v
Receive Overrun (OVR)
```

### Preventive Measures

Dummy reads are performed after command transmissions and other operations where the incoming data is not required.

During string transmission, each transmitted byte is followed by a receive-buffer read.

This prevents unwanted received data from interfering with subsequent acknowledgment and response reception.

For the STM32F446RE SPI peripheral, an existing OVR condition is cleared using the prescribed sequence of reading the data register followed by the status register.

### Engineering Learning

Transmission and reception must be managed together in full-duplex SPI communication.

Even a transmit-oriented application must account for the receive-buffer behavior of the peripheral.

---

## 14.5 Problem 5 — Semihosting Output Not Available in STM32CubeIDE

### Problem Description

Semihosting was selected to monitor application execution and received data without implementing a separate UART debugging interface.

However, the expected console output was not available with the initial ST-LINK GDB Server configuration used during development.

This made it difficult to determine whether commands were successfully executed and whether the expected response data was received.

### Debugging Approach

The following elements were investigated:

- Semihosting runtime initialization.
- Debugger configuration.
- Debug server support.
- Standard output redirection.
- Debugger-mediated host I/O.

### Resolution

The debug configuration was changed to use OpenOCD instead of the initially selected ST-LINK GDB Server backend.

Semihosting support was enabled in the OpenOCD debugging environment.

```text
Initial Configuration

Application -> ST-LINK GDB Server
                       |
                       X
              Expected Output Unavailable


Working Configuration

Application -> ST-LINK -> OpenOCD
                              |
                              v
                     STM32CubeIDE Console
```

After configuring the OpenOCD environment, the application execution messages and received SPI data became available in the console.

OpenOCD itself provides a GDB server interface. The issue was related to the original debugger backend and configuration used in this project, rather than an inherent incompatibility between GDB and semihosting.

### Engineering Learning

Firmware debugging depends not only on the application implementation but also on the configuration and capabilities of the development toolchain.

A correctly functioning application may appear to fail when its debugging output mechanism is incorrectly configured.

---

# 15. SPI Protocol Analysis Using Logic Analyzer

An 8-channel logic analyzer with Saleae Logic 2 software was used extensively during hardware testing and debugging.

Unlike software console messages, a logic analyzer provides direct visibility into the digital signals exchanged between the microcontrollers.

This allows communication to be investigated independently of application-level assumptions.

## 15.1 Logic Analyzer Channel Configuration

| Logic Analyzer Channel | SPI Signal |
|---|---|
| Channel 1 | SCK |
| Channel 5 | MOSI |
| Channel 3 | MISO |
| Channel 7 | NSS / Enable |
| GND | Common ground |

## 15.2 SPI Protocol Decoder Configuration

| Parameter | Configuration |
|---|---|
| Protocol | SPI |
| Clock channel | Channel 1 |
| MOSI channel | Channel 5 |
| MISO channel | Channel 3 |
| Enable channel | Channel 7 |
| Clock polarity | Idle LOW |
| Clock phase | First-edge sampling |
| Bit order | MSB First |
| Bits per transfer | 8 |
| Enable polarity | Active LOW |
| Display format | Hexadecimal |

A clock-edge trigger was used to capture active SPI communication.

An NSS falling-edge trigger can also be used when capturing the beginning of a complete slave-selection sequence.

## 15.3 SPI Clock Frequency Measurement

The captured waveform was analyzed to measure the actual SPI clock frequency.

The logic analyzer displayed approximately:

| Measured Parameter | Value |
|---|---|
| Clock HIGH duration | 1 us |
| Clock LOW duration | 1 us |
| Total clock period | 2 us |
| Clock frequency | 500 kHz |
| Duty cycle | 50% |

```text
              1 us
          <-------->

          +--------+          +--------+
          |        |          |        |
SCK ------+        +----------+        +------

          <------------------->
                   2 us
```

The clock frequency is calculated as:

```text
Frequency = 1 / Time Period

          = 1 / (2 x 10^-6)

          = 500,000 Hz

          = 500 kHz
```

The measured clock frequency matches the expected frequency obtained using the DIV32 SPI baud-rate prescaler.

This provides hardware-level validation of the SPI clock configuration.

## 15.4 Sampling Rate Considerations

The sampling rate of a logic analyzer determines how frequently the digital input signals are recorded.

One of the recorded captures used a sampling rate of 1 MS/s.

```text
Sampling Rate = 1 MS/s

SPI Frequency = 500 kHz

Samples per Clock Period = 2
```

Although protocol decoding was obtained in the recorded experiment, two samples per clock period provide limited timing resolution.

For more reliable future measurements, a higher sampling rate should be selected.

| SPI Frequency | Suggested Sampling Rate |
|---|---|
| 500 kHz | 5–10 MS/s |
| 1 MHz | 10 MS/s |
| 2 MHz | 20 MS/s |

A higher sampling rate improves the visibility of clock edges, data transitions, pulse widths, and timing relationships.

The available sampling rate depends on the logic analyzer hardware and the number of enabled channels.

---

## 15.5 Practical SPI Protocol Decoding — LED Status Read

One of the captured transactions demonstrates the complete LED-status read operation.

The following hexadecimal data was decoded from the MOSI and MISO signals.

| Transfer | MOSI | MISO | Interpretation |
|---|---|---|---|
| 1 | `0x52` | `0xFF` | Master sends LED-read command |
| 2 | `0xFF` | `0xF5` | Slave returns valid ACK |
| 3 | `0x09` | `0xFF` | Master requests Arduino pin D9 |
| 4 | `0xFF` | `0x01` | Slave returns LED ON status |

### Decoded Communication Sequence

```text
Transfer       1         2         3         4

MOSI        [0x52]    [0xFF]    [0x09]    [0xFF]

MISO        [0xFF]    [0xF5]    [0xFF]    [0x01]

              |          |         |         |
              v          v         v         v
           Command      ACK       Pin      LED ON
```

### Binary Representation of ACK

```text
Hexadecimal : 0xF5

Binary      : 1111 0101

Bit Number  : 7 6 5 4 3 2 1 0

Bit Value   : 1 1 1 1 0 1 0 1
```

The logic analyzer capture confirms that the Arduino returns the expected acknowledgment value of `0xF5`.

The subsequent response of `0x01` confirms that the requested LED pin is reported as HIGH.

This transaction validates the complete command-response mechanism, including:

- Command transmission.
- Slave command recognition.
- Acknowledgment generation.
- Master response verification.
- Command argument transmission.
- Slave data preparation.
- Master reception of the requested data.

---

## 15.6 Importance of Logic Analyzer in Embedded System Debugging

The logic analyzer made it possible to investigate communication problems that could not be fully understood using software debugging alone.

| Debugging Observation | Information Obtained |
|---|---|
| SCK waveform | Clock frequency and clock activity |
| MOSI waveform | Actual command and argument transmission |
| MISO waveform | Actual slave response |
| NSS waveform | Slave-selection behavior |
| Protocol decoder | Hexadecimal representation of transferred bytes |
| Clock-edge measurements | Clock polarity and timing |
| Inter-frame delays | Communication and processing intervals |

The analyzer helped distinguish between several possible failure conditions:

```text
No Clock Signal
       |
       +--> Investigate peripheral configuration

Clock Present but No Meaningful MOSI Data
       |
       +--> Investigate transmission and GPIO configuration

MOSI Correct but MISO Incorrect
       |
       +--> Investigate slave configuration and response timing

MOSI and MISO Correct but Application Fails
       |
       +--> Investigate command handling and response verification
```

This systematic debugging approach reduces unnecessary changes to working firmware and helps isolate the actual source of a communication failure.

A major outcome of this project was developing the ability to correlate firmware behavior with actual hardware-level signal activity.

---

# 16. Experimental Results and Validation

After resolving the clock-frequency, acknowledgment-handling, synchronization, and debugger-configuration issues, the communication system successfully executed all five predefined commands.

## 16.1 STM32CubeIDE Console Output

The following output was observed through semihosting:

```text
COMMAND_LED_CTRL Executed
COMMAND_SENSOR_READ 167
COMMAND_READ_LED 1
COMMAND_PRINT Executed
COMMAND_ID_READ ARDUINOUNO
SPI Communication Closed
```

This output confirms successful command progression, reception of analog data, LED status readback, device identification, and communication termination.

## 16.2 Arduino Serial Monitor Output

The Arduino Serial Monitor displayed command reception and execution information, including:

```text
RCVD:COMMAND_LED_CTRL

RCVD:COMMAND_SENSOR_READ

RCVD:COMMAND_LED_READ

Hello arduino im stm

RCVD:COMMAND_PRINT
```

This provides slave-side confirmation of command reception and message handling.

## 16.3 Functional Test Results

| Test | Expected Result | Observed Result | Status |
|---|---|---|---|
| SPI clock generation | 500 kHz | 500 kHz | PASS |
| Command transmission | Valid command byte | Correctly decoded | PASS |
| Slave acknowledgment | `0xF5` | `0xF5` captured | PASS |
| LED control | External LED ON | LED illuminated | PASS |
| Analog input acquisition | Sensor data returned | Approximately 165–167 | PASS |
| LED status readback | `0x01` | `0x01` | PASS |
| String transmission | Message received | Displayed on Arduino | PASS |
| Device identification | ARDUINOUNO | ARDUINOUNO | PASS |
| Communication termination | SPI disabled after transfer | Completion reported | PASS |

The results represent functional bench testing of the implemented application rather than exhaustive reliability or timing qualification.

---

## 17. Hardware Setup and Debugging Evidence

The following experimental resources are included or planned for inclusion in the project directory.

### Hardware Implementation

- STM32 Nucleo-F446RE and Arduino Uno interfacing.
- Four-channel logic level shifter connections.
- External LED circuit.
- Logic analyzer connections.
- Complete working hardware setup.

### Logic Analyzer Captures

- SPI clock, MOSI, MISO, and NSS signals.
- ACK and command-response decoding.
- SPI clock frequency measurement.
- LED status read transaction.
- Hexadecimal data interpretation.

### Software Debugging Results

- STM32CubeIDE semihosting console output.
- Arduino Serial Monitor output.
- Successful command execution results.
- Received sensor data and device identification.

---

## 18. Major Debugging Issues — Summary

| Problem | Identified Cause | Implemented Solution |
|---|---|---|
| Arduino not responding | Excessive initial SPI clock frequency | Reduced SPI clock from 8 MHz to 500 kHz |
| Commands not executing | Inconsistent ACK/NACK handling | Corrected Arduino command-decoding logic |
| Response timing concerns | Slave requires command-processing time | Added appropriate processing delays |
| Receive-buffer overrun risk | Unread incoming SPI frames | Implemented dummy reads |
| Semihosting output unavailable | Initial debug backend configuration | Configured OpenOCD with semihosting |
| Difficulty verifying transferred data | Limited visibility through software debugging | Used logic analyzer and SPI protocol decoder |

---

## 19. Key Technical Learnings

### Embedded Firmware Development

- Register-level peripheral driver integration.
- Separation of driver and application layers.
- Memory-mapped peripheral register configuration.
- GPIO alternate-function configuration.
- Peripheral clock management.
- Polling-based data transmission and reception.
- Peripheral status-flag monitoring.

### Communication Protocol Development

- SPI master-slave architecture.
- Full-duplex communication behavior.
- Application-level command framing.
- Software ACK/NACK implementation.
- Dummy transmission and reception.
- Variable-length payload transmission.
- Master-slave processing synchronization.
- Receive-buffer and overrun management.

### Hardware Interfacing

- Communication between different microcontroller architectures.
- Voltage-level compatibility.
- Logic level shifting.
- Common ground requirements.
- Peripheral operating-frequency limitations.
- External GPIO and analog input interfacing.

### Debugging and Testing

- Register-level debugging.
- Hardware and software fault isolation.
- Digital waveform interpretation.
- SPI protocol decoding.
- Clock frequency and duty-cycle measurement.
- Debugger and toolchain configuration.
- Correlation of master, slave, and physical-bus behavior.
- Functional validation using multiple debugging interfaces.

---

## 20. Current Implementation Limitations

The current application is designed primarily to validate bare-metal peripheral drivers and communication fundamentals.

The following limitations have been identified:

- Blocking SPI transmission and reception.
- Polling-based user-button detection.
- Software busy-wait delays.
- Fixed command execution sequence.
- Limited communication timeout and recovery mechanisms.
- No dedicated payload checksum or CRC.
- Debugger-dependent semihosting output.
- Limited handling of unexpected slave disconnection.
- No dedicated task scheduling or multitasking mechanism.

These limitations provide opportunities for further development and system optimization.

---

## 21. Future Development — FreeRTOS Integration

The current bare-metal application will serve as a foundation for a future FreeRTOS-based implementation.

The objective is to transition from sequential, blocking execution toward an event-driven, multitasking embedded application.

### Proposed RTOS Architecture

```text
+------------------------------------------+
|          FreeRTOS Application            |
+------------------------------------------+
       |           |           |       |
       v           v           v       v
  Button Task  SPI Task   Sensor Task  Log Task
       |           |           |       |
       +-----------+-----------+-------+
                   |
        Queues / Task Notifications
          Mutexes / Synchronization
                   |
                   v
          Custom Peripheral Drivers
                   |
                   v
             STM32F446RE
                   |
                   v
              Arduino Uno
```

### Planned Improvements

- Integrate the FreeRTOS kernel with the existing bare-metal drivers.
- Implement dedicated tasks for button handling, communication, sensor acquisition, and logging.
- Use queues for command requests and response data.
- Implement interrupt-driven SPI communication.
- Explore DMA-based SPI transmission and reception.
- Use task notifications or semaphores for transfer-completion events.
- Implement mutex-based SPI resource protection where required.
- Replace busy-wait delays with RTOS-based timing mechanisms.
- Implement communication timeouts and error-recovery mechanisms.
- Introduce non-blocking debugging and logging.
- Analyze task scheduling, interrupt latency, and communication performance.

The existing bare-metal drivers will remain the hardware abstraction foundation for the RTOS-based application.

---

## 22. Project Status

| Development Stage | Status |
|---|---|
| Bare-metal GPIO driver integration | Completed |
| Bare-metal SPI driver integration | Completed |
| Hardware interfacing | Completed |
| Command protocol implementation | Completed |
| Master-slave communication | Completed |
| Hardware debugging | Completed for current functional tests |
| Logic analyzer protocol decoding | Completed |
| Functional validation | Completed |
| Source code documentation | In progress |
| FreeRTOS integration | Planned |
| Interrupt and DMA optimization | Planned |

---

## 23. References

- STM32F446xx Reference Manual — RM0390
- STM32F446RE Datasheet
- STM32 Nucleo-64 Board Documentation
- ATmega328P Datasheet
- ARM Cortex-M4 Technical Documentation
- ARM Semihosting Documentation
- OpenOCD Documentation
- Saleae Logic 2 Documentation
- FreeRTOS Kernel Documentation

---

## 24. Conclusion

This project demonstrates the practical application of bare-metal embedded firmware development through a functional SPI command-based communication system between an STM32F446RE and an Arduino Uno.

The project extends beyond peripheral initialization and data transmission by incorporating hardware interfacing, custom communication protocol development, acknowledgment handling, analog data acquisition, remote peripheral control, and systematic debugging.

Significant emphasis was placed on identifying and resolving real hardware and firmware communication problems, including incompatible SPI clock frequency, acknowledgment-handling inconsistencies, slave response timing, receive-buffer management, and debugger configuration.

The use of an 8-channel logic analyzer with Saleae Logic 2 enabled direct observation, measurement, and decoding of SPI communication signals, providing hardware-level verification of the implemented firmware.

The successful execution of all five commands demonstrates the functional integration of custom peripheral drivers into a practical embedded application.

This project establishes a strong foundation for further development in interrupt-driven communication, DMA-based peripheral operations, real-time operating systems, and scalable embedded firmware architecture.

---

**Development Approach:** Bare-Metal Embedded C

**Target Microcontroller:** STM32F446RE — ARM Cortex-M4

**Communication Protocol:** SPI

**Project Focus:** Peripheral Driver Integration, Hardware Interfacing, Protocol Development, Debugging and Validation

**Future Extension:** FreeRTOS-Based Embedded Application
