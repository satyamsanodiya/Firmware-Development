# RTOS Fundamentals

## 1. Introduction to Real-Time Applications (RTAs)

### 1.1 What is a Real-Time Application?

A **Real-Time Application (RTA)** is a software system in which the correctness of its operation depends on two factors:

1. **Logical correctness:** The system must produce the correct output.
2. **Timing correctness:** The system must produce that output within the specified time constraint.

In a real-time system, producing the correct result too late can be considered a system failure.

**Example: Automotive Airbag System**

An airbag controller must detect a collision, process sensor information, and activate the airbag within a specified time.

Even if the collision is detected correctly, activating the airbag too late can result in system failure.

### 1.2 Working of a Real-Time Application

A typical real-time application follows this sequence:

1. **Event or Input:** A sensor, interrupt, timer, or external event generates input.
2. **Data Acquisition:** The system reads the input.
3. **Processing:** The processor executes the required algorithm.
4. **Decision-Making:** The software determines the appropriate response.
5. **Output Generation:** The system activates an actuator, sends data, or performs another action.
6. **Deadline:** The complete operation must finish within its specified time limit.

**Example: Motor-Control Application**

- A timer generates a periodic event.
- The ADC samples motor current.
- The processor calculates the required control action.
- The PWM duty cycle is updated.
- The complete control operation must finish before the next control cycle.

### 1.3 Characteristics of Real-Time Applications

| Characteristic | Explanation |
|---|---|
| Time Constraints | Operations must complete within specified deadlines. |
| Predictability | Execution and response times should be predictable. |
| Determinism | The system should respond consistently under defined operating conditions. |
| Reliability | The system must operate correctly under expected conditions. |
| Responsiveness | Important events must receive timely responses. |
| Concurrency | Multiple activities may need to make progress during the same period. |
| Resource Constraints | Embedded systems often have limited CPU, RAM, and storage. |
| Event-Driven Operation | Activities are frequently triggered by external or internal events. |

**Important:** Real-time does not necessarily mean extremely fast. It means meeting the required timing constraints consistently.

---

## 2. Types of Real-Time Applications

Real-time applications are commonly classified into three categories.

### 2.1 Hard Real-Time Systems

In a **Hard Real-Time System**, missing a critical deadline is considered a system failure.

The system must guarantee that critical operations complete within their specified deadlines.

**Examples:**
- Airbag deployment systems.
- Aircraft flight-control systems.
- Critical industrial safety controllers.
- Certain medical-device control functions.

**Characteristics:**
- Strict deadlines.
- Predictable response time.
- Missing a critical deadline can have serious consequences.
- Worst-case execution time and worst-case response time are important design considerations.

### 2.2 Soft Real-Time Systems

In a **Soft Real-Time System**, missing a deadline reduces the quality of service but does not necessarily cause complete system failure.

**Examples:**
- Video streaming.
- Audio playback.
- Video conferencing.
- Non-critical multimedia processing.

For example, if a video frame is displayed late, the user may notice a delay or frame drop. However, the entire application does not necessarily fail.

### 2.3 Firm Real-Time Systems

In a **Firm Real-Time System**, individual results have deadlines. A result delivered after its deadline is considered useless and can be discarded.

An occasional missed deadline may be tolerated, provided the system's overall requirements are still satisfied.

**Example:** A real-time monitoring system may need to process each measurement within a fixed time. A late measurement may be discarded because newer data is already available.

### 2.4 Comparison of Real-Time Systems

| Parameter | Hard Real-Time | Firm Real-Time | Soft Real-Time |
|---|---|---|---|
| Deadline | Strict | Strict for useful results | Important |
| Late Result | System failure or unacceptable outcome | Useless result | Reduced quality |
| Deadline Miss Tolerance | Essentially zero for critical tasks | Some misses may be tolerated | Occasional misses tolerated |
| Example | Airbag control | Time-sensitive monitoring | Video streaming |

---

## 3. General-Purpose Operating System (GPOS) vs RTOS

### 3.1 What is a GPOS?

A **General-Purpose Operating System (GPOS)** is designed to support a wide range of applications and provide good overall system performance.

Examples:
- Windows.
- Linux.
- macOS.

