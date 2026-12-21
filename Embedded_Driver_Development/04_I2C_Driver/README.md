# I2C Driver Development – Fundamentals

## 1. Introduction to I2C

### 1.1 What is I2C?

**I2C (Inter-Integrated Circuit)** is a synchronous, serial communication protocol developed by Philips Semiconductor (now NXP).

It is commonly used for communication between microcontrollers and peripheral devices such as:

- Temperature sensors.
- EEPROMs.
- RTC (Real-Time Clock) modules.
- Accelerometers and gyroscopes.
- ADCs and DACs.
- Display controllers.
- Power-management ICs.

I2C uses only two communication lines, regardless of the number of devices connected to the bus.

### 1.2 Main Characteristics of I2C

- Synchronous serial communication.
- Uses two communication lines: SDA and SCL.
- Supports multiple master and multiple slave devices.
- Each slave device has an address.
- Uses ACK and NACK for communication acknowledgement.
- Supports half-duplex data communication.
- Uses open-drain outputs with pull-up resistors.
- Supports clock stretching by slave devices.
- Supports bus arbitration and clock synchronization.
- Communication is initiated and terminated by a master.
- Supports different communication speeds.

### 1.3 Basic I2C Bus Architecture

```text
                 VCC
                  |
          ┌───────┴───────┐
          |               |
         R1              R2
          |               |
SDA ──────┼───────────────┼──────────────
          |               |
       ┌──┴──┐         ┌──┴──┐
       | MCU |         |     |
       |     |         |     |
       └─────┘         └─────┘
       Master         Slave 1
                          |
                       Slave 2
```

All devices share the same SDA and SCL lines.

Each slave is selected using its unique I2C address (or a configured address where address selection is supported).

---

## 2. I2C vs SPI

I2C and SPI are two widely used synchronous serial communication protocols in embedded systems.

Both are used for communication between microcontrollers and peripheral devices, but they differ in their electrical interfaces, communication mechanisms, and bus architecture.

### 2.1 Comparison Between I2C and SPI

| Parameter                 | I2C                                               | SPI                                                                                     |
| ------------------------- | ------------------------------------------------- | --------------------------------------------------------------------------------------- |
| Standardization           | Defined by a dedicated protocol specification     | Commonly implemented through SPI interface conventions and device-specific requirements |
| Communication Lines       | 2 lines: SDA and SCL                              | Usually 4 lines: MOSI, MISO, SCLK, and CS                                               |
| Communication Type        | Synchronous serial                                | Synchronous serial                                                                      |
| Architecture              | Multi-master and multi-slave                      | Commonly master-slave                                                                   |
| Device Selection          | Slave addressing                                  | Chip Select (CS)                                                                        |
| Acknowledgement           | ACK and NACK supported                            | No built-in ACK/NACK mechanism                                                          |
| Output Configuration      | Open-drain                                        | Commonly push-pull                                                                      |
| Pull-up Resistors         | Required on SDA and SCL                           | Generally not required for standard push-pull signals                                   |
| Communication Mode        | Half-duplex                                       | Full-duplex is supported                                                                |
| Clock Control             | Master generates SCL; slave may stretch the clock | Master generates SCLK; slave normally does not control it                               |
| Communication Initiation  | Master generates START condition                  | Master selects slave using CS                                                           |
| Communication Termination | Master generates STOP condition                   | Master deasserts CS                                                                     |
| Arbitration               | Supported in multi-master operation               | No standard bus arbitration mechanism                                                   |
| Clock Synchronization     | Supported between masters                         | Not a standard SPI bus feature                                                          |
| Speed                     | Multiple defined speed modes                      | Depends on controller and peripheral specifications                                     |
| Hardware Complexity       | Addressing and bus-control mechanisms             | Separate chip-select management is commonly required                                    |

### 2.2 Important Differences

**1. Dedicated Protocol Specification**

