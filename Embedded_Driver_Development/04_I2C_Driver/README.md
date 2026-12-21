# I2C Driver Development – Fundamentals

## Overview

This documentation covers the fundamental concepts of the I2C communication protocol and the architectural requirements for developing a register-level I2C peripheral driver for the STM32F446RE microcontroller.

The primary focus is on understanding the protocol, electrical characteristics, signal timing, communication sequences, peripheral configuration, and driver design requirements before implementing the driver APIs.

**Development Environment:**

- Microcontroller: STM32F446RE
- Development Board: STM32 Nucleo-F446RE
- IDE: STM32CubeIDE
- Programming Language: Embedded C
- Development Approach: Bare-metal, register-level programming
- Protocol Analysis Tool: Logic Analyzer with Saleae Logic 2

---

## 1. Introduction to I2C

### 1.1 What is I2C?

**I2C (Inter-Integrated Circuit)** is a synchronous, serial, address-based communication protocol developed by Philips Semiconductor, now NXP Semiconductors.

It was primarily designed for communication between integrated circuits using a minimum number of communication lines.

Unlike SPI, I2C does not require a separate chip-select pin for every peripheral device. Instead, devices are selected using their addresses.

### 1.2 Applications of I2C

I2C is commonly used for interfacing microcontrollers with:

- Temperature and humidity sensors.
- EEPROM memory devices.
- Real-Time Clock (RTC) modules.
- Accelerometers and gyroscopes.
- OLED and LCD display controllers.
- ADC and DAC modules.
- GPIO expanders.
- Power-management integrated circuits.

### 1.3 Main Characteristics

| Characteristic | Description |
|---|---|
| Communication Type | Synchronous serial communication |
| Communication Lines | Two: SDA and SCL |
| Data Direction | Bidirectional, half-duplex |
| Bus Architecture | Multi-master and multi-slave |
| Device Selection | Address-based |
| Addressing | 7-bit and 10-bit |
| Output Configuration | Open-drain in conventional I2C modes |
| Data Transmission | MSB first |
| Acknowledgement | ACK and NACK |
| Clock Stretching | Supported |
| Arbitration | Supported |
| Clock Synchronization | Supported |
| Idle State | Both SDA and SCL HIGH on a free bus |

### 1.4 Basic I2C Bus Architecture

```text
 VDD
  |
 [R1]  SDA pull-up resistor
  |
  +-------------+----------------+----------------+---- SDA
                |                |                |
               SDA              SDA              SDA
          +-----------+    +-----------+    +-----------+
          |           |    |           |    |           |
          | STM32 MCU |    |  Slave 1  |    |  Slave 2  |
          |  Master   |    |   0x48    |    |   0x68    |
          |           |    |           |    |           |
          +-----------+    +-----------+    +-----------+
               SCL              SCL              SCL
                |                |                |
  +-------------+----------------+----------------+---- SCL
  |
 [R2]  SCL pull-up resistor
  |
 VDD
```

Both VDD connections represent the same compatible bus supply voltage. All devices must also share a common ground reference.

**Working:**

- All devices share the same SDA and SCL lines.
- R1 and R2 independently pull SDA and SCL HIGH.
- The master initiates communication.
- Each slave responds to its configured address.
- Only the addressed slave normally participates in the data transfer.
- Additional devices can be connected without adding separate communication lines.

The number of devices that can be connected depends on address availability, bus capacitance, and electrical limitations.

### 1.5 Master, Slave, Transmitter and Receiver

Master and slave describe control of the communication, whereas transmitter and receiver describe the direction of data transfer.

| Term | Responsibility |
|---|---|
| Master | Initiates communication and normally generates the clock |
| Slave | Responds when its address is received |
| Transmitter | Sends data through SDA |
| Receiver | Receives data through SDA |

A master is not necessarily always a transmitter.

```text
Master Write Operation:

Master (Transmitter) -------- DATA -------> Slave (Receiver)


Master Read Operation:

Master (Receiver)   <-------- DATA -------- Slave (Transmitter)
```

In both operations, the master remains responsible for initiating the transaction and generating the clock.

**Terminology:** Recent I2C specifications use the terms Controller and Target instead of Master and Slave.

---

## 2. I2C vs SPI

Although both protocols provide synchronous serial communication, their electrical characteristics and communication mechanisms are significantly different.

| Parameter | I2C | SPI |
|---|---|---|
| Protocol Specification | Dedicated specification: NXP UM10204 | Common interface conventions and device-specific specifications |
| Communication Lines | SDA and SCL | MOSI, MISO, SCLK and CS |
| Number of Signal Wires | 2 | Typically 4 for one slave |
| Communication Direction | Half-duplex | Full-duplex supported |
| Device Selection | Address-based | Chip-select based |
| Multi-Master Support | Supported | No standard mechanism |
| Multi-Slave Support | Supported | Supported |
| Acknowledgement | Built-in ACK/NACK | No built-in acknowledgement |
| GPIO Output Type | Open-drain | Generally push-pull |
| Pull-up Resistors | Required for conventional I2C | Generally not required |
| Clock Generation | Master | Master |
| Slave Clock Control | Clock stretching | Normally not supported |
| Communication Initiation | START condition | CS assertion |
| Communication Termination | STOP condition | CS deassertion |
| Arbitration | Supported | No standard mechanism |
| Clock Synchronization | Supported | No standard mechanism |
| Data Frame | 8 bits followed by ACK/NACK | Device-dependent |
| Communication Speed | Defined speed modes | Hardware and device-dependent |
| Protocol Complexity | Relatively higher | Relatively lower |
| Data Overhead | Address and acknowledgement bits | Generally lower |

### 2.1 Why is I2C Half-Duplex?

I2C uses a single data line, SDA, for both transmission and reception.

Therefore, the master and slave cannot independently transmit different data simultaneously.

```text
I2C:

             Single data line
Master  <---------------------->  Slave
                   SDA


SPI:

Master  ----------------------->  Slave
                  MOSI

Master  <-----------------------  Slave
                  MISO
```

SPI supports simultaneous transmission and reception because it uses separate data lines.

