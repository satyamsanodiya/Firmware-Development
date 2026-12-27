# 02 · FreeRTOS task management on STM32F446RE

**Part 1 of 2** · [Scheduling, context switching and SystemView →](Scheduling_and_Tracing/README.md)

Two tasks can run the same C function, pause at different instructions and later continue with different local variables. The STM32F446RE has one Cortex-M4 core. What keeps those two executions separate?

Each task has a **task control block (TCB)** and a **stack**. The kernel uses the TCB to track the task and find its saved execution context. The stack holds the task's unfinished work. At any instant, only one task can execute on this core.

These notes use the native FreeRTOS API and the single-core GCC `ARM_CM4F` port, without MPU isolation. The project configuration determines the available APIs and memory sizes. The examples use explicit assumptions so they can be compared with a local STM32CubeIDE build.

| Revision question | Section |
|---|---|
| Where do task APIs live? | [Source map](#1-source-map) |
| How does a C function become a task? | [Creation and implementation](#2-creation-and-implementation) |
| What survives a switch? | [TCB and stack](#3-tcb-and-stack) |
| Why is a task waiting? | [States and kernel lists](#4-states-and-kernel-lists) |
| How much RAM is available? | [Memory sizing](#5-memory-sizing) |
| What happens when a task ends? | [Deletion and cleanup](#6-deletion-and-cleanup) |
| What are Idle and Tmr Svc doing? | [Kernel tasks and hooks](#7-kernel-tasks-and-hooks) |
| What should I be able to explain? | [Revision checks](#8-revision-checks) |

## 1. Source map

In a Cube project the kernel often sits under `Middlewares/Third_Party/FreeRTOS/Source/`. In an upstream checkout, the paths below start at the [FreeRTOS-Kernel root](https://github.com/FreeRTOS/FreeRTOS-Kernel). The actual files compiled by the project take precedence over the latest upstream version.

| File | What to look for |
|---|---|
| [include/FreeRTOS.h](https://github.com/FreeRTOS/FreeRTOS-Kernel/blob/main/include/FreeRTOS.h) | Common types, configuration checks and port definitions. Include it before the individual API headers. |
| [include/task.h](https://github.com/FreeRTOS/FreeRTOS-Kernel/blob/main/include/task.h) | Public task declarations, task handles, API descriptions and units |
| [tasks.c](https://github.com/FreeRTOS/FreeRTOS-Kernel/blob/main/tasks.c) | Task creation, the private TCB structure, state transitions, ready lists and scheduling decisions |
| [list.c](https://github.com/FreeRTOS/FreeRTOS-Kernel/blob/main/list.c) and [include/list.h](https://github.com/FreeRTOS/FreeRTOS-Kernel/blob/main/include/list.h) | List insertion, removal, item ownership and iteration |
| [timers.c](https://github.com/FreeRTOS/FreeRTOS-Kernel/blob/main/timers.c) | Software timer commands, expiry handling and the timer service task |
| [portable/GCC/ARM_CM4F/port.c](https://github.com/FreeRTOS/FreeRTOS-Kernel/blob/main/portable/GCC/ARM_CM4F/port.c) and [portmacro.h](https://github.com/FreeRTOS/FreeRTOS-Kernel/blob/main/portable/GCC/ARM_CM4F/portmacro.h) | Initial stack frame, exception handlers, yielding and interrupt masking |
| [portable/MemMang](https://github.com/FreeRTOS/FreeRTOS-Kernel/tree/main/portable/MemMang) | The selected allocator, such as `heap_4.c`, supplies dynamic storage. A build normally links one allocation implementation. |
| Project file `FreeRTOSConfig.h` | Tick rate, priorities, allocation options, optional APIs, hooks and interrupt settings |
| STM32 startup file, linker script and build map | Exception-vector names, RAM regions, startup stack and actual placement of globals |

**How to follow an API in STM32CubeIDE.** Open its declaration in `task.h` to check its parameters and return type. Search for its definition in `tasks.c`. For a processor-specific operation, follow the port macro into the selected port directory. A function with a `prv` prefix is an internal helper and can change between releases.

## 2. Creation and implementation

### A task entry function

The entry point has the signature `void TaskName(void *argument)`. The kernel passes one pointer when the task first starts. A long-lived task normally repeats a short operation and then waits. A finite task can delete itself after cleanup. Returning through the end of the function is invalid on this port.

The function, task instance and handle serve different purposes.

| Item | Meaning |
|---|---|
| Function | Instructions that can be shared by several task instances |
| Task instance | One independently scheduled execution with its own TCB and stack |
| `TaskHandle_t` | Opaque identifier used to refer to that instance from another API |
| Task name | Diagnostic label for a debugger or trace. Names need not be unique. |

### Example — two instances of the same function

This native FreeRTOS example gives two tasks separate counters and periods. It is a small exercise for the debugger, independent of the recorded Hello World application. It assumes dynamic allocation, at least three priority levels, a 1 kHz tick and `INCLUDE_xTaskDelayUntil = 1`. The starting stack depths are illustrative.

```c
#include <stdint.h>
#include "FreeRTOS.h"
#include "task.h"

typedef struct
{
    TickType_t period;
    volatile uint32_t runs;  /* Visible in the debugger */
} Worker;

static Worker fast = { pdMS_TO_TICKS(20U), 0U };
static Worker slow = { pdMS_TO_TICKS(50U), 0U };
static TaskHandle_t fastHandle;
static TaskHandle_t slowHandle;

static void CountTask(void *argument)
{
    Worker *self = (Worker *)argument;
    TickType_t lastWake = xTaskGetTickCount();

    for (;;)
    {
        ++self->runs;
        (void)xTaskDelayUntil(&lastWake, self->period);
    }
}

/* Called once after board initialization, before starting the scheduler. */
int StartDemo(void)
{
    if (xTaskCreate(CountTask, "Fast", 256U, &fast, 2U,
                    &fastHandle) != pdPASS)
    {
        return -1;
    }

    if (xTaskCreate(CountTask, "Slow", 256U, &slow, 1U,
                    &slowHandle) != pdPASS)
    {
        return -2;
    }

    vTaskStartScheduler();
    return -3;  /* Unexpected return on this target */
}
```

The first increment occurs when each task first runs. Later increments follow each task's own period. With light CPU load, the fast counter should grow about 2.5 times as quickly as the slow counter over a long window. The ratio comes from the periods. Raising priority alone would not produce it.

The two `lastWake` variables belong to different executions. The `fast` and `slow` objects have static storage duration, so the pointers remain valid. `volatile` makes the counters convenient to inspect. It provides no mutual exclusion or inter-task synchronization.

Treat a negative return as an initialization failure. If the second creation fails, the first task still exists. The example assumes startup stops on failure. A retry path must account for already-created objects.

### Reading the six arguments of xTaskCreate

| Position | Example | Meaning |
|---:|---|---|
| 1 | `CountTask` | Entry function pointer, passed without calling the function |
| 2 | `"Fast"` | Name copied into the TCB, subject to `configMAX_TASK_NAME_LEN` including the terminator |
| 3 | `256U` | Number of `StackType_t` elements reserved for the task |
| 4 | `&fast` | Pointer value passed to the task. The pointed-to object is not copied. |
| 5 | `2U` | Initial task priority, valid from 0 through `configMAX_PRIORITIES - 1` |
| 6 | `&fastHandle` | Location where the kernel writes a handle. Pass `NULL` if the handle is unnecessary. |

`xTaskCreate()` returns `pdPASS` on success. A dynamic allocation failure normally returns `errCOULD_NOT_ALLOCATE_REQUIRED_MEMORY`. Check the return value before using the handle.

### What creation changes inside the kernel

```mermaid
flowchart TD
    A["Create a task"] --> B{"Who supplies storage?"}
    B -->|"xTaskCreate"| C["Allocate TCB and stack"]
    B -->|"xTaskCreateStatic"| D["Use caller-owned buffers"]
    C --> E{"Allocation successful?"}
    E -->|"No"| F["Report failure"]
    E -->|"Yes"| G["Initialize TCB and initial stack frame"]
    D --> G
    G --> H["Insert into the priority ready list"]
    H --> I{"Scheduler already running?"}
    I -->|"No"| J["Wait for scheduler startup"]
    I -->|"Yes"| K["Eligible for selection immediately"]
```

1. The creation API obtains the memory for the task.
2. `prvInitialiseNewTask()` prepares the name, priority, list entries and stack boundaries. The port builds the first saved context through `pxPortInitialiseStack()`.
3. `prvAddNewTaskToReadyList()` links the TCB into the ready list for its priority.
4. Before scheduler startup, the task cannot run. With preemption enabled on a running system, a newly created higher-priority task can execute **before the creator reaches the next statement**.

This last point affects initialization order. A queue, peripheral handle or parameter object used by the new task must be ready before the task can first access it.

### Static creation

The alternative below replaces the dynamic creation of Fast. In the startup path, store the returned handle in `fastHandle` and check it against `NULL` before continuing. It requires `configSUPPORT_STATIC_ALLOCATION = 1`. The task entry and parameter are the same.

```c
static StaticTask_t fastTCB;
static StackType_t fastStack[256];

static TaskHandle_t CreateFastStatic(void)
{
    return xTaskCreateStatic(CountTask, "Fast", 256U, &fast, 2U,
                             fastStack, &fastTCB);
}
```

The return value is the handle itself, or `NULL` on failure. Both buffers must remain valid while the kernel can still reference the task. A local array inside a helper that returns would leave the kernel with a dangling pointer.

Allocation method and scheduling policy are independent. A statically created task can block, preempt another task or change priority just like a dynamically created task.

## 3. TCB and stack

### What the TCB remembers

A TCB is the kernel's record for one task. The exact layout depends on the kernel release, port and configuration. Application code should use the public APIs instead of accessing internal fields.

| Typical field | Role |
|---|---|
| `pxTopOfStack` | Saved stack pointer used to restore a switched-out task. It is the first field for this port. |
| `pxStack` | Address of the stack allocation |
| `uxPriority` | Effective scheduling priority |
| `uxBasePriority` | Original priority used by mutex priority inheritance when configured |
| `xStateListItem` | Links the task into a ready, delayed or other state list |
| `xEventListItem` | Links the task to an event wait list when required |
| `pcTaskName` | Diagnostic name |

A task can wait for a queue item with a 20-tick timeout. The event list lets a sender locate a waiting receiver. The delayed list lets the tick logic find the same receiver when its timeout expires. The first event to complete the wait determines how it becomes Ready.

### What lives on a task stack

The stack can hold call frames, spilled registers, automatic variables and saved exception context. The compiler may keep some variables in registers. Code normally remains in Flash. A function-local `static` variable is shared by every task calling that function.

```mermaid
flowchart TD
    A["Ready list at priority 2"] --> B["Fast TCB"]
    C["Ready list at priority 1"] --> D["Slow TCB"]
    B -->|"Saved top"| E["Fast private stack"]
    D -->|"Saved top"| F["Slow private stack"]
    E -->|"Saved PC"| G["CountTask code in Flash"]
    F -->|"Saved PC"| G
    E -.->|"Initial R0"| H["fast in SRAM"]
    F -.->|"Initial R0"| I["slow in SRAM"]
```

This snapshot shows both stacks before the tasks run. The port places the parameter pointer in the initial R0 slot and the function address in the PC slot. Once execution begins, the compiler can reuse R0 and move the pointer elsewhere.

While a task runs, the Cortex-M **Process Stack Pointer (PSP)** tracks its live stack. When PendSV switches it out, the port stores the updated stack address in its TCB. A debugger reading the TCB of a currently running task may therefore see an older saved address.

## 4. States and kernel lists

| State | Eligible for CPU time? | Example |
|---|---|---|
| Running | Executing now | Fast increments its counter |
| Ready | Yes | Slow can run but Fast is executing |
| Blocked | No, until the event or timeout | A task waits for its next release or for a notification |
| Suspended | No, until explicitly resumed | A diagnostic task has been suspended for maintenance |

```mermaid
stateDiagram-v2
    [*] --> Ready : Creation succeeds
    Ready --> Running : Selected
    Running --> Ready : Preempted or rotated
    Running --> Blocked : Wait for time or event
    Blocked --> Ready : Wait completes
    Running --> Suspended : Suspend self
    Ready --> Suspended : External suspend
    Blocked --> Suspended : External suspend
    Suspended --> Ready : Resume
    Running --> [*] : Delete self
```

The terminal arrow shows self-deletion. Another task can also request deletion. During deferred cleanup the kernel can report `eDeleted`, but a deleted task can never resume. Discard stale handles immediately because cleanup can invalidate them.

**A Ready task may still have to wait for the CPU.** A high-priority task that continuously polls a GPIO remains eligible. A lower-priority logger may never run, even when the input is unchanged. Waiting on a notification allows other tasks to run until an event arrives.

### How the kernel finds runnable tasks

FreeRTOS maintains `pxReadyTasksLists[]`, indexed by priority. Conceptually, each list contains task references. Internally, each list item points back to its TCB. In this single-core implementation, the running task normally remains linked in its ready list. `pxCurrentTCB` identifies the selected task.

| Priority | Before Fast delays | After Fast delays |
|---:|---|---|
| 2 | Fast, running | Empty |
| 1 | Slow, ready | Slow, running |
| 0 | Idle, ready | Idle, ready |

This snapshot assumes no other runnable tasks. When Fast calls its delay API, the kernel moves its state item to an ordered delayed list. Once Fast is due, the kernel places it back on the priority-2 ready list. The scheduler decides when it runs.

An indefinite wait on an event can use the internal suspended list in some configurations. It is still logically a wait for an event. An internal list name alone is insufficient to diagnose a suspension.

### APIs for inspecting and changing a task

| Native API | Purpose | Important detail |
|---|---|---|
| `eTaskGetState(handle)` | Inspect the current state | A snapshot can become stale immediately. It is unsuitable as a synchronization mechanism. |
| `uxTaskPriorityGet(handle)` | Read the effective priority | `NULL` selects the calling task. |
| `vTaskPrioritySet(handle, p)` | Change a task's priority | A change can cause an immediate reschedule. |
| `vTaskSuspend(handle)` | Remove a task from scheduling | `NULL` suspends the caller. Suspensions do not stack. |
| `vTaskResume(handle)` | Make an explicitly suspended task Ready | A resume issued before suspension is not saved for later. Use an event primitive for asynchronous signals. |
| `vTaskSuspendAll()` and `xTaskResumeAll()` | Temporarily defer scheduling | Interrupts can still run. Never block while the scheduler is suspended. |

Some APIs require the corresponding `INCLUDE_...` macro in `FreeRTOSConfig.h`. The guards around the definition in the local `tasks.c` identify the exact switch for that release.

## 5. Memory sizing

### Where the bytes come from

In a typical bare-metal STM32 build without MPU isolation, kernel and application code share one address space. “Kernel memory” describes ownership. The linker places each object in Flash or RAM according to the linker script. There is no fixed-size kernel partition or universal API for resizing global memory.

| Storage | Typical contents | How its size is selected or inspected |
|---|---|---|
| Flash | Code, constant tables, initial values copied into RAM | Linker script and build map |
| `.data` in RAM | Initialized writable globals and static objects | Object definitions, `sizeof` and the linker map |
| `.bss` in RAM | Zero-initialized globals, kernel lists, static stacks, often the heap array | Object definitions, configuration and the linker map |
| FreeRTOS heap | Dynamically allocated TCBs, stacks, queues and other objects | Allocator-specific settings and heap APIs |
| Task stack | A single task's calls and saved state | Creation depth and stack high-water mark |
| Main stack | Startup code and exception-handler calls on MSP | Linker configuration, worst-case interrupt nesting and stack measurement |
| C library heap | Library `malloc()` allocations in a common STM32 build | C runtime allocator, linker script and `_sbrk` implementation |

With the default `heap_4.c` arrangement, the kernel reserves an array called `ucHeap[]`. The linker commonly includes that array in `.bss`. Dynamic task stacks and TCBs then occupy parts of this array.

**Avoid counting the same RAM twice.** If the build map already contains a 16 KiB `ucHeap`, creating two dynamic tasks consumes space inside that reservation. Adding 16 KiB again to the reported `.bss` would overstate RAM use. A static stack outside the array is a separate allocation.

### Which setting controls each size?

| Setting | Unit | Effect |
|---|---|---|
| `configTOTAL_HEAP_SIZE` | Bytes | Size of the pool for allocators such as `heap_4.c` |
| Third argument of `xTaskCreate()` | Stack elements | Requested stack capacity for one task |
| `configMINIMAL_STACK_SIZE` | Stack elements | Idle stack depth in the usual dynamic setup. Size other tasks according to their own call paths. |
| `configTIMER_TASK_STACK_DEPTH` | Stack elements | Stack of the timer service task, including its callbacks |
| `configMAX_TASK_NAME_LEN` | Characters | Space reserved for each task name, including the terminator |
| `configMAX_PRIORITIES` | Priority levels | Number of ready-list levels, affecting static kernel RAM |
| `configSUPPORT_DYNAMIC_ALLOCATION` / `configSUPPORT_STATIC_ALLOCATION` | 0 or 1 | Enable kernel allocation, caller-supplied storage, or both |

The allocator matters. `heap_1` never frees memory. `heap_2` frees blocks without coalescing adjacent ones. `heap_3` wraps the C library allocator. `heap_4` merges adjacent free blocks. `heap_5` supports multiple RAM regions supplied through `vPortDefineHeapRegions()` before the first allocation. Changing the CubeIDE linker setting `_Min_Heap_Size` alone does not resize a normal `heap_4` pool.

### Static storage for kernel tasks

Enabling static task creation also raises a startup question. Who supplies the buffers for Idle and, when enabled, the timer service task? Depending on the FreeRTOS version and configuration, the application supplies them through `vApplicationGetIdleTaskMemory()` and `vApplicationGetTimerTaskMemory()`, or the kernel supplies them when `configKERNEL_PROVIDED_STATIC_MEMORY` is supported and enabled. These buffers must persist. Check the prototypes in the local headers if a build reports an undefined reference to either callback.

### Worked stack budget

The native GCC Cortex-M4F port uses 32-bit `StackType_t` elements. A depth of `256` therefore reserves **1,024 bytes**. CMSIS-RTOS2 uses **bytes** in `osThreadAttr_t.stack_size`. Equivalent capacities would be `256` in the native API and `1024` in that CMSIS attribute.

| Example task | Depth in elements | Stack bytes |
|---|---:|---:|
| Fast | 256 | 1,024 |
| Slow | 256 | 1,024 |
| Idle | 128 | 512 |
| Timer service, if enabled | 256 | 1,024 |
| **Total stack storage** | **896** | **3,584** |

If all four are dynamically allocated from a 16,384-byte pool, subtracting the stack sizes leaves 12,800 bytes **before** charging for four TCBs, allocator headers, alignment, the timer queue and any other dynamic objects. The actual free heap will be smaller. Task stack usage can increase at runtime without changing the free heap because the full stack was already reserved.

### Measuring memory on the running target

| Question | Measurement | Interpretation |
|---|---|---|
| How much of this stack has remained unused? | `uxTaskGetStackHighWaterMark(handle)` or `uxTaskGetStackHighWaterMark2(handle)` | Smallest observed unused area in stack elements. Multiply by `sizeof(StackType_t)` for bytes. |
| How much heap is free now? | `xPortGetFreeHeapSize()` | Total currently available pool bytes for supported allocators |
| How close did the heap come to exhaustion? | `xPortGetMinimumEverFreeHeapSize()` | Lowest recorded free-byte count since initialization |
| Will a large allocation fit? | `vPortGetHeapStats(&stats)` with `HeapStats_t` | Compare the largest free block with the request, allowing for alignment and metadata. |
| How much space does one global consume? | `sizeof(object)` and the linker map | An array measured in its defining scope gives its full size. A pointer gives only its own size. |
| How large is the task record? | `sizeof(StaticTask_t)` in a compatible static build | Size of the public storage type for this configuration, excluding the stack and allocator overhead |

For a 256-element stack, a high-water mark of 42 suggests **168 unused bytes** and roughly **856 bytes touched** at the observed peak. This measurement scans a fill pattern. Untouched local arrays and untested execution paths can make the margin appear safer than it is.

Measure after the deepest call paths, error handling, formatted output and any floating-point work. Check the MSP separately. Enable `configCHECK_FOR_STACK_OVERFLOW` and implement `vApplicationStackOverflowHook()` during development. Use `configUSE_MALLOC_FAILED_HOOK` and `vApplicationMallocFailedHook()` to catch failed allocations. These hooks aid diagnosis and cannot guarantee detection of every memory error.

## 6. Deletion and cleanup

With `INCLUDE_vTaskDelete = 1`, `vTaskDelete(NULL)` deletes the caller. Passing a valid handle deletes that specific task. Removing a task from scheduling and reclaiming its storage can happen at different times.

| Case | What happens on a single core |
|---|---|
| Task deletes itself | Its stack is still in use. The kernel defers cleanup until Idle can safely reclaim its dynamically allocated storage. |
| Another task deletes a non-running task | The kernel can normally reclaim the dynamically allocated TCB and stack during the delete call. |
| Caller supplied the stack and TCB | The buffers remain application-owned. Do not reuse them until kernel cleanup is complete. |
| Task owns a driver, buffer or mutex | The application must arrange shutdown, release locks and free its own resources. Deletion cannot infer ownership. |

A safe shutdown asks a worker to finish its transfer, release the peripheral, report completion and then stop. A stale handle must never be used after deletion. In particular, passing an accidentally cleared handle to `vTaskDelete()` deletes the caller.

**Diagnostic example.** A program repeatedly creates a temporary worker that deletes itself. Heap space steadily falls although every worker has “finished.” Check whether a high-priority loop prevents Idle from running and whether the selected allocator supports freeing memory. For recurring work, a persistent task that waits between requests is often simpler.

## 7. Kernel tasks and hooks

### Idle task

Scheduler startup creates Idle at `tskIDLE_PRIORITY` (0). It gives the scheduler a runnable task when all higher-priority work is blocked. It also processes deferred task deletion. Application tasks can share priority 0. `configIDLE_SHOULD_YIELD` affects how Idle yields to peers in a preemptive setup.

An optional idle hook runs in the **Idle task's context**, using its stack. With `configUSE_IDLE_HOOK = 1`, the following hook counts passes through Idle.

```c
static volatile uint32_t idlePasses;

void vApplicationIdleHook(void)
{
    ++idlePasses;
}
```

The hook must return promptly and must never block. Avoid delays, waits for locks, blocking output and lengthy polling. The counter measures passes through Idle. Its value depends on compiler optimization and instrumentation, so it cannot directly report CPU utilization.

### Timer service task

When `configUSE_TIMERS = 1`, the kernel creates a task commonly labelled **Tmr Svc**. It sleeps while waiting for a timer command or the next expiry. When ready, it competes for CPU time at `configTIMER_TASK_PRIORITY`. The timer command queue length is set by `configTIMER_QUEUE_LENGTH`.

All software timer callbacks share this task and its stack. If one callback spends 20 ms waiting for an SPI transfer, other callbacks can run late. A short callback can notify a worker task to handle the transfer. A successful timer-start request confirms that the command was queued. The timer service task may still need to process it.

| Execution context | Runs when | Suitable work |
|---|---|---|
| Idle hook | Idle gets CPU time | Short housekeeping or an observation counter |
| Tick hook, if enabled | The kernel invokes `vApplicationTickHook()` from the tick interrupt | Very short, ISR-safe operations |
| Software timer callback | Tmr Svc processes an expiry | Quick task-context actions without blocking |
| SVC exception | The CPU executes a supervisor call | In this port, first-task startup |

**Tmr Svc and SVC are separate.** Tmr Svc is a schedulable thread. SVC is a processor exception. Only the thread has a FreeRTOS task priority and its own TCB.

## 8. Revision checks

| Question | Answer |
|---|---|
| Can two tasks share the same entry function? | Yes. They have separate stacks and TCBs. Globals and function-local statics remain shared. |
| Why can task creation succeed but scheduler startup fail? | Idle and the optional timer service still need storage. Check available heap or the static allocation configuration. |
| Why is a delayed task still using RAM? | Blocking gives up CPU time. The stack, TCB and owned resources remain allocated. |
| Why can a 1 KiB allocation fail with 2 KiB free? | The largest contiguous free block may be too small after accounting for overhead. |
| What happens if only the high-priority task calls `taskYIELD()`? | If it is still the only runnable task at its priority or above, it may immediately run again. |

### Further reading

- [FreeRTOS task scheduling](https://www.freertos.org/Documentation/02-Kernel/02-Kernel-features/01-Tasks-and-co-routines/04-Task-scheduling)
- [FreeRTOS heap management](https://www.freertos.org/Documentation/02-Kernel/02-Kernel-features/09-Memory-management/01-Memory-management)
- [Idle task and idle hook](https://www.freertos.org/Documentation/02-Kernel/02-Kernel-features/01-Tasks-and-co-routines/15-Idle-task)
- [CMSIS-RTOS2 thread attributes and stack sizes](https://arm-software.github.io/CMSIS_5/RTOS2/html/group__CMSIS__RTOS__ThreadMgmt.html)

**Next** · [How FreeRTOS schedules these tasks, saves the registers and appears in SystemView](Scheduling_and_Tracing/README.md)