A GPOS generally focuses on usability, resource sharing, fairness, and overall throughput.

### 3.2 What is an RTOS?

A **Real-Time Operating System (RTOS)** is designed to manage application tasks and system resources while providing predictable timing behavior.

It helps applications meet real-time requirements through mechanisms such as:

- Priority-based scheduling.
- Preemptive multitasking.
- Task synchronization.
- Inter-task communication.
- Timer management.
- Interrupt handling support.

Examples:
- FreeRTOS.
- Zephyr.
- ThreadX.
- VxWorks.
- QNX.

### 3.3 RTOS vs GPOS

| Parameter | GPOS | RTOS |
|---|---|---|
| Main Objective | General-purpose performance and usability | Predictable response and deadline management |
| Task Scheduling | May use fairness-oriented scheduling | Commonly uses priority-based scheduling |
| Predictability | Timing may vary considerably | Designed for predictable timing |
| Scheduling Latency | Can be variable | Designed to be bounded and predictable |
| Interrupt Latency | Depends on kernel and system configuration | Designed for low and predictable latency |
| Throughput | Often optimized for high overall throughput | May sacrifice throughput for predictable response |
| Context Switching | Depends on OS architecture and workload | Designed to provide efficient task switching |
| Priority Handling | Scheduling policies vary | Explicit task priorities are commonly used |
| Typical Application | Desktop, server, general computing | Embedded control and time-sensitive applications |

**Important:** An RTOS is not automatically faster than a GPOS. Its primary advantage is predictable timing, not necessarily maximum execution speed.

Linux can also be configured for real-time operation using real-time scheduling and kernel configurations. The distinction is based on design goals and timing guarantees, not simply the operating system's name.

---

## 4. Important Timing Concepts in RTOS

### 4.1 Interrupt Latency

**Interrupt latency** is the time between the occurrence of an interrupt event and the beginning of execution of its corresponding Interrupt Service Routine (ISR).

**Example:**

A timer generates an interrupt. The time taken by the processor to start executing the timer ISR is the interrupt latency.

Factors affecting interrupt latency include:

- Interrupt masking.
- Higher-priority interrupts.
- Processor state.
- Critical sections.
- Hardware exception-entry behavior.

### 4.2 Scheduling Latency

**Scheduling latency** is the time between a task becoming ready to execute and the scheduler allowing it to run.

**Example:**

Suppose Task A is waiting for a semaphore. An ISR releases that semaphore, making Task A ready.

The time between Task A becoming ready and Task A actually starting execution is its scheduling delay.

It depends on factors such as:

- Currently running task priority.
- Scheduler behavior.
- Critical sections.
- Interrupt activity.
- Higher-priority ready tasks.

### 4.3 Context Switching

A **context switch** is the process of saving the execution state of one task and restoring the execution state of another task.

The context generally includes:

- CPU registers.
- Stack pointer.
- Program execution state.
- Other processor state required to resume the task.

**Example:**

Suppose Task A is running and a higher-priority Task B becomes ready.

The RTOS may:

1. Save Task A's context.
2. Select Task B.
3. Restore Task B's context.
4. Start or resume Task B.

This process is called context switching.

Context switching consumes CPU time. Excessive context switching can reduce system efficiency.

### 4.4 Interrupt Latency vs Scheduling Latency

| Interrupt Latency | Scheduling Latency |
|---|---|
| Time until ISR execution begins | Time until a ready task begins execution |
| Related to interrupt handling | Related to task scheduling |
| Measured from interrupt occurrence | Measured from task becoming ready |
| Affects interrupt responsiveness | Affects task responsiveness |

### 4.5 Throughput

**Throughput** represents the amount of work completed by a system within a given period.

For example, if a communication system processes 1,000 packets per second, its throughput is 1,000 packets/second.

A GPOS may optimize total throughput, whereas an RTOS must also consider whether individual time-critical operations meet their deadlines.

### 4.6 Determinism and Predictability

**Determinism:** Under defined operating conditions, the system produces predictable behavior for a given input and system state.

**Predictability:** The system's timing behavior can be analyzed and bounded sufficiently to determine whether deadlines can be met.

A system with low average latency but occasional large delays may be unsuitable for a hard real-time application.