### 2.2 Advantages and Limitations of I2C

| Advantages | Limitations |
|---|---|
| Requires only two signal lines | Generally slower than SPI |
| Supports multiple addressed devices | Address conflicts are possible |
| Built-in acknowledgement | Additional protocol overhead |
| Supports multiple masters | More complex communication sequence |
| Supports clock stretching | Sensitive to bus capacitance |
| Reduces GPIO requirements | Requires suitable pull-up resistors |

---

## 3. I2C Signal Lines

### 3.1 SDA – Serial Data Line

SDA is a bidirectional communication line responsible for transferring:

- Slave addresses.
- Read/write direction bits.
- Data bytes.
- ACK and NACK bits.
- START and STOP indications through special transitions.

Data is transferred with the most significant bit first.

For example, transmitting `0xA5`:

```text
Hexadecimal : 0xA5
Binary      : 10100101

Transmission order:

 MSB                              LSB
  D7  D6  D5  D4  D3  D2  D1  D0
   1   0   1   0   0   1   0   1
   ------------------------------>
```

### 3.2 SCL – Serial Clock Line

SCL synchronizes data transmission between the master and slave.

The master normally generates the clock signal, but a slave can influence its timing through clock stretching.

```text
SCL       ___/‾‾‾\___/‾‾‾\___/‾‾‾\___
              1       2       3

              <-------> 
               Period
```

The relationship between clock frequency and clock period is:

```text
T = 1 / fSCL
```

For Standard Mode:

```text
fSCL = 100 kHz

T = 1 / 100000

T = 10 us
```

For Fast Mode:

```text
fSCL = 400 kHz

T = 1 / 400000

T = 2.5 us
```

The HIGH and LOW periods do not necessarily have equal durations.

### 3.3 Bus Idle Condition

When the bus is free and no communication is taking place, both lines remain HIGH.

```text
          Bus Idle State

SCL       ‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾

SDA       ‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾

Time      -------------------->
```

A bus is considered free after a valid STOP condition and the required bus-free interval. Both lines being HIGH momentarily during a transaction does not necessarily indicate a free bus.

---

## 4. Open-Drain Configuration and Pull-Up Resistors

### 4.1 What is an Open-Drain Output?

An open-drain output uses a transistor that can actively pull the signal LOW but cannot actively drive it HIGH.

```text
                 VDD
                  |
               [Rpullup]
                  |
                  +---------- Bus line
                  |
                  D
Control -------- G    NMOS
                  S
                  |
                 GND
```

There are two possible operating conditions.

**Condition 1: Transistor ON**

```text
        VDD
         |
        [R]
         |
         +-------- Logic LOW
         |
    Transistor ON
         |
        GND
```

The transistor provides a path to ground, pulling the line LOW.

**Condition 2: Transistor OFF**

```text
        VDD
         |
        [R]
         |
         +-------- Logic HIGH
         |
    Transistor OFF
         X
        GND
```

The transistor releases the line, allowing the pull-up resistor to bring it HIGH.

### 4.2 Wired-AND Operation

Multiple open-drain outputs can be connected to the same communication line.

```text
                   VDD
                    |
                   [R]
                    |
Bus line -----------+-----------+
                    |           |
                 Device A    Device B
                 Open-drain  Open-drain
                    |           |
                   GND         GND
```

The resulting bus state depends on all connected devices.

| Device A | Device B | Bus State |
|---|---|---|
| Releases line | Releases line | HIGH |
| Releases line | Pulls LOW | LOW |
| Pulls LOW | Releases line | LOW |
| Pulls LOW | Pulls LOW | LOW |

The line becomes HIGH only when every connected device releases it.

This is known as **wired-AND operation**.

It is the electrical foundation of:

- Clock stretching.
- Multi-master arbitration.
- Clock synchronization.
- ACK/NACK generation.

### 4.3 Why Not Push-Pull?

A push-pull output can actively drive both HIGH and LOW.

If two push-pull devices connected to the same bus drive opposite logic levels, electrical contention can occur.

Open-drain configuration avoids this conflict because devices only pull the line LOW or release it.

### 4.4 Effect of Pull-Up Resistance

The pull-up resistor and bus capacitance determine how quickly the line rises after being released.

```text
Voltage
  ^
  |
VDD|        .--------------------  Smaller resistance
   |      .´          ...........  Larger resistance
   |    .´        ...´
   |   /       ..´
   |  /     ..´
   | /   ..´
 0 +-----------------------------> Time
       Line released
```

The rising transition is generally slower than the falling transition because the pull-up resistor charges the bus capacitance.

For a simple RC bus, the rise time between 30% and 70% of the supply voltage is approximately:

```text
tr = 0.8473 x Rp x Cb
```

Where:

- `tr` = Rise time.
- `Rp` = Pull-up resistance.
- `Cb` = Total bus capacitance.

**Example:**

```text
Rp = 4.7 kΩ
Cb = 100 pF

tr = 0.8473 x 4700 x 100 x 10^-12

tr ≈ 398 ns
```

This satisfies the Standard Mode rise-time limit of 1000 ns but exceeds the Fast Mode limit of 300 ns.

### 4.5 Pull-Up Resistor Selection

The maximum permissible resistance can be estimated using:

```text
Rp(max) = tr(max) / (0.8473 x Cb)
```

The minimum permissible resistance depends on the device's LOW-level current capability:

```text
Rp(min) = (VDD - VOL(max)) / IOL
```

| Resistance | Effect |
|---|---|
| Too large | Slow rising edges and possible timing violations |
| Too small | Excessive sink current and increased power consumption |
| Properly selected | Reliable signal transitions within timing limits |

Values such as 2.2 kΩ and 4.7 kΩ are common starting points for small I2C buses, but the correct value must be calculated according to the electrical requirements.

---

## 5. I2C Speed Modes

The I2C specification defines multiple communication modes.

### 5.1 Available Speed Modes