I2C is defined by a formal protocol specification that describes electrical characteristics, timing requirements, addressing, START/STOP conditions, ACK/NACK, and other bus operations.

SPI implementations commonly follow established interface conventions, but detailed timing and operational requirements are often defined by individual device datasheets.

**2. Multi-Master Communication**

I2C supports multiple master devices on the same bus.

If two masters attempt to control the bus simultaneously, arbitration determines which master continues communication.

SPI generally uses a single-master architecture, although custom multi-master arrangements are possible.

**3. Acknowledgement**

I2C uses ACK and NACK bits to indicate whether a byte was acknowledged by the receiver.

SPI does not have a built-in acknowledgement mechanism. Communication success must be determined through device-specific mechanisms.

**4. Open-Drain Configuration**

I2C uses open-drain outputs. Devices can pull the bus LOW but cannot actively drive it HIGH.

External pull-up resistors bring SDA and SCL to the HIGH state.

This arrangement allows multiple devices to share the same bus safely.

**5. Clock Stretching**

In I2C, a slave can hold SCL LOW to delay the master when it needs more time to process data.

In standard SPI communication, the slave does not control the master-generated clock.

**6. Arbitration and Synchronization**

I2C provides bus arbitration and clock synchronization mechanisms for multi-master communication.

These mechanisms prevent conflicting masters from simultaneously controlling the bus.

---

## 3. I2C Signal Lines

I2C uses two communication lines:

1. SDA – Serial Data Line.
2. SCL – Serial Clock Line.

Both lines are bidirectional and use open-drain or open-collector signaling.

### 3.1 SDA – Serial Data Line

SDA is used to transfer data between the master and slave devices.

Characteristics:

- Bidirectional communication line.
- Transfers address and data bits.
- Transfers ACK/NACK information.
- Uses open-drain output configuration.
- Requires a pull-up resistor.

Data is transferred one bit at a time, with the most significant bit (MSB) transmitted first.

### 3.2 SCL – Serial Clock Line

SCL is the clock signal used to synchronize data transmission.

Characteristics:

- Generated by the master.
- Synchronizes data transfer between devices.
- Uses open-drain signaling.
- Requires a pull-up resistor.
- Can be held LOW by a slave through clock stretching.

### 3.3 Open-Drain Configuration

In an open-drain configuration, the output transistor can pull the signal LOW, but it cannot actively drive the signal HIGH.

An external pull-up resistor is required to bring the line to the HIGH state.

```text
                  VCC
                   |
                 Rpullup
                   |
                   +──────── SDA / SCL
                   |
                Open-Drain
                  Output
                   |
                  GND
```

**Working:**

- When the output transistor is OFF, the pull-up resistor brings the line HIGH.
- When the output transistor is ON, the line is pulled LOW.
- Multiple devices can share the same line without directly driving conflicting logic levels.

This is called a wired-AND arrangement.

The bus remains HIGH only when all connected devices release the line.

### 3.4 Why Are Pull-Up Resistors Required?

Since I2C devices cannot actively drive the bus HIGH, pull-up resistors establish the default HIGH state.

The pull-up resistance affects:

- Rise time.
- Signal integrity.
- Bus capacitance.
- Power consumption.
- Maximum communication speed.

A pull-up resistor that is too large can produce slow signal transitions.

A resistor that is too small can increase LOW-level current and violate device output-current specifications.

The correct pull-up value depends on bus capacitance, supply voltage, device specifications, and the required I2C speed.

---

## 4. I2C Communication Speeds and Modes

I2C supports multiple communication modes with different maximum clock frequencies.

### 4.1 I2C Speed Modes

| Mode                  | Maximum Clock Frequency | Description                           |
| --------------------- | ----------------------: | ------------------------------------- |
| Standard Mode (Sm)    |                 100 kHz | Basic I2C communication               |
| Fast Mode (Fm)        |                 400 kHz | Higher-speed communication            |
| Fast Mode Plus (Fm+)  |                   1 MHz | Supports higher data rates            |
| High-Speed Mode (Hs)  |                 3.4 MHz | Designed for high-speed communication |
| Ultra Fast Mode (UFm) |                   5 MHz | Unidirectional communication mode     |