For real-time design, worst-case timing is generally more important than average timing.

---

## 5. Multitasking and Multicore Processing

### 5.1 What is Multitasking?

**Multitasking** is the ability of an operating system to manage multiple tasks and allow them to make progress.

An embedded controller may need to perform several activities:

- Read sensor data.
- Update a display.
- Communicate through UART.
- Control a motor.
- Monitor system faults.

Instead of implementing all activities in one large sequential program, they can be divided into separate tasks.

The RTOS scheduler determines which task executes at a particular time.

### 5.2 Multitasking on a Single-Core Processor

A single-core processor executes only one instruction stream at a time.

The RTOS creates the appearance of concurrent execution by switching between tasks.

```text
Time  ──────────────────────────────────────>

Task A:  A A A A       A A A A
Task B:          B B B       B B
Task C:                C C
```

The processor rapidly switches between tasks according to scheduling requirements.

This is concurrency through time-sharing.

### 5.3 What is Multicore Processing?

A multicore processor contains multiple CPU cores.

Each core can execute a separate instruction stream.

For example:

- Core 0 executes Task A.
- Core 1 executes Task B.
- Core 2 executes Task C.

This enables true parallel execution.

### 5.4 Multitasking vs Multicore

| Multitasking | Multicore |
|---|---|
| Multiple tasks are managed by the OS | Multiple CPU cores are available |
| Can work on a single-core processor | Requires a multicore processor |
| Tasks share CPU execution time on one core | Different cores can execute tasks simultaneously |
| Provides concurrency | Can provide parallelism |

**STM32F446RE:** The STM32F446RE uses a single ARM Cortex-M4 core. Therefore, FreeRTOS multitasking on this MCU is achieved through task scheduling and context switching, not by executing multiple tasks simultaneously on separate cores.

---

## 6. RTOS Kernel

### 6.1 What is an RTOS Kernel?

The **RTOS kernel** is the central software component responsible for managing tasks and coordinating system resources.

It provides the fundamental mechanisms required for multitasking and real-time operation.

In FreeRTOS, the kernel manages tasks, scheduling, synchronization, and communication mechanisms.

### 6.2 Major Responsibilities of an RTOS Kernel

1. **Task Management:** Creates, deletes, and manages tasks.
2. **Task Scheduling:** Selects which ready task should execute.
3. **Context Switching:** Switches processor execution between tasks.
4. **Synchronization:** Coordinates access to shared resources.
5. **Inter-Task Communication:** Allows tasks to exchange information.
6. **Time Management:** Provides delays, timers, and tick management.
7. **Resource Management:** Helps coordinate shared system resources.

### 6.3 Characteristics of an RTOS Kernel

| Characteristic | Explanation |
|---|---|
| Priority-Based Scheduling | Tasks can be assigned different priorities. |
| Preemptive Scheduling | A higher-priority ready task can interrupt a lower-priority running task. |
| Multitasking | Multiple tasks can be managed by the kernel. |
| Synchronization | Mechanisms such as mutexes and semaphores coordinate tasks. |
| Inter-Task Communication | Queues and other mechanisms allow data exchange. |
| Time Management | Provides tick counts, delays, and software timers. |
| Small Footprint | Many embedded RTOS kernels are designed for resource-constrained systems. |
| Configurability | Unused kernel features can often be excluded to reduce resource usage. |

### 6.4 Kernel vs Operating System

The kernel is the central component of an operating system, but an operating system can include additional components such as:

- Device drivers.
- File systems.
- Network stacks.
- Shells.
- Middleware.
- Application interfaces.

In a small embedded RTOS, the kernel and supporting components may form a relatively compact software environment.

---

## 7. Introduction to FreeRTOS

### 7.1 What is FreeRTOS?

**FreeRTOS** is a lightweight, open-source real-time operating system kernel designed for embedded systems and microcontrollers.

It provides facilities for:

- Task creation and management.
- Priority-based scheduling.
- Task synchronization.
- Queues.
- Semaphores.
- Mutexes.
- Software timers.

It is commonly used in microcontrollers such as STM32, ESP32, and other embedded platforms.

### 7.2 Why Use FreeRTOS?

Consider an embedded application with the following requirements:

1. Read temperature from a sensor.
2. Send sensor data over UART.
3. Control a motor using PWM.
4. Monitor fault conditions.

Without an RTOS, these operations may be implemented in a single superloop:

```c
int main(void)
{
    while (1)
    {
        Read_Temperature();
        Send_UART_Data();
        Control_Motor();
        Check_Faults();
    }
}
```

This approach can become difficult to manage when operations have different timing requirements.

With FreeRTOS, the application can be divided into independent tasks:

```text
                 FreeRTOS Scheduler
                         |
          ┌──────────────┼──────────────┐
          |              |              |
     Sensor Task     UART Task      Motor Task
          |              |              |
     Read Sensor     Send Data      Update PWM
```

Each task can have its own priority, timing requirements, and execution logic.

**Important:** Using an RTOS does not automatically make an application real-time. Tasks, priorities, execution times, interrupt behavior, and resource sharing must still be designed correctly.

---

## 8. Integrating FreeRTOS into an STM32 Project

There are two common approaches to using FreeRTOS in an STM32 project.

### 8.1 Method 1: Native FreeRTOS API Integration

In this approach, the application directly uses the FreeRTOS API.

Typical integration steps:

1. Create an STM32 project.
2. Configure the required peripherals.
3. Add the FreeRTOS kernel source files.
4. Add the required include directories.
5. Configure FreeRTOS settings in `FreeRTOSConfig.h`.
6. Configure the processor-specific port files.
7. Include the required FreeRTOS headers.
8. Create tasks and start the scheduler.

Common FreeRTOS headers:

```c
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
```

Typical native API functions:

```c
xTaskCreate();
vTaskDelay();
vTaskStartScheduler();
vTaskDelete();
```

**Advantages:**
- Direct access to native FreeRTOS functionality.
- Uses the API documented by FreeRTOS.
- Provides direct exposure to kernel mechanisms.

### 8.2 Method 2: STM32CubeMX with CMSIS-RTOS v2 Interface

In this approach, FreeRTOS is integrated through STM32CubeMX, with the CMSIS-RTOS v2 interface selected.

Typical integration steps:

1. Create an STM32 project in STM32CubeMX.
2. Configure the MCU clock and peripherals.
3. Open the Middleware section.
4. Enable FreeRTOS.
5. Select the CMSIS_V2 interface where available.
6. Configure task attributes and other RTOS settings.
7. Generate the project.
8. Use the generated CMSIS-RTOS v2 APIs in the application.

Common CMSIS-RTOS v2 functions:

```c
osThreadNew();
osThreadGetId();
osThreadYield();
osDelay();
osKernelStart();
```

**Advantages:**
- Easier integration with STM32CubeMX.
- Provides a standardized RTOS API.
- Can improve portability of application-level code across different CMSIS-RTOS-compliant kernels.

### 8.3 Native FreeRTOS API vs CMSIS-RTOS v2 API

| Parameter | Native FreeRTOS API | CMSIS-RTOS v2 API |
|---|---|---|
| API Provider | FreeRTOS | Arm CMSIS |
| Purpose | Direct FreeRTOS functionality | Standardized RTOS interface |
| Task Creation | `xTaskCreate()` | `osThreadNew()` |
| Delay | `vTaskDelay()` | `osDelay()` |
| Portability | Mainly FreeRTOS-based | Designed to support different compliant RTOS implementations |
| Abstraction | No CMSIS-RTOS wrapper required | Uses an RTOS abstraction layer |
| FreeRTOS-Specific Features | Direct access | May require native FreeRTOS APIs |

**Important distinction:** CMSIS-RTOS v2 is not another RTOS kernel. It is a standardized API that provides an interface to an RTOS implementation.

When CMSIS-RTOS v2 is configured over FreeRTOS, the FreeRTOS kernel still performs the actual scheduling and task management.

---

## 9. CMSIS and STM32 Software Architecture

The STM32 software architecture consists of multiple layers. Each layer provides specific functionality and communicates with other layers through APIs.

Understanding these layers helps distinguish application logic, peripheral control, processor support, and RTOS functionality.

### 9.1 What is CMSIS?