| Mode | Maximum Clock Frequency | Direction |
|---|---:|---|
| Standard Mode (Sm) | 100 kHz | Bidirectional |
| Fast Mode (Fm) | 400 kHz | Bidirectional |
| Fast Mode Plus (Fm+) | 1 MHz | Bidirectional |
| High-Speed Mode (Hs) | 3.4 MHz | Bidirectional |
| Ultra Fast Mode (UFm) | 5 MHz | Unidirectional |

### 5.2 Speed Comparison

```text
Standard Mode    0.1 MHz | █
Fast Mode        0.4 MHz | ██
Fast Mode Plus   1.0 MHz | █████
High-Speed Mode  3.4 MHz | █████████████████
Ultra Fast Mode  5.0 MHz | █████████████████████████

Approximate scale: 1 block = 0.2 MHz
```

### 5.3 Standard Mode

- Maximum clock frequency of 100 kHz.
- Commonly used for basic sensors, RTCs and EEPROMs.
- Less demanding rise-time requirements than faster modes.

### 5.4 Fast Mode

- Maximum clock frequency of 400 kHz.
- Provides four times the maximum clock frequency of Standard Mode.
- Requires faster signal transitions.

### 5.5 Fast Mode Plus

- Maximum clock frequency of 1 MHz.
- Supports stronger LOW-level output drive.
- Requires compatible hardware and suitable bus electrical characteristics.

### 5.6 High-Speed Mode

- Supports data transfer up to 3.4 MHz under specified conditions.
- Requires a special master-code sequence to enter High-Speed Mode.
- Uses additional electrical and timing mechanisms compared with conventional modes.

### 5.7 Ultra Fast Mode

- Supports data transfer up to 5 MHz.
- Uses unidirectional communication.
- Uses push-pull signaling.
- Does not support conventional ACK/NACK, arbitration or clock stretching.

Ultra Fast Mode is an exception to the normal bidirectional, open-drain I2C architecture.

### 5.8 Downward Compatibility

Higher-speed I2C devices generally support operation at lower compatible speeds, subject to their specifications.

| Device Capability | Standard Mode | Fast Mode | Fast Mode Plus |
|---|---|---|---|
| Standard Mode | Yes | No | No |
| Fast Mode | Yes | Yes | No |
| Fast Mode Plus | Yes | Yes | Yes |

High-Speed Mode has a special entry sequence, while Ultra Fast Mode is electrically different and should not be treated as a conventional backward-compatible I2C mode.

### 5.9 STM32F446RE Supported Modes

| Peripheral | Supported Maximum Speed |
|---|---:|
| I2C1 | 400 kHz |
| I2C2 | 400 kHz |
| I2C3 | 400 kHz |
| FMPI2C1 | 1 MHz |

The conventional I2C peripherals support Standard Mode and Fast Mode.

FMPI2C1 is a separate peripheral with a different register architecture. A driver developed for I2C1, I2C2 and I2C3 cannot directly be reused for FMPI2C1 without modifications.

---

## 6. I2C GPIO Pin Configuration

Before configuring the I2C peripheral, the corresponding GPIO pins must be initialized.

### 6.1 Required GPIO Configuration

| Configuration Item | Required Setting |
|---|---|
| GPIO Mode | Alternate Function |
| GPIO Output Type | Open-drain |
| GPIO Pull-up/Pull-down | No internal pull-up when suitable external pull-ups are present |
| GPIO Output Speed | According to electrical and timing requirements |
| Alternate Function | Corresponding I2C alternate function |

### 6.2 STM32F446RE I2C1 Pin Mapping

| GPIO Pin | Peripheral Function | Alternate Function |
|---|---|---|
| PB6 | I2C1_SCL | AF4 |
| PB7 | I2C1_SDA | AF4 |
| PB8 | I2C1_SCL | AF4 |
| PB9 | I2C1_SDA | AF4 |

Example configuration using PB8 and PB9:

```text
STM32F446RE                      I2C Slave

PB8 (I2C1_SCL) ------------------- SCL

PB9 (I2C1_SDA) ------------------- SDA

GND            ------------------- GND
```

SDA and SCL require independent pull-up resistors connected to a compatible bus supply.

### 6.3 GPIO Registers Involved

| Register | Purpose |
|---|---|
| GPIO_MODER | Selects alternate-function mode |
| GPIO_OTYPER | Selects open-drain output |
| GPIO_OSPEEDR | Configures GPIO output speed |
| GPIO_PUPDR | Configures internal pull-up/pull-down |
| GPIO_AFRL / AFRH | Selects the required alternate function |

The GPIO output-speed setting is not the I2C communication frequency. The I2C clock frequency is configured through the I2C peripheral's timing registers.

---

## 7. I2C Addressing

I2C uses addressing to identify the peripheral with which the master wants to communicate.

### 7.1 7-Bit Addressing

In 7-bit addressing, the slave address occupies seven bits. The eighth bit specifies the communication direction.

```text
 Bit:    7    6    5    4    3    2    1    0
       +----+----+----+----+----+----+----+-----+
       | A6 | A5 | A4 | A3 | A2 | A1 | A0 | R/W |
       +----+----+----+----+----+----+----+-----+
       |<-------- Slave Address -------->|

R/W = 0 : Master Write
R/W = 1 : Master Read
```

A 7-bit address provides 128 possible bit combinations. However, some addresses are reserved by the I2C specification.

The normal unreserved address range is `0x08` to `0x77`.

### 7.2 Address Byte Calculation

The transmitted address byte is calculated as:

```text
Address Byte = (Slave Address << 1) | R/W
```

**Example: Slave address = 0x68**

```text
7-bit address:

0x68 = 1101000

After left shift:

1101000 << 1 = 11010000
```

For a write operation:

```text
11010000 | 0 = 11010000

Write address byte = 0xD0
```

For a read operation:

```text
11010000 | 1 = 11010001

Read address byte = 0xD1
```

| Parameter | Value |
|---|---|
| Actual 7-bit slave address | 0x68 |
| Transmitted write address byte | 0xD0 |
| Transmitted read address byte | 0xD1 |

**Important:** The driver API should clearly define whether it accepts a 7-bit address or an already shifted address.

Passing an already shifted address to an API that performs the shift internally will generate an incorrect address.

### 7.3 10-Bit Addressing