These values represent specified maximum clock frequencies, not guaranteed speeds for every controller or peripheral.

### 4.2 Standard Mode

- Maximum clock frequency: 100 kHz.
- Suitable for low-speed peripherals.
- Commonly used with RTCs, sensors, and EEPROMs.

### 4.3 Fast Mode

- Maximum clock frequency: 400 kHz.
- Provides faster communication than Standard Mode.
- Commonly used with sensors, ADCs, and other embedded peripherals.

### 4.4 Fast Mode Plus

- Maximum clock frequency: 1 MHz.
- Supports higher communication speeds.
- Requires compatible master and slave devices.

### 4.5 High-Speed Mode

- Maximum clock frequency: 3.4 MHz.
- Designed for high-speed I2C communication.
- Uses a special High-Speed master-code sequence before entering high-speed data transfer.

### 4.6 Ultra Fast Mode

- Maximum clock frequency: 5 MHz.
- Supports unidirectional communication.
- Does not use the normal bidirectional ACK mechanism.
- Requires compatible devices.

### 4.7 Downward Compatibility

I2C speed modes are designed to support communication with devices operating at lower speeds, subject to the protocol requirements and device specifications.

For example:

- A Fast Mode master can communicate with a Standard Mode slave at a compatible bus speed.
- A Fast Mode Plus device can support communication with lower-speed I2C devices.
- High-Speed Mode uses a special entry sequence before high-speed communication begins.

The actual bus speed must always be compatible with every participating device.

**Important:** The maximum frequency supported by an I2C peripheral depends on both the master and slave specifications, as well as the electrical characteristics of the bus.

---

## 5. I2C Pin Configuration

I2C pins must be configured correctly to support bidirectional open-drain communication.

### 5.1 Required GPIO Configuration

For an STM32 microcontroller, the I2C pins generally require:

| GPIO Parameter     | Configuration                                                  |
| ------------------ | -------------------------------------------------------------- |
| GPIO Mode          | Alternate Function                                             |
| Output Type        | Open-Drain                                                     |
| Pull-Up/Pull-Down  | External pull-up preferred                                     |
| Output Speed       | Selected according to signal speed and electrical requirements |
| Alternate Function | Corresponding I2C alternate function                           |

### 5.2 Example: STM32F446RE I2C1 Pins

Common I2C1 pin options include:

| Pin | Function | Alternate Function |
| --- | -------- | ------------------ |
| PB6 | I2C1_SCL | AF4                |
| PB7 | I2C1_SDA | AF4                |
| PB8 | I2C1_SCL | AF4                |
| PB9 | I2C1_SDA | AF4                |

The exact pin mapping must be verified against the MCU datasheet and alternate-function table.

### 5.3 Why Open-Drain Must Be Selected?

I2C devices share the same SDA and SCL lines.

If a device actively drives a line HIGH while another device drives it LOW, electrical contention can occur.

Open-drain configuration prevents devices from actively driving the line HIGH.

Instead, devices pull the line LOW or release it, allowing the pull-up resistor to establish the HIGH state.

### 5.4 Pull-Up Resistor Configuration

External pull-up resistors are commonly connected between SDA/SCL and the bus supply voltage.

The pull-up voltage must be compatible with all connected devices.

Internal MCU pull-ups are generally too weak or insufficiently controlled for many I2C bus designs. External pull-ups are preferred for predictable electrical behavior.

---

## 6. I2C Addressing

I2C uses addressing to select the slave device with which the master wants to communicate.

### 6.1 7-Bit Addressing

Most I2C devices use 7-bit addressing.

A 7-bit address is followed by a Read/Write bit to form the address byte transmitted on the bus.