**CMSIS (Common Microcontroller Software Interface Standard)** is a standardized software framework developed by Arm to improve consistency and portability across Cortex-M microcontrollers.

CMSIS provides several components, including:

- CMSIS-Core.
- CMSIS-RTOS.
- CMSIS-Driver.
- CMSIS-DSP.
- CMSIS-NN.

For RTOS development, CMSIS-Core and CMSIS-RTOS are particularly important.

### 9.2 Application Layer

The Application Layer is the topmost layer of the software architecture.

It contains the actual application logic developed for the product.

Examples:

- Motor-control algorithms.
- Temperature-monitoring applications.
- Communication protocols.
- Battery-management logic.
- Sensor data processing.

The application interacts with lower software layers through APIs.

Example of a HAL API call:

```c
HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_SET);
```

Example of a CMSIS-RTOS API call:

```c
osThreadNew(MyTask, NULL, &TaskAttributes);
```

The application determines what the system should do, while lower layers provide the required services.

### 9.3 CMSIS-RTOS v2 Layer

CMSIS-RTOS v2 provides a standardized interface between the application and the underlying RTOS kernel.

It defines APIs for operations such as:

- Thread management.
- Mutexes.
- Semaphores.
- Message queues.
- Timers.
- Memory pools.
- Event flags.

Example:

```c
osThreadNew(MyTask, NULL, NULL);
```

The application calls the CMSIS-RTOS API. The corresponding implementation maps that request to the underlying RTOS.

In this architecture, the underlying kernel is FreeRTOS.

**CMSIS-RTOS v2 is the interface; FreeRTOS is the kernel.**

### 9.4 RTOS Layer – FreeRTOS

The FreeRTOS layer performs the actual kernel operations.

Its responsibilities include:

- Creating and managing tasks.
- Selecting the next task to run.
- Maintaining task states.
- Managing task priorities.
- Performing context switching.
- Providing synchronization and communication mechanisms.

For example, when the application creates a thread using CMSIS-RTOS v2, the CMSIS implementation translates the request into the corresponding FreeRTOS operation.

The FreeRTOS scheduler then manages task execution.

### 9.5 STM32Cube HAL Layer

**HAL (Hardware Abstraction Layer)** provides a high-level interface for controlling STM32 peripherals.

Examples include:

- GPIO.
- UART.
- SPI.
- I2C.
- ADC.
- Timers.
- DMA.

Example:

```c
HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_SET);
```

The HAL function handles many hardware-specific register operations internally.

Instead of directly configuring GPIO registers, the application can use the HAL API.

**HAL and FreeRTOS have different responsibilities:**

- HAL provides peripheral-control functions.
- FreeRTOS provides task scheduling and kernel services.

Both can be used together in the same application.

### 9.6 CMSIS-Core Layer

CMSIS-Core provides standardized access to the processor core and its system-level features.

It provides definitions and functions for components such as:

- NVIC (Nested Vectored Interrupt Controller).
- SysTick.
- SCB (System Control Block).
- Core registers.
- Processor exceptions.
- Interrupt control.

Example:

```c
NVIC_EnableIRQ(USART2_IRQn);
```

CMSIS-Core provides the processor-level interface used by software to configure core-related functionality.

**CMSIS-Core is not an RTOS kernel.** It provides processor-core support.

### 9.7 Hardware Layer – STM32 MCU

The hardware layer represents the actual microcontroller hardware.

An STM32 MCU contains:

**Processor Core:**
- ARM Cortex-M processor.
- CPU registers.
- NVIC.
- SysTick.
- Optional FPU, depending on the MCU.

**Peripherals:**
- GPIO.
- ADC.
- Timers.
- UART.
- SPI.
- I2C.
- DMA.
- Other hardware modules.

The software layers ultimately interact with these hardware resources.

### 9.8 Complete STM32 Software Architecture

```text
              APPLICATION LAYER
                      |
           ┌──────────┴──────────┐
           |                     |
      CMSIS-RTOS v2         STM32 HAL
           |                     |
           |                     |
       FreeRTOS Kernel       Peripheral APIs
           |                     |
           |                     |
           └──────────┬──────────┘
                      |
                  CMSIS-Core
                      |
                      |
                 STM32 MCU
                      |
          ┌───────────┼───────────┐
          |           |           |
         CPU        NVIC      Peripherals
       Cortex-M4               GPIO, ADC,
                               SPI, UART,
                               TIM, I2C
```