10-bit addressing provides a larger address space.

The initial write-format addressing sequence uses two bytes.

```text
First Address Byte:

+---+---+---+---+---+----+----+-----+
| 1 | 1 | 1 | 1 | 0 | A9 | A8 |  0  |
+---+---+---+---+---+----+----+-----+

Second Address Byte:

+----+----+----+----+----+----+----+----+
| A7 | A6 | A5 | A4 | A3 | A2 | A1 | A0 |
+----+----+----+----+----+----+----+----+
```

A 10-bit read operation requires an additional repeated START followed by the first address byte with the read bit set.

### 7.4 Own Address vs Target Address

These two address types have different purposes during driver development.

| Address | Purpose |
|---|---|
| Own Device Address | Identifies the STM32 when operating as a slave |
| Target Slave Address | Identifies the external device with which the STM32 master wants to communicate |

The own device address is configured during peripheral initialization.

The target slave address is normally provided as an argument to the transmission or reception API.

---

## 8. START, STOP and Repeated START Conditions

START and STOP conditions control the beginning and termination of I2C communication.

The following timing diagrams are idealized digital waveforms and are not drawn to scale.

### 8.1 START Condition (S)

A START condition occurs when SDA transitions from HIGH to LOW while SCL remains HIGH.

```text
               START Condition

SCL    ‾‾‾‾‾‾‾‾‾‾‾‾\____________

SDA    ‾‾‾‾‾‾\__________________

             ^
             |
           START

Time   ------------------------->
```

**Sequence:**

1. The bus is initially free.
2. SDA and SCL are HIGH.
3. The master pulls SDA LOW while SCL remains HIGH.
4. The master holds this condition for the required duration.
5. SCL is pulled LOW to begin clock generation.

After the START condition, the bus is considered busy.

### 8.2 STOP Condition (P)

A STOP condition occurs when SDA transitions from LOW to HIGH while SCL remains HIGH.

```text
                STOP Condition

SCL    ______/‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾

SDA    ______________/‾‾‾‾‾‾‾‾‾

                     ^
                     |
                    STOP

Time   ------------------------->
```

**Sequence:**

1. SDA is held LOW.
2. The master releases SCL.
3. SCL becomes HIGH.
4. The master waits for the required STOP setup time.
5. The master releases SDA.
6. SDA transitions HIGH, generating the STOP condition.

The bus becomes available for a new transaction after the required bus-free interval.

### 8.3 START vs STOP

```text
START (S)                  STOP (P)

SCL  ‾‾‾‾‾‾‾‾‾‾‾           SCL  ‾‾‾‾‾‾‾‾‾‾‾

SDA  ‾‾‾‾‾\_____           SDA  _____/‾‾‾‾‾
          |                          |
        START                       STOP
```

| Condition | SCL State | SDA Transition |
|---|---|---|
| START | HIGH | HIGH to LOW |
| STOP | HIGH | LOW to HIGH |

### 8.4 Repeated START Condition (Sr)

A Repeated START is a START condition generated without generating a STOP condition after the previous transfer.

```text
             Repeated START

SCL    __________/‾‾‾‾‾‾‾‾‾‾\_____

SDA    ___/‾‾‾‾‾‾‾‾‾‾‾‾\__________

                       ^
                       |
                  Repeated START
```

SDA is first released while SCL is LOW. SCL is then released HIGH, followed by a falling transition on SDA.

This generates another START condition without releasing ownership of the bus.

### 8.5 Why is Repeated START Required?

Many I2C peripherals contain internal registers.

Reading a specific register commonly requires two operations:

1. Write the internal register address.
2. Read data from that register.

```text
          Write Phase

START
  |
Slave Address + Write
  |
 ACK
  |
Register Address
  |
 ACK
  |
Repeated START
  |
Slave Address + Read
  |
 ACK
  |
Receive Data
  |
NACK
  |
STOP

           Read Phase
```

Repeated START allows the master to change the communication direction while retaining control of the bus.

It can also be used to address another device without first generating STOP.

---

## 9. Data Validity and Bit Transmission

### 9.1 Data Validity Rule

The fundamental I2C data transmission rule is:

**During normal data transfer, SDA must remain stable while SCL is HIGH. SDA can change while SCL is LOW.**

```text
             Bit 1          Bit 0

SCL    ____/‾‾‾‾\______/‾‾‾‾\____

SDA    __/‾‾‾‾‾‾‾‾\______________

           |----|      |----|
            Data        Data
            valid       valid

Time   --------------------------->
```

During the first HIGH clock period, SDA represents logic 1.

During the second HIGH clock period, SDA represents logic 0.

### 9.2 Data Transmission Process

1. The transmitter prepares the next data bit while SCL is LOW.
2. SCL transitions HIGH.
3. The receiver reads the stable SDA value.
4. SCL transitions LOW.
5. The transmitter prepares the next bit.

This process repeats for all eight bits of a byte.

### 9.3 Exceptions to Data Validity

START and STOP conditions are exceptions because they intentionally change SDA while SCL is HIGH.

| SDA Transition | SCL State | Interpretation |
|---|---|---|
| HIGH to LOW | HIGH | START condition |
| LOW to HIGH | HIGH | STOP condition |
| HIGH to LOW | LOW | Normal data preparation |
| LOW to HIGH | LOW | Normal data preparation |

An unintended SDA transition while SCL is HIGH can be interpreted as an unexpected START or STOP condition.

---

## 10. ACK and NACK Mechanism

Every address or data byte in conventional I2C communication is followed by an acknowledgement bit.

Therefore, transferring one byte requires nine clock pulses.

```text
Clock Pulse:

   1    2    3    4    5    6    7    8     9
   |    |    |    |    |    |    |    |     |
  D7   D6   D5   D4   D3   D2   D1   D0   ACK/NACK

  |<---------- Transmitter ---------->| Receiver
```

During the ninth clock pulse, the transmitter releases SDA so that the receiver can control the acknowledgement bit.

### 10.1 ACK – Acknowledge

ACK indicates that the receiver has acknowledged the transmitted byte.

The receiver pulls SDA LOW during the ninth clock pulse.