```text
       7-bit Slave Address       R/W
      ┌─────────────────────┬────────┐
      | A6 A5 A4 A3 A2 A1 A0|   R/W  |
      └─────────────────────┴────────┘
              7 bits          1 bit
```

The R/W bit indicates the direction of data transfer:

- `0` = Write operation.
- `1` = Read operation.

The transmitted address byte is:

```text
Address Byte = (7-bit Address << 1) | R/W
```

**Example:**

Suppose the 7-bit slave address is `0x48`.

For a write operation:

```text
(0x48 << 1) | 0 = 0x90
```

For a read operation:

```text
(0x48 << 1) | 1 = 0x91
```

The 7-bit address and the transmitted 8-bit address byte are different representations.

### 6.2 10-Bit Addressing

I2C also supports 10-bit addressing.

It allows a larger address space and uses a two-byte address sequence.

The first address byte contains a special 10-bit addressing prefix and the upper address bits. The second byte contains the remaining address bits.

10-bit addressing is less common than 7-bit addressing.

---

## 7. I2C Communication Process

I2C communication is controlled by a master device.

The master generates the clock and initiates communication using a START condition.

A typical communication sequence is:

1. Master generates START condition.
2. Master transmits the slave address.
3. Master transmits the R/W bit.
4. The addressed slave acknowledges the address using ACK.
5. Data transfer begins.
6. The receiver acknowledges each received byte using ACK or NACK.
7. Master generates STOP or Repeated START condition.

### 7.1 Basic I2C Communication Format

```text
START  Address  R/W  ACK  DATA  ACK  DATA  ACK  STOP
  |       |      |    |     |    |     |    |    |
  v       v      v    v     v    v     v    v    v

  S     A6...A0  0/1   A    D7...D0 A   D7...D0 A   P
```

Each transmitted byte contains 8 bits.

The receiver responds with a ninth clock pulse containing ACK or NACK.

### 7.2 Write Operation

In a write operation, the master sends data to the slave.

```text
Master                         Slave
   |                              |
   |-------- START -------------->|
   |                              |
   |------ Slave Address -------->|
   |                              |
   |<--------- ACK ---------------|
   |                              |
   |--------- Data -------------->|
   |                              |
   |<--------- ACK ---------------|
   |                              |
   |--------- STOP -------------->|
```

### 7.3 Read Operation

In a read operation, the master receives data from the slave.

```text
Master                         Slave
   |                              |
   |-------- START -------------->|
   |                              |
   |------ Slave Address -------->|
   |                              |
   |<--------- ACK ---------------|
   |                              |
   |<--------- Data --------------|
   |                              |
   |--------- ACK/NACK ---------->|
   |                              |
   |--------- STOP -------------->|
```

During a read operation, the master is the receiver and controls whether it acknowledges the received bytes.

The master generally sends ACK after bytes it wants to continue receiving and NACK after the final byte before generating STOP or a Repeated START.

---

## 8. START and STOP Conditions

START and STOP conditions are special signal transitions used to control I2C communication.

They are generated by the master.

### 8.1 START Condition

A START condition occurs when SDA transitions from HIGH to LOW while SCL remains HIGH.

```text
        START Condition

SCL  ────────────────┐
                     │
                     │
SDA  ────────────┐   │
                 └───┘
```

**Explanation:**

- Initially, SDA and SCL are HIGH.
- The master pulls SDA LOW.
- SCL remains HIGH during this transition.
- This indicates the beginning of an I2C transaction.

### 8.2 STOP Condition

A STOP condition occurs when SDA transitions from LOW to HIGH while SCL remains HIGH.

```text
         STOP Condition

SCL  ────────────────┐
                     │
                     │
SDA  ────────┐       │
             └───────┘
```

**Explanation:**

- SDA is initially LOW.
- SCL is HIGH.
- The master releases SDA.
- The pull-up resistor brings SDA HIGH.
- This indicates the end of the I2C transaction.

### 8.3 START and STOP Signal Representation