This is a conceptual representation. Actual dependencies and API paths vary according to the peripheral driver, RTOS port, and project configuration.

### 9.9 How Does an RTOS Use the Processor?

An RTOS must interact with the processor to perform task scheduling and context switching.

On a Cortex-M processor, important mechanisms include:

**SysTick:**

A system timer that can generate periodic interrupts. FreeRTOS commonly uses a timer interrupt to maintain its tick count and manage time-based operations.

**PendSV:**

A processor exception commonly used by the FreeRTOS Cortex-M port to perform context switching.

**SVC (Supervisor Call):**

An exception that can be used to request privileged services. Its use depends on the RTOS port and configuration.

These mechanisms connect the software kernel to the processor's exception-handling system.

---

## 10. CMSIS-RTOS Documentation – Generic RTOS Interface

The CMSIS-RTOS documentation describes CMSIS-RTOS as a generic RTOS interface for Arm Cortex-M processor-based devices.

It provides a standardized API for software components that require RTOS functionality.

### 10.1 Why is a Generic RTOS Interface Needed?

Consider an application developed using the native FreeRTOS API:

```c
xTaskCreate();
vTaskDelay();
```

If the application is moved to a different RTOS, these functions may not exist in the same form. Parts of the application may need to be rewritten.

CMSIS-RTOS reduces this dependency by providing standardized functions.

Example:

```c
osThreadNew();
osDelay();
```

A CMSIS-RTOS-compliant implementation maps these functions to its underlying RTOS kernel.

### 10.2 CMSIS-RTOS API Structure

The CMSIS-RTOS architecture consists of three major components:

**1. Application Code**

The application may contain:

- Main function.
- Threads.
- Interrupt handlers.

These components use CMSIS-RTOS APIs.

**2. CMSIS-RTOS API**

This provides:

- Object definitions.
- Object creation.
- Function-call translation.

For example, an application can define a thread using CMSIS-RTOS functions.

The CMSIS implementation translates the API request into the underlying kernel's operations.

**3. Real-Time Kernel**

The actual RTOS kernel performs:

- Scheduling.
- Context switching.
- Task management.
- Synchronization.
- Time management.

The kernel can be provided by a third-party RTOS implementation.

### 10.3 Benefits of CMSIS-RTOS

- Standardized API.
- Improved software portability.
- Reduced dependency on a specific RTOS implementation.
- Consistent API structure.
- Easier integration of reusable middleware.

**Important:** CMSIS-RTOS provides a common interface, not identical behavior or every feature of every RTOS. Vendor-specific functionality may still require native APIs.

---

## 11. Priority Inversion

### 11.1 What is Priority Inversion?

**Priority inversion** is a scheduling problem that occurs when a high-priority task is indirectly blocked by a lower-priority task.

Consider three tasks:

| Task | Priority |
|---|---|
| Task H | High |
| Task M | Medium |
| Task L | Low |

Suppose Task L owns a mutex that Task H needs.

### 11.2 How Does Priority Inversion Occur?

The sequence is:

1. Task L starts executing.
2. Task L acquires the mutex.
3. Task H becomes ready and preempts Task L.
4. Task H attempts to acquire the same mutex.
5. Task H becomes blocked because Task L owns it.
6. Task L becomes ready to execute again.
7. Task M becomes ready and preempts Task L.
8. Task L cannot execute to release the mutex.
9. Task H remains blocked even though it has the highest priority.

This is priority inversion.

### 11.3 Why is Priority Inversion a Problem?

The high-priority task is delayed by a lower-priority task.

This can cause:

- Missed deadlines.
- Unpredictable response times.
- Reduced system reliability.

### 11.4 Priority Inheritance

**Priority inheritance** is a technique for reducing priority inversion.

When a high-priority task blocks because a lower-priority task owns a mutex, the lower-priority task temporarily inherits the higher priority.

Using the previous example:

1. Task L owns the mutex.
2. Task H requests the mutex and becomes blocked.
3. Task L temporarily inherits Task H's priority.
4. Task M cannot preempt Task L merely because Task M has a higher priority than L's original priority.
5. Task L finishes its critical section and releases the mutex.
6. Task H acquires the mutex and resumes execution.
7. Task L returns to its original priority when appropriate.

This allows the mutex owner to finish its work sooner.

### 11.5 Other Techniques for Managing Priority Inversion

- **Priority Ceiling Protocol:** A resource is assigned a priority ceiling that helps prevent certain forms of priority inversion and deadlock.
- **Short Critical Sections:** Keep shared-resource access periods as short as possible.
- **Avoid Unnecessary Locking:** Do not hold a mutex while performing lengthy operations.
- **Use Suitable Synchronization Mechanisms:** Select mutexes, semaphores, queues, or critical sections according to the requirement.

**FreeRTOS Note:** FreeRTOS mutexes support a basic priority-inheritance mechanism. Binary semaphores do not provide the same priority-inheritance behavior.

---

## 12. Additional RTOS Fundamentals

The following concepts are important for understanding task execution and scheduling in greater detail.

| Topic | Description |
|---|---|
| Task | An independent execution unit managed by the RTOS. |
| Thread | A commonly used term for an execution unit similar to a task. |
| Task State | Represents the current condition of a task, such as Ready, Running, Blocked, or Suspended. |
| Task Priority | Determines the relative scheduling importance of a task. |
| Preemptive Scheduling | Allows a higher-priority ready task to preempt a lower-priority running task. |
| Cooperative Scheduling | Tasks voluntarily yield execution rather than being automatically preempted by the scheduler. |
| RTOS Tick | Periodic timer event commonly used for time management. |
| Tick Rate | Number of RTOS ticks generated per second. |
| Idle Task | A system task that executes when no application task is ready to run. |
| Task Stack | Dedicated stack memory used by an individual task. |
| Task Control Block (TCB) | Kernel data structure containing information required to manage a task. |
| Blocking | A task waits for an event or resource and does not consume CPU time while waiting. |
| Critical Section | A protected region of code that requires controlled access to shared resources. |

These concepts form the foundation for understanding FreeRTOS task management and scheduling.

---

## 13. RTOS Learning Roadmap

The following sequence provides a structured progression from fundamentals to advanced RTOS development.

| Folder | Topic | Main Concepts |
|---|---|---|
| 01 | RTOS Fundamentals | RTA, RTOS vs GPOS, timing concepts, kernel, CMSIS, FreeRTOS architecture |
| 02 | Task Management | Task creation, deletion, states, TCB, task stack, task priorities |
| 03 | Task Scheduling | Preemptive and cooperative scheduling, scheduler, context switching, tick management |
| 04 | Task Synchronization | Mutexes, binary semaphores, counting semaphores, critical sections |
| 05 | Inter-Task Communication | Queues, event groups, task notifications, message passing |
| 06 | Interrupt Management | ISR interaction, `FromISR` APIs, interrupt priorities, deferred processing |
| 07 | Memory Management | Static and dynamic allocation, heap management, stack analysis |
| 08 | Software Timers | Timer service task, one-shot timers, auto-reload timers |
| 09 | RTOS Applications | Practical STM32 FreeRTOS projects |
| 10 | Advanced RTOS | Real-time analysis, priority inversion, performance analysis, debugging |

---

## 14. Key Takeaways

1. A real-time application must satisfy both logical and timing requirements.
2. Hard, firm, and soft real-time systems differ in how they handle missed deadlines.
3. An RTOS is designed to provide predictable task scheduling and system response.
4. Interrupt latency and scheduling latency describe different stages of system response.
5. Context switching allows a single-core processor to manage multiple tasks.
6. Multitasking does not necessarily mean parallel execution.
7. The RTOS kernel manages tasks, scheduling, synchronization, and communication.
8. FreeRTOS is the actual RTOS kernel in the architecture described.
9. CMSIS-RTOS v2 is a standardized interface that can sit between the application and FreeRTOS.
10. STM32 HAL provides peripheral-control APIs, whereas CMSIS-Core provides processor-core support.
11. Priority inheritance helps reduce priority inversion when using mutexes.
12. Using an RTOS does not automatically guarantee that an application meets its real-time deadlines.