### 10.2 NACK – Not Acknowledge

NACK occurs when SDA remains HIGH during the ninth clock pulse.

The receiver does not pull the line LOW.

### 10.3 ACK and NACK Waveforms

```text
                Ninth Clock Pulse

SCL         ____/‾‾‾‾‾‾\____
                |      |
                |      |
SDA (ACK)   __________________
                Logic 0

SDA (NACK)  ‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾
                Logic 1
```

| Parameter | ACK | NACK |
|---|---|---|
| SDA Level | LOW | HIGH |
| Receiver Action | Pulls SDA LOW | Releases SDA |
| Clock Number | Ninth | Ninth |
| Interpretation | Byte acknowledged | Byte not acknowledged |

### 10.4 Who Generates ACK?

The device receiving the byte generates the acknowledgement.

| Operation | Transmitter | ACK Generator |
|---|---|---|
| Address transmission | Master | Slave |
| Master write | Master | Slave |
| Master read | Slave | Master |

### 10.5 Why Does the Master Generate NACK During Reception?

Consider a master that wants to receive three bytes from a slave.

```text
Slave sends Byte 1 ---> Master generates ACK

Slave sends Byte 2 ---> Master generates ACK

Slave sends Byte 3 ---> Master generates NACK

Master generates STOP
```

The NACK informs the slave that the master does not require another byte.

Therefore, NACK is not always an error.

### 10.6 Possible Reasons for NACK

- Incorrect slave address.
- Slave device is disconnected.
- Slave device is not ready.
- Receiver cannot accept additional data.
- Unsupported command or data.
- Master has completed its read operation.

The driver must distinguish between an expected NACK and an acknowledgement failure.

---

## 11. I2C Communication Process

### 11.1 General Communication Frame

```text
+-------+-----------+-----+------+--------+------+------+
| START | Address   | R/W | ACK  |  Data  | ACK  | STOP |
+-------+-----------+-----+------+--------+------+------+
           7 bits    1 bit 1 bit   8 bits   1 bit
```

A transaction can contain multiple data bytes.

### 11.2 Master Write Operation

Consider an STM32 master transmitting two bytes to a slave with address `0x68`.

```text
Master                              Slave
   |                                  |
   |----------- START --------------->|
   |                                  |
   |-------- Address + Write -------->|
   |<------------ ACK ----------------|
   |                                  |
   |---------- Data Byte 1 ---------->|
   |<------------ ACK ----------------|
   |                                  |
   |---------- Data Byte 2 ---------->|
   |<------------ ACK ----------------|
   |                                  |
   |----------- STOP ---------------->|
```

Example protocol frame:

```text
 S    0xD0    A    0x25    A    0x50    A    P
 |      |     |      |     |      |     |    |
START Address ACK   Data   ACK   Data   ACK STOP
```

### 11.3 Master Read Operation

Consider an STM32 master receiving two bytes from a slave.

```text
Master                              Slave
   |                                  |
   |----------- START --------------->|
   |                                  |
   |--------- Address + Read -------->|
   |<------------ ACK ----------------|
   |                                  |
   |<---------- Data Byte 1 ----------|
   |------------- ACK --------------->|
   |                                  |
   |<---------- Data Byte 2 ----------|
   |------------- NACK -------------->|
   |                                  |
   |----------- STOP ---------------->|
```

Example protocol frame:

```text
 S    0xD1    A    0x25    A    0x50    N    P
```

The master continues generating SCL even when the slave is transmitting data.

### 11.4 Combined Write and Read Operation

Example: Reading register `0x10` from a device with slave address `0x68`.

```text
 S | 0xD0 | A | 0x10 | A | Sr | 0xD1 | A | DATA | N | P
     Write       Register       Read
     Address     Address        Address

S  = START
Sr = Repeated START
P  = STOP
A  = ACK
N  = NACK
```

This is a common communication sequence for sensors, RTC modules and other register-based peripherals.

### 11.5 Clock Frequency vs Actual Data Throughput

The I2C clock frequency is not equal to the useful application data rate.

Every byte requires an additional acknowledgement clock pulse.

For a write transaction containing one address byte and two data bytes:

```text
Address phase = 9 clock pulses
Data Byte 1   = 9 clock pulses
Data Byte 2   = 9 clock pulses

Total         = 27 clock pulses
```

At 100 kHz:

```text
Clock period = 10 us

Clocked transfer duration = 27 x 10 us
                          = 270 us
```

This excludes additional START, STOP, bus-free and clock-stretching delays.

---

## 12. I2C Timing Specifications

Correct I2C communication requires both logical correctness and compliance with electrical timing requirements.

### 12.1 Important Timing Parameters

| Parameter | Description |
|---|---|
| `tLOW` | Duration of the LOW clock period |
| `tHIGH` | Duration of the HIGH clock period |
| `tHD;STA` | START condition hold time |
| `tSU;STA` | Repeated START setup time |
| `tSU;STO` | STOP condition setup time |
| `tSU;DAT` | Data setup time |
| `tHD;DAT` | Data hold time |
| `tBUF` | Bus-free time between STOP and START |
| `tr` | Signal rise time |
| `tf` | Signal fall time |

### 12.2 SCL HIGH and LOW Timing

```text
                   tHIGH
                 |<----->|

SCL    __________/‾‾‾‾‾‾‾\___________/‾‾‾‾‾
                         |           |
                         |<--------->|
                              tLOW
```

The clock period approximately consists of the HIGH period, LOW period and signal transition times.

### 12.3 START Condition Hold Time

`tHD;STA` specifies how long the START condition must be maintained before SCL transitions LOW.

```text
SCL    ‾‾‾‾‾‾‾‾‾‾‾‾‾\___________

SDA    ‾‾‾‾‾‾\___________________

             |<----->|
               tHD;STA
```

### 12.4 STOP Condition Setup Time

`tSU;STO` specifies the minimum time between SCL becoming HIGH and SDA transitioning HIGH to generate STOP.

```text
              STOP Setup Timing

SCL    ______/‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾

SDA    ______________/‾‾‾‾‾‾‾‾‾

             |<----->|
               tSU;STO
                     |
                    STOP
```