```text
                 START                      STOP

SCL  ────────────────┐                 ┌──────────────
                     │                 │
                     │                 │
SDA  ────────────┐   │          ───────┐
                 └───┘                └──────────────
```

The important condition is that SDA changes its logic level while SCL is HIGH.

During normal data transmission, SDA must remain stable while SCL is HIGH.

### 8.4 Repeated START Condition

A Repeated START (Sr) is generated when the master starts another transaction without generating a STOP condition first.

It is useful when the master needs to change the direction of communication or access another register of the same slave without releasing the bus.

**Example: Reading a Register from an I2C Sensor**

1. Master generates START.
2. Master sends the slave address with Write bit.
3. Slave acknowledges.
4. Master sends the register address.
5. Slave acknowledges.
6. Master generates Repeated START.
7. Master sends the slave address with Read bit.
8. Slave acknowledges.
9. Slave transmits register data.
10. Master sends NACK after the final byte.
11. Master generates STOP.

```text
START
  |
  v
Slave Address + W
  |
  v
 ACK
  |
  v
Register Address
  |
  v
 ACK
  |
  v
Repeated START
  |
  v
Slave Address + R
  |
  v
 ACK
  |
  v
Data from Slave
  |
  v
NACK
  |
  v
STOP
```

A Repeated START is also called a Restart condition.

---

## 9. I2C STOP Condition Timing

The I2C specification defines timing parameters to ensure correct communication.

One important parameter is the STOP condition setup time, represented by `tSU;STO`.

It specifies the minimum time between the rising edge of SCL and the rising edge of SDA during a STOP condition.

### 9.1 STOP Condition Timing Representation

```text
                STOP Condition

SCL  _____________/‾‾‾‾‾‾‾‾‾‾‾‾‾
                 |
                 |<-- tSU;STO -->|
                 |
SDA  ____________|______________/‾‾‾‾‾
```

The master must satisfy the specified minimum STOP setup time for the selected I2C speed mode.

### 9.2 Important Timing Parameters

| Parameter | Meaning                                         |
| --------- | ----------------------------------------------- |
| `tHD;STA` | START condition hold time                       |
| `tSU;STA` | Repeated START condition setup time             |
| `tSU;STO` | STOP condition setup time                       |
| `tBUF`    | Bus free time between STOP and START conditions |
| `tLOW`    | LOW period of the SCL clock                     |
| `tHIGH`   | HIGH period of the SCL clock                    |
| `tR`      | Rise time of SDA and SCL                        |
| `tF`      | Fall time of SDA and SCL                        |
| `tSU;DAT` | Data setup time                                 |
| `tHD;DAT` | Data hold time                                  |

The actual minimum and maximum values depend on the selected I2C speed mode.

**Important:** I2C timing must satisfy the applicable specification and the limitations of all devices connected to the bus.

---

## 10. ACK and NACK

I2C uses acknowledgement bits to indicate whether a transmitted byte was successfully acknowledged by the receiver.

Each byte is followed by a ninth clock pulse.

During this clock pulse, the receiver controls SDA.

### 10.1 ACK – Acknowledge

ACK indicates that the receiver has acknowledged the transmitted byte.

The receiver pulls SDA LOW during the ninth clock pulse.

```text
Data Bits                     ACK
D7 D6 D5 D4 D3 D2 D1 D0       ACK
 |  |  |  |  |  |  |  |         |
 └──────── 8 Bits ────────┘      |
                                 |
                             SDA = LOW
```

### 10.2 NACK – Not Acknowledge

NACK indicates that the receiver has not acknowledged the transmitted byte.

The receiver leaves SDA HIGH during the ninth clock pulse.

Possible reasons include:

- No device responds to the transmitted address.
- The receiver cannot accept more data.
- The receiver has completed the required data transfer.
- The addressed device is not available.

```text
Data Bits                     NACK
D7 D6 D5 D4 D3 D2 D1 D0       NACK
 |  |  |  |  |  |  |  |         |
 └──────── 8 Bits ────────┘      |
                                 |
                             SDA = HIGH
```

