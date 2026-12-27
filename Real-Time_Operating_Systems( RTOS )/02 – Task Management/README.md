# FreeRTOS scheduling, context switching and SystemView

**Part 2 of 2** · [← Task creation, states and memory](../README.md)

One event in the STM32F446RE Hello World recording explains the difference between a tick and a context switch. SysTick interrupts `task-2`, the kernel updates time, and the CPU **returns to task-2**. A different task runs later.

Three separate questions explain this sequence.

| Question | Mechanism |
|---|---|
| Which tasks can run now? | Events, timeouts and state lists maintained by the kernel |
| Which eligible task should run next? | The scheduling policy and priority ready lists |
| How does the core resume that task? | The Cortex-M4F port saves and restores registers through PendSV |

**Scope** · Single-core STM32F446RE, native FreeRTOS and the GCC `ARM_CM4F` port. The standard periodic SysTick path is used for the examples. Generated Cube projects can route handlers differently. The worked timings are illustrative. Section 8 identifies the actual SystemView observations.

[Policies](#1-scheduling-policies) · [Timeline](#2-a-worked-schedule) · [Ticks](#3-ticks-and-periodic-work) · [Startup](#4-scheduler-startup) · [Tick ISR](#5-the-tick-interrupt) · [Registers](#6-context-switching-on-cortex-m4f) · [Counters](#7-systick-and-the-cycle-counter) · [SystemView](#8-single-shot-tracing-in-systemview) · [Debugging](#9-debugging-and-revision)

## 1. Scheduling policies

### Fixed priorities

At each scheduling decision the single-core scheduler selects a task from the highest-priority non-empty ready list. Higher numeric **task** priorities have precedence. With `configMAX_PRIORITIES = 5`, valid task priorities are 0 through 4.

A task's priority matters only while it can run. A blocked priority-4 task uses no CPU while waiting. A priority-1 task can run during that wait. An interrupt can execute over either task, subject to the processor's interrupt-priority and masking rules.

### Three configurations to distinguish

| Policy | `configUSE_PREEMPTION` | `configUSE_TIME_SLICING` | A higher-priority task becomes Ready | Equal-priority tasks stay Ready |
|---|---:|---:|---|---|
| Preemptive with time slicing | 1 | 1 | The kernel can preempt the current task as soon as switching is allowed. | A tick can rotate execution to a peer. |
| Preemptive without time slicing | 1 | 0 | Higher-priority preemption still works. | The tick alone does not rotate peers simply because they are equal. Blocking, yielding and other scheduling events can still change the running task. |
| Cooperative | 0 | Ignored for automatic tick rotation | Making a task Ready does not normally force the running task off the core. | The running task must reach a scheduling point, such as a yield or a blocking operation. |

In cooperative mode, hardware interrupts still execute. A tick can expire a delay even if the newly Ready task must wait. An ISR can also explicitly request a switch using the appropriate port mechanism.

**Round robin** describes how a scheduling decision rotates among peers at the same priority. **Time slicing** adds periodic opportunities for that rotation. Equal priority does not guarantee equal measured CPU time. A task may block early, yield voluntarily or be interrupted partway through its turn.

### What triggers a scheduling decision?

| Event | Possible result |
|---|---|
| A task blocks for a queue or delay | The running task becomes ineligible, so the scheduler chooses another. |
| A task releases a semaphore | A higher-priority waiter can preempt the sender in preemptive mode. |
| A peripheral ISR wakes a task | The ISR uses an allowed `...FromISR()` API and requests a switch if required. The task can start before the next tick. |
| A tick expires a delay | The task becomes Ready. Its priority and the active policy determine whether it runs. |
| A task calls `taskYIELD()` | The scheduler reselects from the highest runnable priority. The same task can win again. |

The kernel need not scan every TCB on every tick. Generic selection can search priority levels from a known upper priority. With `configUSE_PORT_OPTIMISED_TASK_SELECTION` enabled, this Cortex-M port uses a ready-priority bitmap and a count-leading-zeros operation. The bitmap implementation supports at most 32 priority levels. Within a priority, list iteration selects a task.

## 2. A worked schedule

The [two-worker example](../README.md#2-creation-and-implementation) uses Fast at priority 2 with a 20 ms period and Slow at priority 1 with a 50 ms period. For this example only, assume both are released at time zero, Fast needs 2 ms of CPU work, Slow needs 5 ms, and interrupt and switch overhead are negligible. Both tasks block until their next scheduled release.

For clarity, this table uses a shared time origin. In the C example each worker initializes `lastWake` on its own first run. If Slow first runs at 2 ms, its next target in that implementation is 52 ms. A shared starting tick is needed to align both schedules exactly as shown.

| Interval | Running | Reason |
|---|---|---|
| 0–2 ms | Fast | Both are Ready. Fast has higher priority. |
| 2–7 ms | Slow | Fast blocks until 20 ms. |
| 7–20 ms | Idle | Both application tasks are Blocked. Ticks still occur. |
| 20–22 ms | Fast | Its delay expires. |
| 22–40 ms | Idle | The next release is at 40 ms. |
| 40–42 ms | Fast | Fast completes its third job. |
| 42–50 ms | Idle | Slow is due at 50 ms. |
| 50–55 ms | Slow | Slow runs while Fast waits until 60 ms. |

At 100 ms both are due again. Fast runs first, so Slow's **release time** is 100 ms and its earliest **start time** is 102 ms. A periodic API controls the release schedule. The actual start also depends on competing work.

### What changes when a task becomes Ready mid-job?

Suppose Slow now starts a longer job at 50 ms and needs 15 ms of CPU time. Fast is released at 60 ms.

| Policy | From 50 to 60 ms | At 60 ms | Completion order |
|---|---|---|---|
| Preemptive, either slicing setting | Slow completes 10 ms of work. | Fast runs from 60 to 62 ms. | Slow resumes its remaining 5 ms and finishes at 67 ms. |
| Cooperative, no intervening yield | Slow completes 10 ms of work. | Fast becomes Ready and waits. | Slow finishes and blocks at 65 ms. Fast then runs until 67 ms. |

Both schedules complete the same CPU work by 67 ms. The response time for Fast is 2 ms in one schedule and 7 ms in the other. This is why throughput alone is insufficient for evaluating real-time behavior.

### Equal-priority experiment

Consider two CPU-bound tasks A and B, both at priority 2, with no other task at or above that priority. Assume A starts first and neither task blocks or yields.

| Configuration | Tick interval 0 | Interval 1 | Interval 2 | Interval 3 |
|---|---|---|---|---|
| Preemption and time slicing enabled | A | B | A | B |
| Preemption enabled, time slicing disabled | A | A | A | A |
| Cooperative | A | A | A | A |

If A calls `taskYIELD()`, B can receive a turn even without tick-based slicing. If B is instead priority 1, A may immediately win again. To let lower priorities run, a high-priority worker should wait for meaningful work.

## 3. Ticks and periodic work

### Why the kernel needs a time base

Timed waits need a common unit. A task can sleep for a duration, wait on a queue with a timeout or aim for regular releases. FreeRTOS represents these intervals in ticks. The usual port uses SysTick to advance kernel time. A different hardware timer can supply the tick if the port is configured accordingly.

The tick also provides time-slicing opportunities and drives timeout handling. The timer service task uses the same time base for software timer expiry. A hardware event can wake a task independently of the next tick.

| `configTICK_RATE_HZ` | One tick | Ticks in 20 ms | Trade-off |
|---:|---:|---:|---|
| 100 | 10 ms | 2 | Fewer periodic interrupts, coarser waits |
| 500 | 2 ms | 10 | Intermediate resolution |
| 1,000 | 1 ms | 20 | Finer waits, more periodic interrupt work |

A tick rate of 1 kHz means a nominal 1,000 tick events per second. The number of actual task switches can be lower or higher. A high tick rate alone cannot guarantee precise microsecond timing.

### Delay APIs and their time references

| API | What it does |
|---|---|
| `xTaskGetTickCount()` | Reads the kernel tick count from a task. The ISR variant is `xTaskGetTickCountFromISR()`. |
| `pdMS_TO_TICKS(ms)` | Converts milliseconds to whole ticks. Check for rounding to zero at low tick rates. |
| `vTaskDelay(n)` | Waits relative to the tick count at the call. Zero requests a yield. |
| `xTaskDelayUntil(&lastWake, period)` | Advances a stored release time by one period. It blocks if that next target is still in the future. |
| `vTaskDelayUntil()` | Older interface without a return value. Some releases implement it as a wrapper. |

**A one-tick delay waits for the next tick boundary.** At 1 kHz, a call at 7.9 ms can become Ready at the 8 ms boundary, roughly 0.1 ms later. A call just after 7 ms can wait almost 1 ms for that same boundary. Actual execution may start later.

### Relative delay versus a stable release schedule

Assume a 1 ms tick, a 10 ms target period, 3 ms of work per iteration and no interference. The first release is at 0 ms.

| Loop design | Start 1 | Start 2 | Start 3 | Start 4 |
|---|---:|---:|---:|---:|
| Work, then `vTaskDelay(10)` | 0 | 13 | 26 | 39 ms |
| Work, then `xTaskDelayUntil(&lastWake, 10)` | 0 | 10 | 20 | 30 ms |

The relative delay starts after the work. The periodic call carries the original schedule forward. Initialize `lastWake` once before the loop. Reinitializing it every iteration removes that stable reference.

If the next release is already due, `xTaskDelayUntil()` updates the reference and returns `pdFALSE` without blocking. This means there was no future wait left. Whether an application deadline was missed depends on the separate deadline requirement. A consistently overloaded task can run repeatedly without blocking.

**Wraparound.** With a 32-bit tick count at 1 kHz, the counter wraps about every 49.7 days. The kernel uses active and overflow delayed lists to handle deadlines across that boundary. For a short elapsed interval, unsigned subtraction `(TickType_t)(now - start)` handles one crossing if less than a full counter range has elapsed. A naive `now >= deadline` comparison can fail near the wrap.

**Tickless idle.** With a configured tickless port, long idle periods can suppress periodic interrupts and account for elapsed ticks on wake. An idle CPU need not receive every physical tick interrupt to maintain logical kernel time.

## 4. Scheduler startup

The scheduler is kernel logic. It has no task of its own that must run in every time slice. Generic FreeRTOS code maintains scheduling data. The processor port supplies the exception handlers and register operations.

```mermaid
flowchart TD
    A["Application creates tasks"] --> B["vTaskStartScheduler in tasks.c"]
    B --> C["Create Idle"]
    C --> D{"Software timers enabled?"}
    D -->|"Yes"| E["Create timer service task"]
    D -->|"No"| F{"Required resources ready?"}
    E --> F
    F -->|"No"| G["Diagnose allocation or configuration"]
    F -->|"Yes"| H["xPortStartScheduler in port.c"]
    H --> I["Set exception priorities and tick source"]
    I --> J["Start first task using SVC"]
```

### The three exceptions

| Cortex-M exception | Common FreeRTOS handler | What starts it | Job |
|---|---|---|---|
| SVCall / SVC | `vPortSVCHandler()` | The port executes `svc 0` during startup. | Restore the initial context of the first task. |
| SysTick | `xPortSysTickHandler()` | The periodic hardware timer reaches zero. | Advance kernel time and request scheduling when needed. |
| PendSV | `xPortPendSVHandler()` | Software sets the PendSV pending bit. | Save the outgoing task, select the next task and restore it. |

These are **core exceptions**. A peripheral interrupt such as `SPI2_IRQHandler` is an external IRQ. A software timer callback executes in the timer service task, independently of the SVCall exception.

### How the first task starts without a previous execution

A new task has never been interrupted, so there is no real saved context yet. During creation, `pxPortInitialiseStack()` prepares a stack image that the restore path can use.

| Initial field | Purpose |
|---|---|
| PC | Address of the task entry function |
| R0 | The task's `void *` parameter |
| xPSR | Initial processor state with Thumb execution enabled |
| Task LR | A port-defined return trap for an invalid task return |
| Handler LR / EXC_RETURN | Selects return to Thread mode using PSP and the appropriate frame type |

The port restores initial register values from the selected TCB. Exception return loads the remaining frame, including PC and R0. Execution begins at the task function with its parameter already in place. Later switches follow the same principle, except the saved PC refers to unfinished work.

**CubeIDE check.** Follow `SVC_Handler`, `PendSV_Handler` and `SysTick_Handler` from the startup vector table to the intended port handlers or wrapper. Check both `FreeRTOSConfig.h` aliases and `stm32f4xx_it.c`. With HAL and FreeRTOS present, verify who owns each time base. The kernel must receive exactly one tick update per intended tick, after initialization.

## 5. The tick interrupt

In the normal periodic path, `xPortSysTickHandler()` protects updates to kernel data and calls `xTaskIncrementTick()`. That function advances time, processes due waits and reports whether a switch should be requested.

```mermaid
flowchart TD
    A["SysTick exception"] --> B["Enter protected tick processing"]
    B --> C{"Scheduler suspended?"}
    C -->|"Yes"| D["Record a pending tick for later"]
    C -->|"No"| E["Advance tick count"]
    E --> F["Move due tasks to ready lists"]
    F --> G["Check preemption and equal-priority slicing"]
    D --> H["Run tick hook if enabled"]
    G --> H
    H --> I{"Switch requested?"}
    I -->|"No"| J["Leave tick handler"]
    I -->|"Yes"| K["Set PendSV pending"]
    K --> J
```

1. **Protect the lists.** This port uses `BASEPRI` to mask interrupts that could interfere with kernel updates. More urgent exceptions can still execute.
2. **Advance or defer time.** Normally the kernel increments `xTickCount`. If scheduling is suspended, it accumulates pending ticks for processing on resume.
3. **Check wake times.** The delayed list is ordered. `xNextTaskUnblockTime` helps the kernel skip list work when no delay is due. It can release several tasks on one tick.
4. **Decide whether to request a switch.** A newly Ready higher-priority task or equal-priority time slicing can require a switch. A tick hook runs if configured.
5. **Leave the ISR.** A nonzero result causes the port to set `PENDSVSET` in the System Control Block's interrupt control and state register (`SCB->ICSR`). Interrupt masking is lifted. PendSV runs when exception priorities permit.

A zero return means this tick did not request a switch. Another interrupt could independently request one. The trace's **ISR Exit** event is what confirms which task actually resumed.

### Switching between ticks

An SPI transfer can finish halfway through a tick. The interrupt can make a waiting worker Ready and request PendSV immediately. The application need not poll the flag for the remainder of that tick.

```mermaid
sequenceDiagram
    participant L as Lower-priority task
    participant I as SPI interrupt
    participant P as PendSV
    participant H as SPI worker
    L->>I: Transfer completes
    I->>I: Service device and notify worker
    alt Higher-priority worker unblocked
        I->>P: Request switch on ISR exit
        P->>H: Restore worker context
    else No switch requested
        I->>L: Resume interrupted task
    end
```

The illustrative ISR below assumes a valid worker handle, direct task notifications enabled and an interrupt priority permitted to call FreeRTOS. It shows the notification portion **after** the driver services and acknowledges the hardware event.

```c
#include "FreeRTOS.h"
#include "task.h"

static void NotifyWorkerFromISR(TaskHandle_t worker)
{
    BaseType_t wakeHigher = pdFALSE;
    vTaskNotifyGiveFromISR(worker, &wakeHigher);
    portYIELD_FROM_ISR(wakeHigher);
}
```

The task can wait with `ulTaskNotifyTake(pdTRUE, portMAX_DELAY)`. This is an example for the SPI project, separate from the Hello World recording. A production driver must establish who owns the transaction and buffers and how errors are reported.

### Two priority numbering systems

| Setting | More urgent or preferred | Example |
|---|---|---|
| Native FreeRTOS task priority | Larger number | Task priority 3 takes precedence over 1. |
| Cortex-M NVIC interrupt priority | Smaller numeric preemption priority | IRQ priority 2 can preempt IRQ priority 6 under compatible grouping. |

For example, with four implemented priority bits, all used for preemption, and a **logical** maximum syscall interrupt priority of 5, configurable peripheral IRQs at logical priorities **5–15** may use appropriate ISR-safe APIs. Priorities **0–4** must stay outside the FreeRTOS API. The actual threshold comes from the project configuration.

CMSIS `NVIC_SetPriority()` takes the unshifted logical number. With four bits, logical 5 corresponds to the encoded value `0x50` used by `BASEPRI`. Check the local definitions of `configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY` when present and `configMAX_SYSCALL_INTERRUPT_PRIORITY`. Mixing logical and shifted values is a common source of assertion failures.

The standard port assigns SysTick and PendSV the lowest configurable urgency. PendSV can therefore wait for higher-urgency handlers to finish before changing the task context.

## 6. Context switching on Cortex-M4F

A context switch must preserve enough information to continue at the correct instruction with the correct register values and call stack. Copying the entire stack on each switch would waste time. FreeRTOS leaves each stack in RAM and saves the address from which the port can restore it.

### Which stack is active?

| Execution | Mode | Stack used |
|---|---|---|
| Reset and early startup | Thread | Main Stack Pointer (MSP) in a typical STM32 startup |
| Application task, Idle or Tmr Svc | Thread | Process Stack Pointer (PSP) for the selected task |
| SysTick, PendSV, SVC or a peripheral IRQ | Handler | MSP for the handler's own calls and local storage |
| An exception interrupts another handler | Handler | The interrupted handler's frame goes on MSP |

**The first exception frame belongs to the interrupted context.** If SysTick interrupts Task A while it runs on PSP, the processor stacks Task A's frame on **PSP**. The handler then executes using **MSP**. Both stacks therefore need space, even when handlers have no local variables.

### Registers involved

| Register | Role during a switch |
|---|---|
| R0–R3 | Arguments, results and temporary values. The hardware frame preserves them. R0 initially carries the task argument. |
| R4–R11 | Registers the compiler can use across function calls. PendSV explicitly preserves them for each task. |
| R12 | Scratch register saved by hardware |
| R13 / SP | The active stack pointer. Thread mode can select PSP or MSP via `CONTROL.SPSEL`. Handler mode uses MSP. |
| R14 / LR | The interrupted task's link register is saved in the hardware frame. In the exception handler, LR carries an exception-return code. |
| R15 / PC | Address from which the task will continue after exception return |
| xPSR | Combined processor status, including condition flags and Thumb state |
| BASEPRI | Threshold used by the port to protect kernel operations from eligible interrupt priorities |
| S0–S31 and FPSCR | Floating-point data and status when an FP context is active |

### Task A is interrupted and Task B becomes Ready

Suppose Task A is executing a calculation when the delay of higher-priority Task B expires. Preemption is enabled.

```mermaid
sequenceDiagram
    participant A as Task A
    participant S as SysTick
    participant P as PendSV
    participant K as Kernel
    participant B as Task B
    A->>S: Hardware stacks A's exception frame on PSP
    S->>K: Advance time and check delays
    K-->>S: B is Ready and a switch is needed
    S->>P: Pend a switch and finish the ISR
    P->>P: Save A's remaining registers and stack address
    P->>K: Call vTaskSwitchContext
    K-->>P: The current TCB now points to B
    P->>P: Restore B's software frame and load PSP
    P->>B: Exception return restores B's hardware frame
```

1. **Hardware saves the interrupted thread.** The basic frame contains R0–R3, R12, the task's LR, PC and xPSR. The core performs this step even if execution will return to A.
2. **SysTick requests a switch.** B's delay expires. The tick handler sets PendSV pending. If PendSV is the next eligible exception, the core can *tail-chain* directly to it, keeping A's hardware frame in place.
3. **PendSV finishes saving A.** The handler reads PSP into a working register. It saves any required high floating-point registers, then R4–R11 and the handler's LR. It writes the resulting address into `pxCurrentTCB->pxTopOfStack`. At this point the current TCB still belongs to A.
4. **The kernel selects B.** The port raises the interrupt mask around `vTaskSwitchContext()`. The scheduler selects from the highest runnable priority and updates `pxCurrentTCB`. The port removes the mask.
5. **PendSV restores B.** The handler loads the saved pointer from B's TCB, restores R4–R11 and B's exception-return value, restores any required high FP registers, then writes PSP so it points at B's hardware frame.
6. **Hardware resumes B.** Branching to the exception-return value causes the processor to restore the remaining frame. The restored PC decides where B continues. When A is selected later, the same sequence restores A's unfinished calculation.

### Why LR appears twice

While a task is running, LR often holds a normal function return address. Hardware saves that value on exception entry. The handler then receives a special value in its own LR called **EXC_RETURN**. The port must preserve this second value too, because it describes how to leave the exception for this particular task.

For a basic frame, `0xFFFFFFFD` requests return to Thread mode using PSP. The CPU interprets that value when the handler executes `BX LR`. The task resumes at the **PC in its hardware frame**.

### A stack address example

Assume A's PSP was `0x20002000` at the instant of interruption, the stack grows toward lower addresses, all words are 4 bytes and there is no FP frame or alignment padding.

| Stage | Calculation | Address |
|---|---|---|
| Before exception entry | Original PSP | `0x20002000` |
| Hardware saves 8 words | Subtract 32 bytes | `0x20001FE0` |
| PendSV saves 9 more words | Subtract another 36 bytes from the working pointer | `0x20001FBC` |
| TCB records A's saved address | Store the final pointer in `pxTopOfStack` | `0x20001FBC` |

The saved stack has the following order from low to high addresses.

| Addresses | Contents | Saved by |
|---|---|---|
| `0x20001FBC` – `0x20001FD8` | R4 through R11 | Port |
| `0x20001FDC` | EXC_RETURN | Port |
| `0x20001FE0` – `0x20001FEC` | R0 through R3 | Hardware |
| `0x20001FF0` – `0x20001FFC` | R12, task LR, PC, xPSR | Hardware |

Restoring A consumes those 17 words in reverse stages. **68 bytes is the saved integer context in this example.** It excludes local variables, function calls, alignment and floating-point use. A task stack sized to 68 bytes would have no room for useful work.

### Floating-point context

On the Cortex-M4F, bit 4 of EXC_RETURN indicates the frame type. A cleared bit denotes an extended frame. Hardware can reserve space for S0–S15, FPSCR and one reserved word. With lazy stacking enabled, hardware can defer writing the FP values until needed. The FreeRTOS port conditionally saves S16–S31.

An extended save can therefore add `(18 + 16) × 4 = 136 bytes` to the basic example, for **204 bytes** before alignment and application stack use. A task that calls a floating-point library may need more margin than an integer-only test suggests.

## 7. SysTick and the cycle counter

The hardware timer, the software tick count and the timestamp source answer different questions.

| Counter | What changes it? | Typical use |
|---|---|---|
| `SysTick->VAL` | A 24-bit hardware counter counts down and reloads. | Generate a periodic exception. |
| Kernel tick count | FreeRTOS accounts for elapsed ticks. | Specify task delays, queue timeouts and software timer periods. |
| `DWT->CYCCNT` | When enabled, a 32-bit counter counts processor cycles. | Measure short intervals or timestamp trace events with finer resolution. |

### Configuring the tick period

SysTick has three registers of immediate interest. `LOAD` sets the reload value, `VAL` exposes the current count, and `CTRL` controls the timer, clock selection and interrupt generation.

For an exact integer clock division, **reload = SysTick input frequency / tick rate − 1**. The counter includes zero in the period. With an illustrative 80 MHz SysTick input and a 1 kHz tick, one interval is 80,000 clock cycles, so `LOAD = 79,999`.

The reload value must fit in 24 bits. If the division is inexact, the achieved frequency depends on the integer reload. Check the actual clock tree, `configCPU_CLOCK_HZ`, any port-specific `configSYSTICK_CLOCK_HZ` override and the selected SysTick source. An incorrect input frequency scales every time-based wait.

### Measuring a short interval

With the Data Watchpoint and Trace (DWT) counter enabled, subtract two readings as unsigned 32-bit values. For an elapsed interval shorter than one full wrap, this works even if the counter crossed zero.

```c
#include <stdint.h>

/* The caller reads DWT->CYCCNT before and after the region of interest. */
static uint32_t ElapsedCycles(uint32_t start, uint32_t end)
{
    return end - start;
}
```

At an illustrative 80 MHz core clock, 4,000 elapsed cycles correspond to `4000 / 80000000 = 50 µs`. The counter wraps after approximately 53.69 seconds at that frequency. A 1 ms tick would be too coarse to resolve that 50 µs interval.

If the counter appears frozen, check the trace enable bit in `CoreDebug->DEMCR` (`TRCENA`), the cycle count enable bit in `DWT->CTRL` (`CYCCNTENA`) and whether the value advances while the core runs. Avoid resetting a counter that SystemView already uses. Debug halts and sleep can affect the relationship between cycle count and wall time.

**Elapsed cycles include interference.** If a task is preempted between the two reads, the difference includes cycles spent in interrupts and other tasks. A trace can separate those intervals. For SystemView, the configured timestamp frequency must match the actual source, including any right shift or divider applied to the counter.

## 8. Single-shot tracing in SystemView

### What the experiment recorded

The STM32F446RE ran a FreeRTOS Hello World application with two tasks named `task-1` and `task-2`. Each logged a message. SEGGER SystemView recorded a **single shot** that could be inspected after execution. The question was whether alternating messages meant that SysTick had switched the tasks.

A log line proves that a task reached a logging call. It leaves out the time before the call, any intervening interrupts, and what caused the next task to run. The timeline and event list supply that missing context.

![SystemView showing task-2 running on both sides of a SysTick interrupt, with the event list and terminal above](assets/systemview-single-shot.webp)

*STM32F446RE Hello World application, Core 0. The SystemView 4.12a title bar identifies the recording as `003.SVdat`. The analysis below uses the visible portion of the capture.*

### How single-shot recording works

FreeRTOS trace hooks report events such as a task starting to run. SystemView encodes each event with timing information into a RAM buffer on the target. The desktop viewer reconstructs the timeline from that data. Recording mode determines how the buffer is used.

| Mode | Buffer behavior | Useful for |
|---|---|---|
| Single shot, used here | Record a bounded interval on target, then retrieve it for inspection. | Startup or a short, repeatable scheduling experiment |
| Continuous | A host drains the buffer during execution. Sustainable transfer rate matters. | Longer observation periods |
| Post-mortem | New events overwrite older ones in a circular buffer. | The final events before a failure |

### Reproducing a single shot

The precise integration files depend on the SystemView package and FreeRTOS version. The following procedure describes the target-buffer approach.

1. **Enable the events.** Include the SEGGER SystemView recorder, the matching FreeRTOS trace integration and RTT support. Check that kernel trace hooks are active in the build. Terminal output alone cannot reconstruct the task timeline.
2. **Set the time base.** Configure the core and timestamp frequencies. For a DWT source, check the cycle counter and any timestamp scaling. A mismatch makes all durations appear too long or too short.
3. **Reserve a recording buffer.** Choose `SEGGER_SYSVIEW_RTT_BUFFER_SIZE` within the RAM budget. Frequent log messages shorten the capture window. A 16 KiB buffer at an illustrative 80 KiB/s records roughly 0.2 s.
4. **Start the target recorder.** Initialize the supplied target configuration, commonly through `SEGGER_SYSVIEW_Conf()`. Start recording with `SEGGER_SYSVIEW_Start()` if initialization has not already done so. Starting before task creation helps capture task names and startup events.
5. **Run the experiment.** Allow both tasks to execute and stop with `SEGGER_SYSVIEW_Stop()` at a known point, or capture until the buffer fills. Preserve the buffer before resetting the MCU.
6. **Retrieve the recording.** With a supported probe, use **Target → Read Recorded Data**. A debugger can also export the recorded region as a binary `.SVDat` file for offline viewing.
7. **Check completeness.** Inspect overflow warnings and missing task metadata before calculating durations. Compare repeated captures with the same build and tracing settings.

For manual extraction, identify the SystemView RTT **up** channel in the actual build. A common configuration uses `_SEGGER_RTT.aUp[1].pBuffer` for the data address. If the single shot began with an empty buffer at offset zero, never wrapped and had no concurrent reader, `_SEGGER_RTT.aUp[1].WrOff` gives the used length in bytes. Export the data at the pointed-to address. The pointer variable itself only holds an address. Channel numbers and wrap handling can differ across configurations.

### Reading the captured timeline

| View | What to inspect |
|---|---|
| Core 0 | The sequence of active execution contexts on the single core |
| SysTick, red | The time spent in the tick interrupt |
| task-1, blue and task-2, green | Intervals during which each application task executed |
| Scheduler | Scheduling activity exposed by the trace integration |
| Tmr Svc and Idle | Time attributed to the kernel tasks, if they run in this window |
| Events list | Exact event order, context, return values and timings |
| Terminal | Which task reached a particular logging statement |

An empty lane in this short window cannot establish that a task never ran during the full recording. The unnamed `Task0x10000BC0` entry also needs task metadata before it can be identified.

### Event-by-event analysis

The event list displays seconds. The table converts the timestamps to milliseconds while preserving the displayed precision.

| Event | Time (ms) | Context | Observation |
|---:|---:|---|---|
| 184 | 9.320800 | SysTick | Enters `xTaskIncrementTick()`. |
| 185 | 9.344000 | SysTick | The function returns **0** after **23.200 µs**. |
| 186 | 9.361680 | SysTick | ISR Exit explicitly reports **Returns to task-2**. |
| 187 | 9.551800 | task-2 | Logs `HELLO FROM TASK 2`. |
| 188 | 9.583560 | task-1 | A Task Run event begins a **259.640 µs** interval. |
| 189 | 9.811800 | task-1 | Logs `HELLO FROM TASK 1`. |
| 190 | 9.843200 | task-2 | A Task Run event begins a **251.480 µs** interval. |
| 191 | 10.062920 | task-2 | Logs `HELLO FROM TASK 2`. |
| 192 | 10.094680 | task-1 | Execution returns to task-1. |

**The important pair is events 185 and 186.** The tick update returned zero, so that call did not request a context switch. The ISR exit confirms that task-2 resumed. Event 188 records task-1 starting later. The recorded interrupt and the later change of task are separate events.

### Three timing checks

| Measurement | Calculation using the event times | Interpretation |
|---|---|---|
| Time inside the tick update | `(9.344000 − 9.320800) × 1000 = 23.200 µs` | The function occupies part of the 59.6 µs SysTick band. Adding the two durations would double-count that part. |
| From ISR exit until task-1 runs | `(9.583560 − 9.361680) × 1000 = 221.880 µs` | The green task-2 segment continues after the interrupt. |
| task-1 run interval | `(9.843200 − 9.583560) × 1000 = 259.640 µs` | This matches the duration reported for event 188. |

The event timestamps describe the **instrumented application**. Trace hooks, logging, clock settings and the build affect the numbers. The 59.6 µs band measures a recorded SysTick interval. It cannot be used as the cost of switching from task-2 to task-1.

### What would explain the later switch?

The screenshot establishes execution order. It leaves the cause of event 188 open. Alternating messages alone cannot establish equal priorities, time slicing or the exact tick rate.

| Hypothesis | Evidence to look for in a longer trace or the build |
|---|---|
| A voluntary yield | A yield call or a user marker before the next task starts |
| A blocking call | A delay, queue wait or notification wait by the outgoing task |
| Preemption | An event makes a higher-priority task Ready before the change |
| Tick-based time slicing | Both tasks are Ready at equal priority, slicing is enabled, and a tick requests the switch |

A useful follow-up capture would mark the points immediately before and after a known delay or yield. Comparing those markers with ISR exits and Task Run events makes it possible to test one explanation at a time.

## 9. Debugging and revision

### Diagnostic checklist

| Symptom | First check | Why it matters |
|---|---|---|
| Scheduler fails to reach the first task | Allocation results, Idle and timer resources, SVC vector and assertion location | The initial context must exist and the SVC handler must restore it. |
| One task runs forever | Its priority and whether it ever enters Blocked | A polling loop can starve all lower priorities. |
| Both workers start but delays never expire | SysTick vector, `xTaskGetTickCount()` and interrupt masking | The initial task can run even if the time base is broken. |
| Periodic work drifts later | The point at which the delay reference is updated | A relative delay after work includes the job duration in the period. |
| A timer callback starts late | Timer task priority, long callbacks and timer queue occupancy | One service task processes the callbacks. |
| A fault occurs on exception return | Task and MSP headroom, saved PC, frame type and FP use | A damaged frame can become visible only when it is restored. |
| ISR-safe API hits a priority assertion | NVIC priority grouping and encoded syscall threshold | A numerically small IRQ priority can be too urgent to access kernel data. |
| Terminal messages appear but tasks are missing from the timeline | FreeRTOS trace hooks, recorder start point and lost events | Logging and task instrumentation record different information. |
| All measured times have the same scale error | Timestamp source, prescaling and actual CPU clock | Conversion from timestamps to seconds needs the correct frequency. |

### Experiments for revision

Change one setting per build. Record the task priorities, tick rate, compiler optimization and trace settings alongside each capture.

| Experiment | Prediction | Evidence |
|---|---|---|
| Give two CPU-bound tasks equal priority and enable slicing. Then disable slicing. | Regular tick-driven rotation disappears when slicing is disabled, assuming no other switch points. | Compare Task Run events at successive ticks. |
| Block both workers for different periods. | Idle runs between releases. | Check Idle intervals and the two wake-up times. |
| Compare a relative delay with a periodic delay after identical work. | The relative loop accumulates the work time in its spacing. | Measure several start-to-start intervals. |
| Release a higher-priority worker from an allowed peripheral ISR. | With preemption and a requested yield, the worker can start before the next tick. | Compare the peripheral ISR exit, worker start and next SysTick. |
| Remove repeated terminal messages but keep task tracing enabled. | The same buffer can usually hold a longer interval. | Compare the recorded time span and check for overflows. |

### Questions for an interview

- **Can the CPU enter an interrupt and return without switching tasks?** Yes. Events 185–186 show this directly.
- **Why use PendSV?** It allows a requested context switch to wait until more urgent exceptions finish.
- **Where is the old task's program counter?** In the hardware exception frame on that task's stack. Its TCB retains the pointer needed to find the saved context.
- **Why can a 1 ms tick coexist with several task changes inside 1 ms?** Blocking, yielding and ISR wake-ups can all cause scheduling between ticks.
- **Why might a task be Ready yet late?** A higher-priority task, an interrupt, a suspended scheduler or deferred switching can postpone its first instruction.
- **How can the cost of a switch be measured?** Instrument clearly defined boundaries around the switch path. Account for measurement overhead and intervening interrupts. A task's entire run time is a different measurement.

### Sources and further reading

- [FreeRTOS scheduling policies](https://www.freertos.org/Documentation/02-Kernel/02-Kernel-features/01-Tasks-and-co-routines/04-Task-scheduling)
- [FreeRTOS kernel scheduling and tick implementation in tasks.c](https://github.com/FreeRTOS/FreeRTOS-Kernel/blob/main/tasks.c)
- [GCC Cortex-M4F exception handlers in port.c](https://github.com/FreeRTOS/FreeRTOS-Kernel/blob/main/portable/GCC/ARM_CM4F/port.c)
- [Cortex-M4F yield, masking and ready-priority macros](https://github.com/FreeRTOS/FreeRTOS-Kernel/blob/main/portable/GCC/ARM_CM4F/portmacro.h)
- [ST PM0214 — STM32 Cortex-M4 programming manual](https://www.st.com/resource/en/programming_manual/dm00046982-stm32-cortexm4-mcus-and-mpus-programming-manual-stmicroelectronics.pdf)
- [SEGGER UM08027 — SystemView, recording modes, target integration and timestamps](https://doc.segger.com/UM08027_SystemView.html)

[← Return to task management](../README.md)