The master must not release SDA to generate STOP before the required setup time has been satisfied.

Minimum STOP setup time:

- Standard Mode: 4.0 µs.
- Fast Mode: 0.6 µs.
- Fast Mode Plus: 0.26 µs.

### 12.5 Bus-Free Time

`tBUF` is the minimum time between a STOP condition and the next START condition.

```text
SCL    ‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾

SDA    _____/‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾\_______
            |                |
           STOP             START
            |<-------------->|
                   tBUF
```

Repeated START does not require a STOP-to-START bus-free interval because the bus is not released.

### 12.6 Timing Specification Comparison

| Timing Parameter | Standard Mode | Fast Mode | Fast Mode Plus |
|---|---:|---:|---:|
| Maximum SCL frequency | 100 kHz | 400 kHz | 1 MHz |
| Minimum `tLOW` | 4.7 µs | 1.3 µs | 0.5 µs |
| Minimum `tHIGH` | 4.0 µs | 0.6 µs | 0.26 µs |
| Minimum `tHD;STA` | 4.0 µs | 0.6 µs | 0.26 µs |
| Minimum `tSU;STA` | 4.7 µs | 0.6 µs | 0.26 µs |
| Minimum `tSU;STO` | 4.0 µs | 0.6 µs | 0.26 µs |
| Minimum `tSU;DAT` | 250 ns | 100 ns | 50 ns |
| Minimum `tBUF` | 4.7 µs | 1.3 µs | 0.5 µs |
| Maximum rise time | 1000 ns | 300 ns | 120 ns |
| Maximum fall time | 300 ns | 300 ns | 120 ns |

These are selected protocol timing limits from NXP UM10204. Actual electrical measurements use specified voltage thresholds rather than ideal instantaneous transitions.

---

## 13. Clock Stretching

### 13.1 What is Clock Stretching?

Clock stretching allows a device, commonly a slave, to delay communication by holding SCL LOW.

A slave may require additional time to:

- Process received data.
- Prepare the next transmission byte.
- Read or write internal registers.
- Complete an internal operation.

### 13.2 Working of Clock Stretching

```text
Master's requested clock:

       ____/‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾

Actual SCL on the bus:

       ______________/‾‾‾‾‾‾‾
           |         |
           |<------->|
          Clock Stretching
```

The master releases SCL, but the slave continues pulling it LOW.

The actual SCL line becomes HIGH only after the slave releases it.

### 13.3 Why is Clock Stretching Possible?

Clock stretching is possible because SCL uses open-drain signaling.

Neither device actively drives SCL HIGH.

The master must monitor the actual state of the SCL line before continuing communication.

**Driver consideration:** Timeout mechanisms are useful to prevent the application from waiting indefinitely if SCL remains LOW because of a malfunctioning device.

---

## 14. Multi-Master Arbitration

### 14.1 What is Arbitration?

Arbitration is the mechanism used to determine which master continues communication when multiple masters attempt to transmit simultaneously.

Arbitration takes place by monitoring SDA while SCL is HIGH.

### 14.2 Working of Arbitration

Consider two masters attempting to transmit different data bits.

```text
Bit Number:     1   2   3   4

Master A:       1   0   1   0

Master B:       1   0   0   -

Actual SDA:     1   0   0   0
                        |
                        |
              Master A loses arbitration
```

During the third bit:

- Master A attempts to transmit logic 1 by releasing SDA.
- Master B transmits logic 0 by pulling SDA LOW.
- The actual bus state becomes LOW.
- Master A detects that the bus does not match its transmitted bit.
- Master A loses arbitration.
- Master B continues communication.

The losing master must stop driving SDA without disturbing the winning master's transaction.

### 14.3 Why Does Arbitration Work Without Data Corruption?

Logic LOW dominates the open-drain bus.

A master transmitting LOW observes the expected LOW state, while a master transmitting HIGH detects the mismatch and withdraws.

Consequently, the winning master's data remains valid.

In the STM32 conventional I2C peripheral, arbitration loss is indicated by the `ARLO` status flag.

---

## 15. Clock Synchronization

Clock synchronization is required when multiple masters generate different clock timings on the same I2C bus.

### 15.1 Synchronization Principle

Since SCL uses open-drain signaling:

- Any master can pull SCL LOW.
- SCL remains LOW until all masters release it.
- The HIGH period ends when any participating master pulls SCL LOW again.

### 15.2 Example

```text
Master A requested LOW period: 4 us

Master B requested LOW period: 6 us

Actual SCL LOW period:         6 us
```

```text
Master A    ____/‾‾‾‾‾‾‾‾‾‾‾

Master B    ______/‾‾‾‾‾‾‾‾‾

Actual SCL  ______/‾‾‾‾‾‾‾‾‾
```

The synchronized clock follows:

```text
SCL LOW period  = Longest requested LOW period

SCL HIGH period = Shortest requested HIGH period
```

### 15.3 Clock Stretching vs Clock Synchronization vs Arbitration

| Feature | Signal | Purpose |
|---|---|---|
| Clock Stretching | SCL | Allows a device to delay communication |
| Clock Synchronization | SCL | Synchronizes clocks between multiple masters |
| Arbitration | SDA | Determines which master retains bus control |

Although all three mechanisms depend on open-drain signaling, they solve different communication problems.

---

## 16. I2C Driver Development Requirements

The objective of register-level driver development is to provide reusable APIs that allow the application to communicate through the I2C peripheral without directly manipulating its registers.

### 16.1 Driver Architecture

```text
+------------------------------------------+
|            User Application              |
|     Sensors, EEPROM, RTC, Displays       |
+------------------------------------------+
                     |
                     v
+------------------------------------------+
|              I2C Driver APIs             |
|                                          |
|  Initialization     Data Transmission    |
|  Clock Control      Data Reception       |
|  Interrupt Control  Error Handling       |
+------------------------------------------+
                     |
                     v
+------------------------------------------+
|        Device-Specific Header File       |
|                                          |
|  Register Structures                     |
|  Peripheral Base Addresses               |
|  Register Bit Positions                   |
|  Clock Control Macros                     |
+------------------------------------------+
                     |
                     v
+------------------------------------------+
|          STM32 I2C Peripheral            |
|                                          |
|    CR1, CR2, DR, SR1, SR2, CCR, TRISE     |
+------------------------------------------+
                     |
                     v
              SDA and SCL Bus
                     |
                     v
               External Device
```