### 10.3 ACK/NACK Comparison

| Parameter       | ACK               | NACK                  |
| --------------- | ----------------- | --------------------- |
| SDA State       | LOW               | HIGH                  |
| Meaning         | Byte acknowledged | Byte not acknowledged |
| Receiver Action | Pulls SDA LOW     | Releases SDA          |
| Clock Pulse     | Ninth clock pulse | Ninth clock pulse     |

**Important:** During a master read operation, the master normally sends NACK after receiving the final byte to indicate that it does not want any more data.

---

## 11. Data Validity in I2C

I2C defines specific timing rules to ensure that data is sampled correctly.

The most important rule is:

**SDA must remain stable while SCL is HIGH during normal data transmission.**

Data transitions are normally allowed while SCL is LOW.

### 11.1 Data Validity Representation

```text
             Data Validity

SCL  ________/‾‾‾‾‾‾‾\________/‾‾‾‾‾‾‾\____

SDA  ________DATA 1___________DATA 2________
             <----->          <----->
            Stable           Stable
```

### 11.2 Explanation

- When SCL is LOW, the transmitter can change SDA to prepare the next bit.
- When SCL becomes HIGH, SDA must remain stable.
- The receiver samples the data while SCL is HIGH.
- The next data transition occurs during the following LOW period.

### 11.3 Exceptions

START and STOP conditions are exceptions to the normal data-validity rule.

- START: SDA changes from HIGH to LOW while SCL is HIGH.
- STOP: SDA changes from LOW to HIGH while SCL is HIGH.

---

## 12. Additional I2C Bus Features

### 12.1 Clock Stretching

Clock stretching allows a slave device to delay the master by holding SCL LOW.

A slave may use clock stretching when it needs additional time to process received data or prepare the next byte.

**Working:**

1. The master releases SCL.
2. The slave holds SCL LOW.
3. The master waits.
4. The slave releases SCL.
5. The pull-up resistor brings SCL HIGH.
6. Communication continues.

```text
Master releases SCL
         |
         v
Slave holds SCL LOW
         |
         v
Master waits
         |
         v
Slave releases SCL
         |
         v
SCL becomes HIGH
         |
         v
Communication continues
```

The master must be able to detect the actual SCL level, not just assume that releasing the line immediately makes it HIGH.

### 12.2 Arbitration

I2C supports multi-master communication.

When two masters attempt to transmit simultaneously, arbitration determines which master retains control of the bus.

Because I2C uses open-drain signaling:

- A master transmitting logic LOW actively pulls SDA LOW.
- A master transmitting logic HIGH releases SDA.
- If a master releases SDA but reads LOW, another device is controlling the line LOW.
- That master loses arbitration and stops transmitting.

A master that loses arbitration must wait before attempting another transaction.

### 12.3 Clock Synchronization

When multiple masters are connected to the same bus, their clock signals may not have exactly the same timing.

I2C provides a clock synchronization mechanism.

Because SCL is open-drain:

- Any master can pull SCL LOW.
- The LOW period continues until all masters release SCL.
- The HIGH period begins when the line is released by all devices.

This allows multiple masters to synchronize their clock signals.

---

## 13. I2C Driver Development Requirements

A reusable I2C driver should separate hardware configuration from application-level communication.

The driver should provide APIs for initialization, deinitialization, communication control, data transmission, data reception, and status handling.

### 13.1 Main Driver Responsibilities

1. Enable and disable the I2C peripheral clock.
2. Configure the required GPIO pins.
3. Configure the I2C peripheral.
4. Select the communication speed.
5. Configure the device address.
6. Generate START and STOP conditions.
7. Transmit slave addresses.
8. Transmit and receive data.
9. Handle ACK and NACK.
10. Monitor peripheral status flags.
11. Detect communication errors.
12. Support blocking, interrupt, or DMA-based communication as required.

