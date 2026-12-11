# 01. Embedded C & STM32F446RE

## Overview

This section focuses on building a strong foundation in Embedded C programming and understanding the internal architecture of STM32 microcontrollers.

The objective is to understand both the software and hardware aspects of embedded systems — from how C programs interact with memory to how a microcontroller executes instructions and communicates with its internal peripherals.

The learning process begins with core C programming concepts and gradually moves towards low-level programming, memory-mapped register access, microcontroller architecture and hardware debugging.

Practical implementation is performed using the STM32F446RE microcontroller and NUCLEO-F446RE development board.

## Development Environment

- **Microcontroller:** STM32F446RE (ARM Cortex-M4)
- **Development Board:** NUCLEO-F446RE
- **IDE:** STM32CubeIDE
- **Programming Language:** Embedded C
- **Debugger:** ST-LINK
- **Documentation:** STM32F446RE Datasheet and Reference Manual

## 1. Embedded C Programming

Understanding C programming concepts with a focus on their application in resource-constrained embedded systems.

### Topics Covered

- C programming fundamentals and data types.
- Variables, operators and control structures.
- Pointers and pointer arithmetic.
- Arrays, strings and array-to-pointer decay.
- Structures, unions and enumerations.
- Bitwise operations and bit manipulation.
- Memory layout and memory management.
- Storage classes and variable scope.
- `const`, `volatile` and `static` keywords.
- Preprocessor directives and macros.
- Function pointers and callbacks.
- C runtime and standard library concepts.

### Learning Objectives

- Understand how data is represented and stored in memory.
- Develop strong pointer-handling skills.
- Understand memory access and manipulation.
- Perform bit-level operations on hardware registers.
- Write modular, reusable and efficient C programs.
- Apply C programming concepts in low-level firmware development.

## 2. STM32F446RE — Microcontroller Fundamentals

Understanding the STM32 microcontroller architecture and its internal hardware organization.

The focus is on moving beyond high-level programming and learning how the processor, memory, buses and peripherals interact internally.

### Topics Covered

- STM32 microcontroller architecture.
- ARM Cortex-M4 processor fundamentals.
- Memory organization and memory mapping.
- Flash, SRAM and peripheral memory regions.
- AHB and APB bus architecture.
- Peripheral base addresses and register offsets.
- Memory-mapped register access.
- Register-level programming.
- Reset and Clock Control (RCC).
- GPIO register configuration.
- Interrupt architecture and NVIC fundamentals.
- Vector table and interrupt handling.
- Embedded debugging techniques.
- ITM debugging and printf-style debugging.
- Compilation, linking and the embedded build process.

### Learning Objectives

- Understand the internal architecture of STM32 microcontrollers.
- Understand memory-mapped peripheral registers.
- Calculate register addresses using base addresses and offsets.
- Configure MCU peripherals through direct register access.
- Understand processor-to-peripheral communication.
- Develop practical debugging skills using STM32CubeIDE and ST-LINK.

## 3. Practical Implementation

The concepts are reinforced through hands-on programming and debugging using the STM32F446RE development board.

Practical work includes:

- GPIO configuration through direct register access.
- LED interfacing and GPIO output control.
- Push-button input configuration.
- External interrupt configuration using EXTI.
- NVIC interrupt configuration and handling.
- Clock configuration and register manipulation.
- ITM-based debugging.
- Peripheral register inspection using the debugger.

## 4. Learning Approach

Each topic is approached through three stages:

**1. Conceptual Understanding**

Understanding the underlying C programming concepts, processor architecture and hardware behavior.

**2. Register-Level Implementation**

Writing Embedded C programs and directly configuring microcontroller registers instead of relying entirely on high-level libraries.

**3. Hardware Verification and Debugging**

Testing implementations on actual hardware, inspecting registers, analyzing program execution and debugging unexpected behavior.

## 5. Learning Objectives & Future Direction

The primary objective is to develop a strong foundation in both Embedded C programming and microcontroller architecture.

This foundation will be used for further development in:

- Bare-metal firmware development.
- Peripheral driver development.
- Interrupt-driven programming.
- Real-Time Operating Systems (RTOS).
- Embedded Linux.
- Hardware-software integration.

## Goal

Develop a deep understanding of how C programming interacts with microcontroller hardware and build the foundation required for developing efficient, modular and reliable embedded firmware.