GPIO configuration is handled through the GPIO driver, while the I2C driver manages the communication peripheral.

### 16.2 Required Driver APIs

The following APIs represent the planned driver functionality.

| API Category | Purpose |
|---|---|
| Peripheral Clock Control | Enables or disables the peripheral clock |
| Initialization | Configures I2C peripheral settings |
| Deinitialization | Resets the peripheral |
| Peripheral Control | Enables or disables I2C operation |
| Master Send Data | Transmits data in master mode |
| Master Receive Data | Receives data in master mode |
| Slave Send Data | Transmits data in slave mode |
| Slave Receive Data | Receives data in slave mode |
| ACK Control | Configures acknowledgement behavior |
| Flag Status | Reads peripheral status flags |
| IRQ Configuration | Configures interrupt handling |
| Interrupt-Based TX/RX | Supports non-blocking communication |
| Error Handling | Detects and manages communication errors |
| Application Callback | Notifies the application of communication events |

### 16.3 Communication Implementation Methods

| Method | Working | CPU Involvement |
|---|---|---|
| Polling | CPU continuously checks peripheral status flags | High |
| Interrupt | Peripheral generates interrupts when events occur | Reduced |
| DMA | DMA controller transfers data between memory and peripheral | Low during data movement |

Polling-based APIs provide a useful starting point for understanding peripheral operation before implementing interrupt-based and DMA-based communication.

---

## 17. User-Configurable Items

A reusable driver should allow the application to configure peripheral settings without modifying the internal driver source code.

### 17.1 Basic Configuration Parameters

| Configuration Item | Purpose |
|---|---|
| Peripheral Instance | Selects I2C1, I2C2 or I2C3 |
| SCL Speed | Selects the communication clock frequency |
| Own Device Address | Configures the STM32 slave address |
| ACK Control | Configures acknowledgement behavior |
| Fast Mode Duty Cycle | Selects the Fast Mode clock duty-cycle configuration |

### 17.2 Additional Configurable Features

| Configuration Item | Purpose |
|---|---|
| Addressing Mode | Selects 7-bit or 10-bit own addressing |
| Dual Addressing | Allows recognition of a second own address |
| General Call | Enables response to the general-call address |
| Clock Stretching | Configures slave clock-stretching behavior |
| Analog Filter | Controls analog noise filtering |
| Digital Filter | Configures digital noise filtering |

These additional features can be incorporated as the driver development progresses.

### 17.3 Proposed I2C Configuration Structure

```c
typedef struct
{
    uint32_t I2C_SCLSpeed;
    uint8_t  I2C_DeviceAddress;
    uint8_t  I2C_ACKControl;
    uint8_t  I2C_FMDutyCycle;

} I2C_Config_t;
```

This is an introductory configuration structure for a driver supporting conventional I2C and 7-bit addressing.

Supporting 10-bit own addresses would require a wider address field and additional configuration.

### 17.4 Proposed Configuration Macros

```c
#define I2C_SCL_SPEED_SM       100000U
#define I2C_SCL_SPEED_FM4K    400000U

#define I2C_ACK_ENABLE        1U
#define I2C_ACK_DISABLE       0U

#define I2C_FM_DUTY_2         0U
#define I2C_FM_DUTY_16_9      1U
```

The application can use these macros to configure the peripheral in a readable manner.

### 17.5 Initialization Parameters vs Runtime Parameters

| Initialization Parameters | Runtime Parameters |
|---|---|
| Peripheral instance | Target slave address |
| Own device address | Transmission buffer |
| SCL speed | Reception buffer |
| Initial ACK configuration | Number of bytes |
| Fast Mode duty cycle | Repeated START requirement |
| Filter configuration | Read/write operation |

The target slave address should generally be passed to the communication API because the master may communicate with different slave devices using the same peripheral.

---

## 18. Introduction to STM32 I2C Registers

The conventional STM32F446RE I2C peripheral contains several registers responsible for communication control, timing, data transfer and status monitoring.

| Register | Full Name | Purpose |
|---|---|---|
| CR1 | Control Register 1 | Peripheral enable, START, STOP and ACK control |
| CR2 | Control Register 2 | Peripheral clock frequency field, interrupt and DMA configuration |
| OAR1 | Own Address Register 1 | Primary own device address |
| OAR2 | Own Address Register 2 | Secondary own device address |
| DR | Data Register | Data transmission and reception |
| SR1 | Status Register 1 | Communication events and error flags |
| SR2 | Status Register 2 | Bus status and operating mode |
| CCR | Clock Control Register | SCL timing and Fast Mode duty cycle |
| TRISE | Rise Time Register | Maximum rise-time configuration |
| FLTR | Filter Register | Analog and digital filter configuration |

### 18.1 Peripheral Clock vs SCL Clock

The I2C peripheral input clock and the generated SCL clock are different.

```text
System Clock
     |
     v
AHB Clock
     |
     v
APB1 Prescaler
     |
     v
PCLK1 (I2C Peripheral Input Clock)
     |
     v
I2C Timing Configuration
     |
     v
SCL Communication Clock
```

The conventional STM32 I2C peripherals use the APB1 peripheral clock.

The SCL frequency is derived from this clock using the peripheral's timing configuration.

For Standard Mode, the nominal relationship is:

```text
fSCL = PCLK1 / (2 x CCR)
```

**Example:**

```text
PCLK1 = 16 MHz
Required SCL = 100 kHz

CCR = 16000000 / (2 x 100000)

CCR = 80
```

This example assumes the actual APB1 clock is 16 MHz. The system clock frequency alone does not determine the I2C peripheral clock.

Detailed CCR, TRISE, register configuration and flag-handling sequences are reserved for the next stage of driver development.

---