### 13.2 Driver Configuration Structure

A reusable driver can use a configuration structure to allow the application to select the required I2C settings.

Example conceptual structure:

```c
typedef struct
{
    uint32_t I2C_SCLSpeed;
    uint8_t  I2C_DeviceAddress;
    uint8_t  I2C_ACKControl;
    uint8_t  I2C_AddressingMode;
    uint8_t  I2C_FMDutyCycle;

} I2C_Config_t;
```

The exact members depend on the target MCU and the features supported by its I2C peripheral.

### 13.3 Configurable Parameters

| Parameter        | Purpose                                                                 |
| ---------------- | ----------------------------------------------------------------------- |
| I2C Clock Speed  | Selects the communication speed.                                        |
| Device Address   | Configures the local address when the MCU operates as a slave.          |
| ACK Control      | Enables or disables acknowledgement behavior where supported.           |
| Addressing Mode  | Selects 7-bit or 10-bit addressing.                                     |
| Duty Cycle       | Configures the clock duty cycle in supported Fast Mode implementations. |
| General Call     | Controls response to the general-call address, where supported.         |
| Clock Stretching | Controls clock-stretching behavior where supported.                     |
| Dual Addressing  | Enables a second slave address where supported.                         |
| Analog Filter    | Configures analog noise filtering where supported.                      |
| Digital Filter   | Configures digital noise filtering where supported.                     |

**Note:** Some configuration options are specific to the MCU peripheral. Not every I2C controller supports every option.

### 13.4 User-Configurable Items

The application should be able to configure the following parameters without modifying the internal driver implementation:

- I2C peripheral instance (I2C1, I2C2, etc.).
- SCL and SDA GPIO pins.
- GPIO alternate-function selection.
- Communication speed.
- Slave address.
- Addressing mode.
- ACK configuration.
- Fast Mode duty cycle, where applicable.

The driver should validate configuration values before initializing the peripheral.

### 13.5 Separation Between Driver and Application

A good driver design separates responsibilities:

**Application Layer:**

- Selects the I2C peripheral.
- Provides the slave address.
- Provides the data buffer.
- Specifies the number of bytes.
- Initiates read or write operations.
- Handles the returned status.

**I2C Driver Layer:**

- Configures the peripheral.
- Generates START and STOP conditions.
- Handles address transmission.
- Transfers data.
- Monitors status flags.
- Handles ACK/NACK and communication errors.

This separation makes the driver reusable across different embedded applications.

---

## 14. Summary

| Concept               | Key Point                                                            |
| --------------------- | -------------------------------------------------------------------- |
| I2C                   | Synchronous, serial, two-wire communication protocol                 |
| SDA                   | Bidirectional serial data line                                       |
| SCL                   | Serial clock line                                                    |
| Open-Drain            | Devices pull the bus LOW or release it                               |
| Pull-Up Resistor      | Establishes the HIGH state                                           |
| Addressing            | Selects the required slave device                                    |
| START                 | SDA transitions HIGH to LOW while SCL is HIGH                        |
| STOP                  | SDA transitions LOW to HIGH while SCL is HIGH                        |
| Repeated START        | Starts another transaction without releasing the bus                 |
| ACK                   | Receiver pulls SDA LOW                                               |
| NACK                  | Receiver leaves SDA HIGH                                             |
| Data Validity         | SDA remains stable while SCL is HIGH during normal data transmission |
| Clock Stretching      | Slave holds SCL LOW to delay the master                              |
| Arbitration           | Determines which master controls a multi-master bus                  |
| Clock Synchronization | Synchronizes SCL signals between multiple masters                    |

## 15. References

- NXP – I2C-bus specification and user manual.
- STM32F446 Reference Manual – I2C peripheral chapter.
- STM32F446 Datasheet – GPIO alternate-function mapping and electrical characteristics.
- STM32 HAL/LL documentation – I2C peripheral configuration and API reference.
