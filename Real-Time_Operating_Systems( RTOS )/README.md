# 04. Real-Time Operating Systems (RTOS)

## Overview

This section focuses on understanding Real-Time Operating Systems and their role in developing structured, responsive and multitasking embedded applications.

As embedded applications become more complex, executing every operation inside a single main loop becomes difficult to manage.

An RTOS provides mechanisms to divide application functionality into independent tasks and manage their execution according to scheduling policies and priorities.

The primary objective of this section is to understand real-time operating system concepts and apply them to microcontroller-based embedded applications.

## Learning Roadmap

### 1. RTOS Fundamentals

- Introduction to Real-Time Operating Systems.
- Bare-metal programming vs RTOS-based programming.
- Real-time system characteristics.
- Deterministic execution.
- Hard, soft and firm real-time systems.
- RTOS kernel architecture.
- Task scheduling and context switching.

### 2. Task Management

- Task creation and deletion.
- Task states and state transitions.
- Task priorities.
- Preemptive and cooperative scheduling.
- Round-robin scheduling.
- Stack management.
- Task delays and periodic execution.

### 3. Inter-Task Communication

- Queues.
- Semaphores.
- Mutexes.
- Event groups.
- Task notifications.
- Shared resource management.

### 4. Synchronization and Resource Management

- Race conditions.
- Critical sections.
- Interrupt synchronization.
- Priority inversion.
- Deadlocks.
- Resource sharing and protection.

### 5. FreeRTOS Development

Practical implementation of RTOS concepts using FreeRTOS on STM32 microcontrollers.

- FreeRTOS kernel configuration.
- Task implementation.
- Scheduler configuration.
- Queue-based communication.
- Semaphore and mutex implementation.
- Interrupt integration.
- RTOS debugging and performance analysis.

## Learning Objectives

- Understand how an RTOS manages CPU execution.
- Understand task scheduling and context switching.
- Develop multitasking embedded applications.
- Implement communication between independent tasks.
- Manage shared resources safely.
- Understand interrupt and task synchronization.
- Develop structured firmware for complex embedded applications.

## Practical Approach

The concepts will be implemented on STM32 microcontrollers using FreeRTOS.

Practical exercises will focus on converting traditional bare-metal applications into multitasking applications and understanding the benefits and trade-offs of RTOS-based firmware architecture.

# Some links for more detailed info
https://www.freertos.org/Documentation/02-Kernel/03-Supported-devices/02-Customization

## Goal

Develop the ability to design and implement real-time embedded applications using task scheduling, synchronization, inter-task communication and efficient resource management.