## 19. I2C Protocol Analysis and Debugging

Understanding the physical communication signals is essential when developing a register-level driver.

A logic analyzer can be used to observe SDA and SCL signals and decode the I2C protocol.

### 19.1 Logic Analyzer Connections

```text
STM32F446RE              Logic Analyzer

I2C_SCL  ------------------ Channel 0

I2C_SDA  ------------------ Channel 1

GND      ------------------ GND
```

The logic analyzer monitors the existing communication bus without generating the I2C signals.

### 19.2 Suggested Saleae Logic 2 Configuration

| Parameter | Configuration |
|---|---|
| Analyzer | I2C |
| SCL Channel | Channel 0 |
| SDA Channel | Channel 1 |
| Display Format | Hexadecimal |
| Initial Capture Method | Timed capture |
| Optional Trigger | SDA falling edge |
| Standard Mode Sample Rate | 2–4 MS/s or higher |
| Fast Mode Sample Rate | 8–10 MS/s or higher |

A falling-edge trigger on SDA is useful when starting from an idle bus, but it is not exclusively a START-condition trigger because SDA also falls during normal data transmission.

The selected sample rate must be supported by the logic analyzer.

### 19.3 Expected Protocol Decoding

For a write operation to slave address `0x68`:

```text
START | Address: 0x68 Write | ACK | Data: 0x25 | ACK | STOP
```

The actual address byte transmitted on the wire is `0xD0`.

Many protocol decoders display the 7-bit address separately from the read/write direction.

### 19.4 Common Debugging Issues

| Observed Problem | Possible Cause |
|---|---|
| SDA and SCL remain HIGH | Peripheral disabled, no START generated or incorrect configuration |
| SDA remains LOW | Device holding the bus, wiring issue or incomplete transaction |
| SCL remains LOW | Clock stretching, peripheral state or wiring issue |
| No acknowledgement | Incorrect address or unavailable slave |
| Incorrect decoded address | Incorrect address shifting |
| Unexpected START or STOP | Signal integrity or timing problem |
| Incorrect SCL frequency | Incorrect PCLK1 or CCR configuration |
| Slow rising edges | Excessive pull-up resistance or bus capacitance |
| Incorrect received data | Timing, noise or communication sequence issue |
| Application hangs | Status flag not set or missing timeout handling |

### 19.5 Recommended Debugging Sequence

```text
Verify GPIO and wiring
          |
          v
Verify peripheral clock
          |
          v
Check SDA and SCL idle states
          |
          v
Capture START condition
          |
          v
Verify SCL frequency
          |
          v
Decode slave address
          |
          v
Check ACK/NACK
          |
          v
Verify transmitted or received data
          |
          v
Check STOP condition
          |
          v
Inspect peripheral status and error flags
```

A digital logic analyzer is useful for protocol decoding and digital timing measurements. An oscilloscope or suitable analog measurement instrument is required to accurately inspect voltage levels, analog rise times, ringing and other signal-integrity problems.

---

## 20. Key Takeaways

- I2C is a synchronous, address-based, two-wire communication protocol.
- SDA transfers addresses, data and acknowledgement bits.
- SCL synchronizes communication.
- Conventional I2C uses open-drain signaling with independent pull-up resistors.
- A master can operate as either a transmitter or receiver.
- START occurs when SDA falls while SCL is HIGH.
- STOP occurs when SDA rises while SCL is HIGH.
- Repeated START allows another transfer without releasing the bus.
- SDA must remain stable while SCL is HIGH during normal data transmission.
- Every address or data byte is followed by an acknowledgement clock pulse.
- ACK is represented by LOW and NACK by HIGH.
- NACK after the final received byte is normal during master reception.
- Clock stretching allows a device to delay communication.
- Arbitration resolves simultaneous master transmission attempts.
- Clock synchronization coordinates clocks between multiple masters.
- The actual I2C communication speed depends on peripheral timing configuration and bus electrical characteristics.
- A reusable driver separates hardware-specific implementation from application-level configuration.
- Logic analyzer-based protocol decoding is an important technique for validating driver behavior.

---

## 21. Development Scope

### Current Stage – Protocol Fundamentals

- [x] I2C protocol fundamentals.
- [x] I2C and SPI comparison.
- [x] Open-drain architecture.
- [x] Pull-up resistor requirements.
- [x] SDA and SCL signal characteristics.
- [x] I2C speed modes.
- [x] GPIO configuration requirements.
- [x] Addressing mechanisms.
- [x] START, STOP and Repeated START conditions.
- [x] ACK and NACK mechanisms.
- [x] Data validity and timing specifications.
- [x] Clock stretching, arbitration and synchronization.
- [x] Driver requirements and configurable parameters.

### Next Stage – Register-Level Driver Implementation

- [ ] Detailed I2C register analysis.
- [ ] Peripheral clock configuration.
- [ ] APB1 clock frequency calculation.
- [ ] CCR and TRISE register calculations.
- [ ] I2C initialization and deinitialization APIs.
- [ ] Status flags and event sequences.
- [ ] Master transmission and reception APIs.
- [ ] Slave transmission and reception APIs.
- [ ] Repeated START implementation.
- [ ] Interrupt-based communication.
- [ ] Error handling.
- [ ] Hardware testing and protocol decoding.
- [ ] Debugging and resolution of communication issues.

---

## 22. References

1. [NXP UM10204 – I2C-Bus Specification and User Manual](https://www.nxp.com/docs/en/user-guide/UM10204.pdf)
2. [STMicroelectronics RM0390 – STM32F446 Reference Manual](https://www.st.com/resource/en/reference_manual/dm00135183-stm32f446xx-advanced-arm-based-32-bit-mcus-stmicroelectronics.pdf)
3. [STM32F446RE Datasheet – Pin Mapping and Electrical Characteristics](https://www.st.com/resource/en/datasheet/stm32f446re.pdf)
4. [Saleae Logic Documentation](https://support.saleae.com/)

---

*This documentation forms the theoretical foundation for STM32 I2C driver development. Detailed register-level implementation, API execution sequences, hardware validation and practical debugging will be documented separately.*
