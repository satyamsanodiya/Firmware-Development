# GPIO External Interrupts on STM32F446RE

## 1. Overview

This chapter documents the implementation and debugging of GPIO external interrupts (EXTI) on the STM32F446RE microcontroller using bare-metal Embedded C.

The objective was to understand how a GPIO pin can generate an interrupt in response to a signal transition, how that interrupt travels from the MCU peripheral side to the processor side, and how the Cortex-M4 processor executes the corresponding interrupt service routine (ISR).

Instead of relying on STM32 HAL functions, the implementation uses a custom GPIO driver, direct memory-mapped register access, and manually implemented NVIC configuration APIs.

### Learning objectives

- Understand polling versus interrupt-based event detection.
- Understand rising-edge, falling-edge, and both-edge GPIO interrupts.
- Learn the roles of EXTI, SYSCFG, NVIC, and the interrupt vector table.
- Configure EXTI lines through the SYSCFG external interrupt configuration registers.
- Configure the NVIC to enable and prioritize interrupt requests.
- Implement GPIO interrupt APIs and an interrupt service routine.
- Clear EXTI pending flags correctly.
- Use `memset()` to initialize driver handle structures.
- Debug register configurations and trace the interrupt-delivery path.
- Identify and correct bugs caused by assignment operators, bit manipulation, and register-selection logic.

---

## 2. Project hardware configuration

The experiment uses the STM32 NUCLEO-F446RE development board and an external LED.

| Component | GPIO / peripheral | Configuration |
|---|---|---|
| User button | PC13 | Input with falling-edge interrupt |
| External LED | PA4 | General-purpose push-pull output |
| GPIO controller for LED | GPIOA | AHB1 peripheral clock enabled |
| GPIO controller for button | GPIOC | AHB1 peripheral clock enabled |
| External interrupt line | EXTI13 | Connected to PC13 through SYSCFG |
| NVIC interrupt | EXTI15_10_IRQn | IRQ number 40 |
| Interrupt priority | Priority 15 | Lowest urgency among configurable priorities when using the implemented 4 priority bits |

The external LED is connected to PA4 through an appropriate current-limiting resistor. Its behavior depends on the LED wiring: the example assumes an active-high connection, with the LED and resistor between PA4 and GND.

The onboard user button on the NUCLEO-F446RE is connected to PC13. The experiment selects falling-edge detection, which should be verified against the actual signal transition at PC13.

**Expected behavior:** each accepted button event toggles the external LED. The LED is not expected to blink continuously while the button remains untouched.

---

## 3. Polling versus interrupt-based GPIO handling

### 3.1 Polling

In polling, the processor repeatedly reads the input state in a loop.

```c
while (1)
{
    uint8_t button_state =
        GPIO_ReadFromInputPin(GPIOC, GPIO_PIN_NO_13);

    // Application checks the button state here.
}
```

The processor continuously checks the pin, even when the input has not changed.

Limitations of polling include:

- Processor time is spent repeatedly checking the pin.
- The application must manage state transitions and debounce logic.
- A slow polling interval can miss short-lived transitions.

### 3.2 Interrupt-based handling

With interrupts, the EXTI hardware detects a selected signal transition and requests processor attention through the NVIC.

```text
Button signal changes
        |
        v
EXTI detects the edge
        |
        v
EXTI interrupt becomes pending
        |
        v
NVIC accepts the interrupt
        |
        v
Processor enters the ISR
        |
        v
Pending flag is cleared
        |
        v
Application action is performed
```

The main application can remain in an idle loop while the hardware waits for an event.

```c
while (1)
{
    // Main application can perform other work here.
}
```

Interrupts are especially useful for event-driven firmware, where actions are required only when specific hardware events occur.

---

## 4. GPIO interrupt modes

The GPIO driver defines three interrupt modes.

```c
#define GPIO_MODE_IT_FT   4U
#define GPIO_MODE_IT_RT   5U
#define GPIO_MODE_IT_RF   6U
```

| Mode | Meaning | Hardware configuration |
|---|---|---|
| `GPIO_MODE_IT_FT` | Falling edge | Set FTSR bit, clear RTSR bit |
| `GPIO_MODE_IT_RT` | Rising edge | Set RTSR bit, clear FTSR bit |
| `GPIO_MODE_IT_RF` | Both edges | Set FTSR bit and RTSR bit |

### 4.1 Falling-edge detection

A falling edge occurs when a digital signal transitions from HIGH to LOW.

```text
HIGH  ──────────┐
                |
                └────────── LOW
               Falling edge
```

For EXTI13, falling-edge detection is enabled by setting bit 13 in `EXTI->FTSR`.

```c
EXTI->FTSR |= (1U << 13);
EXTI->RTSR &= ~(1U << 13);
```

### 4.2 Rising-edge detection

A rising edge occurs when a digital signal transitions from LOW to HIGH.

```text
HIGH              ┌──────────
                  |
LOW  ─────────────┘
              Rising edge
```

```c
EXTI->RTSR |= (1U << 13);
EXTI->FTSR &= ~(1U << 13);
```

### 4.3 Both-edge detection

Both-edge detection triggers on either transition.

```c
EXTI->FTSR |= (1U << 13);
EXTI->RTSR |= (1U << 13);
```

This can be useful when an application needs to detect both button presses and releases, or measure transitions from an external digital signal.

---

## 5. Architecture of STM32 external interrupts

Four main elements participate in GPIO external interrupt delivery:

1. **GPIO:** provides the physical input pin and its digital state.
2. **SYSCFG:** selects which GPIO port supplies a particular EXTI line.
3. **EXTI:** detects configured signal edges, maintains pending status, and controls interrupt or event delivery.
4. **NVIC:** manages interrupt enablement, pending/active status, priority, and delivery to the Cortex-M4 processor.

The interrupt vector table maps an exception or interrupt number to the address of its handler.

### 5.1 Interrupt delivery path for PC13

```text
                    MCU PERIPHERAL SIDE

Physical user button
        |
        v
   GPIOC pin 13
        |
        v
  SYSCFG->EXTICR[3]
  Maps EXTI13 to GPIOC
        |
        v
     EXTI line 13
        |
        v
 Falling/rising edge detection
   FTSR / RTSR registers
        |
        v
 Interrupt unmasked in IMR
        |
        v
 EXTI pending flag in PR
        |
        v
                    PROCESSOR SIDE

      NVIC interrupt request
        |
        v
  EXTI15_10_IRQn (IRQ 40)
        |
        v
  Interrupt vector table
        |
        v
  EXTI15_10_IRQHandler()
        |
        v
  GPIO_IRQHandling(13)
        |
        v
  Toggle external LED on PA4
```

The EXTI block performs the peripheral-side detection. The NVIC controls delivery to the processor. The ISR contains the application-level response.

---

## 6. SYSCFG and EXTI line mapping

### 6.1 Why SYSCFG is necessary

Each EXTI line can be associated with a pin number from a GPIO port. For example, EXTI13 can be routed from PA13, PB13, PC13, or another supported port's pin 13.

However, only one GPIO port can be selected for a given EXTI line at a time.

The SYSCFG external interrupt configuration registers perform this selection.

| Register | EXTI lines |
|---|---|
| `SYSCFG->EXTICR[0]` | EXTI0–EXTI3 |
| `SYSCFG->EXTICR[1]` | EXTI4–EXTI7 |
| `SYSCFG->EXTICR[2]` | EXTI8–EXTI11 |
| `SYSCFG->EXTICR[3]` | EXTI12–EXTI15 |

For a pin number `N`, the register index and field shift are:

```c
exti_index = N / 4U;
exti_shift = (N % 4U) * 4U;
```

Each pin's port selection occupies four bits.

### 6.2 Mapping PC13 to EXTI13

For PC13:

```text
Pin number  = 13
Port code   = 2 (GPIOC)
Register    = EXTICR[3]
Field shift = 4
```

The required field is:

```text
SYSCFG->EXTICR[3][7:4] = 0010
```

Configuration:

```c
SYSCFG_PCLK_EN();

SYSCFG->EXTICR[3] &= ~(0xFU << 4);
SYSCFG->EXTICR[3] |=  (0x2U << 4);
```

The first operation clears the existing field. The second selects GPIOC.

For general-purpose driver development, use a port-code macro that **compares** peripheral addresses rather than assigning to the pointer.

```c
#define GPIO_BASEADDR_TO_CODE(x)  (((x) == GPIOA) ? 0U : \
                                   ((x) == GPIOB) ? 1U : \
                                   ((x) == GPIOC) ? 2U : \
                                   ((x) == GPIOD) ? 3U : \
                                   ((x) == GPIOE) ? 4U : \
                                   ((x) == GPIOF) ? 5U : \
                                   ((x) == GPIOG) ? 6U : \
                                   ((x) == GPIOH) ? 7U : 0xFFU)
```

This avoids modifying the caller's GPIO pointer while determining the port code.

---

## 7. EXTI registers used in the project

### 7.1 Falling Trigger Selection Register — FTSR

`EXTI->FTSR` selects the falling-edge trigger.

For PC13:

```c
EXTI->FTSR |= (1U << 13);
```

### 7.2 Rising Trigger Selection Register — RTSR

`EXTI->RTSR` selects the rising-edge trigger.

For falling-edge-only detection, ensure the rising trigger is disabled:

```c
EXTI->RTSR &= ~(1U << 13);
```

### 7.3 Interrupt Mask Register — IMR

`EXTI->IMR` determines whether a line is unmasked for interrupt delivery.

```c
EXTI->IMR |= (1U << 13);
```

A correctly selected edge cannot reach the NVIC through the interrupt path if the EXTI interrupt line remains masked.

### 7.4 Pending Register — PR

`EXTI->PR` records pending interrupt conditions.

For STM32F446, pending flags use write-one-to-clear behavior. Clear EXTI13 with:

```c
EXTI->PR = (1U << 13);
```

Do not use a read-modify-write expression such as:

```c
EXTI->PR |= (1U << 13);
```

The latter reads the register and may write back other pending bits that were already set, potentially clearing other pending interrupts unintentionally.

### 7.5 GPIO mode for an interrupt pin

PC13 must remain configured as an input. The corresponding `MODER` field occupies bits `[27:26]`.

```c
GPIOC->MODER &= ~(3U << 26);
```

The result is:

```text
GPIOC->MODER[27:26] = 00
```

This is the expected GPIO mode for input-based external interrupt detection.

---

## 8. NVIC interrupt configuration

### 8.1 What is the NVIC?

The Nested Vectored Interrupt Controller is part of the ARM Cortex-M4 processor architecture.

It manages configurable interrupts by supporting:

- Interrupt enable and disable operations.
- Pending and active interrupt state.
- Interrupt priority.
- Preemption of lower-priority interrupts by higher-priority interrupts when permitted by the priority configuration.
- Delivery of accepted interrupts to their handlers.

The NVIC does not detect the electrical edge on PC13. That function belongs to GPIO and EXTI.

### 8.2 Why PC13 uses EXTI15_10_IRQn

EXTI interrupt lines 0–4 have dedicated IRQs. Lines 5–9 share one IRQ, and lines 10–15 share another.

| EXTI lines | IRQ handler | IRQ number |
|---|---|---:|
| EXTI0 | `EXTI0_IRQHandler` | 6 |
| EXTI1 | `EXTI1_IRQHandler` | 7 |
| EXTI2 | `EXTI2_IRQHandler` | 8 |
| EXTI3 | `EXTI3_IRQHandler` | 9 |
| EXTI4 | `EXTI4_IRQHandler` | 10 |
| EXTI5–EXTI9 | `EXTI9_5_IRQHandler` | 23 |
| EXTI10–EXTI15 | `EXTI15_10_IRQHandler` | 40 |

Therefore, PC13 is handled by:

```c
void EXTI15_10_IRQHandler(void);
```

The handler name must match the symbol expected by the startup vector table.

### 8.3 NVIC enable register calculation

Each NVIC interrupt-set-enable register (`ISER`) controls 32 interrupt numbers.

The mapping is:

```text
ISER register index = IRQNumber / 32
Bit position         = IRQNumber % 32
```

For EXTI15_10_IRQn:

```text
IRQ number = 40

Register index = 40 / 32 = 1
Bit position   = 40 % 32 = 8
```

Thus IRQ 40 is enabled through bit 8 of `NVIC_ISER1`.

```c
*NVIC_ISER1 |= (1U << 8);
```

### 8.4 NVIC priority configuration

The STM32F446 implementation uses four implemented priority bits. Priority values range from 0 to 15.

- Priority 0 is the highest configurable urgency.
- Priority 15 is the lowest configurable urgency.

The priority register number and byte position are:

```c
iprx = IRQNumber / 4U;
iprx_section = IRQNumber % 4U;

shift_amount = (8U * iprx_section)
             + (8U - NO_PR_BITS_IMPLEMENTED);
```

For IRQ 40:

```text
iprx          = 10
iprx_section  = 0
shift_amount  = 4
```

Priority 15 therefore occupies bits `[7:4]` of the relevant byte.

When implementing a reusable priority API, clear the priority field before setting it, rather than relying on its reset value.

Priority grouping also determines how implemented priority bits are divided between preemption priority and subpriority.

---

## 9. Custom GPIO interrupt driver APIs

The custom driver provides three interrupt-related APIs.

```c
void GPIO_IRQInterruptConfig(uint8_t IRQNumber, uint8_t EnorDi);

void GPIO_IRQPriorityConfig(uint8_t IRQNumber,
                            uint8_t IRQPriority);

void GPIO_IRQHandling(uint8_t PinNumber);
```

### 9.1 GPIO_IRQInterruptConfig()

This API enables or disables a given NVIC interrupt by writing to the appropriate `ISER` or `ICER` register.

Correct register selection is important:

```text
IRQ 0–31   -> ISER0 / ICER0
IRQ 32–63  -> ISER1 / ICER1
IRQ 64–95  -> ISER2 / ICER2
```

Example for IRQ 40:

```c
*NVIC_ISER1 |= (1U << 8);   // Enable IRQ 40
*NVIC_ICER1 |= (1U << 8);   // Disable IRQ 40
```

The disable operation must use `ICER1` for IRQ 40, not `ICER0`.

### 9.2 GPIO_IRQPriorityConfig()

This API writes the selected interrupt priority into the appropriate NVIC priority register.

For the PC13 interrupt:

```c
GPIO_IRQPriorityConfig(IRQ_NO_EXTI15_10,
                       IRQ_NVIC_PRIO15);
```

A robust implementation should mask and clear the target priority field before inserting the new priority.

### 9.3 GPIO_IRQHandling()

This API acknowledges the EXTI pending flag associated with the GPIO pin.

```c
void GPIO_IRQHandling(uint8_t PinNumber)
{
    EXTI->PR = (1U << PinNumber);
}
```

Clearing the pending flag is essential. An uncleared pending condition can result in repeated interrupt delivery.

---

## 10. Interrupt service routine (ISR)

The application implements the handler for the shared EXTI10–EXTI15 IRQ.

```c
void EXTI15_10_IRQHandler(void)
{
    GPIO_IRQHandling(GPIO_PIN_NO_13);

    GPIO_ToggleOutputPin(GPIOA, GPIO_PIN_NO_4);
}
```

The handler does two operations:

1. Clears EXTI13's pending flag.
2. Toggles the external LED on PA4.

The ISR runs only after an accepted interrupt occurs. The main loop can remain:

```c
while (1)
{
    // Main application
}
```

### ISR design considerations

Interrupt handlers should execute quickly. Avoid long software delays, blocking I/O, or lengthy computations inside an ISR.

For a simple LED toggle experiment, the handler is short. For more complex firmware, an ISR can record an event or set a flag and let the main loop process it.

Mechanical switches may bounce when pressed or released, causing several rapid transitions. A practical button application may therefore require debounce logic using a timer or a time-based check outside the ISR.

---

## 11. Main application setup

The following excerpt shows the essential configuration sequence used in the experiment.

```c
#include <string.h>
#include "stm32f446x.h"
#include "stm32f446x_gpio_driver.h"

int main(void)
{
    GPIO_Handle_t GpioLed;
    GPIO_Handle_t GpioBtn;

    // Initialize every structure member before configuration.
    memset(&GpioLed, 0, sizeof(GpioLed));
    memset(&GpioBtn, 0, sizeof(GpioBtn));

    // External LED on PA4.
    GpioLed.pGPIOx = GPIOA;
    GpioLed.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_NO_4;
    GpioLed.GPIO_PinConfig.GPIO_PinMode = GPIO_MODE_OUT;
    GpioLed.GPIO_PinConfig.GPIO_PinSpeed = GPIO_SPEED_LOW;
    GpioLed.GPIO_PinConfig.GPIO_PinOPTType = GPIO_OP_TYPE_PP;
    GpioLed.GPIO_PinConfig.GPIO_PinPuPdControl = GPIO_NO_PUPD;

    // User button on PC13.
    GpioBtn.pGPIOx = GPIOC;
    GpioBtn.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_NO_13;
    GpioBtn.GPIO_PinConfig.GPIO_PinMode = GPIO_MODE_IT_FT;
    GpioBtn.GPIO_PinConfig.GPIO_PinSpeed = GPIO_SPEED_FAST;
    GpioBtn.GPIO_PinConfig.GPIO_PinPuPdControl = GPIO_NO_PUPD;

    // Enable GPIO peripheral clocks.
    GPIO_PeriClockControl(GPIOA, ENABLE);
    GPIO_PeriClockControl(GPIOC, ENABLE);

    // Initialize GPIO and EXTI configurations.
    GPIO_Init(&GpioLed);
    GPIO_Init(&GpioBtn);

    // Configure and enable the NVIC interrupt.
    GPIO_IRQPriorityConfig(IRQ_NO_EXTI15_10,
                           IRQ_NVIC_PRIO15);

    GPIO_IRQInterruptConfig(IRQ_NO_EXTI15_10, ENABLE);

    while (1)
    {
        // Wait for interrupt events or perform other tasks.
    }
}

void EXTI15_10_IRQHandler(void)
{
    GPIO_IRQHandling(GPIO_PIN_NO_13);
    GPIO_ToggleOutputPin(GPIOA, GPIO_PIN_NO_4);
}
```

The excerpt assumes `GPIO_Init()` includes the interrupt-mode configuration for SYSCFG and EXTI, and that the driver APIs and constants have been implemented correctly.

---

## 12. Understanding memset() in Embedded C

The application uses:

```c
#include <string.h>
```

and:

```c
memset(&GpioLed, 0, sizeof(GpioLed));
memset(&GpioBtn, 0, sizeof(GpioBtn));
```

`memset()` fills a specified number of bytes with a chosen byte value.

General syntax:

```c
memset(destination, value, number_of_bytes);
```

For example:

```c
memset(&GpioLed, 0, sizeof(GpioLed));
```

means:

- `&GpioLed`: the destination address.
- `0`: fill every byte with zero.
- `sizeof(GpioLed)`: number of bytes to initialize.

### Why it matters here

The handles contain several configuration fields. If a field is left uninitialized, it may contain an indeterminate value.

Zero-initializing the structures provides a known starting point before assigning the required fields. This is particularly useful when the driver accesses fields that are not explicitly assigned for a particular mode.

`memset()` does not configure the STM32 hardware. It only initializes the memory holding the C structures. The hardware changes occur later when `GPIO_Init()` writes to the memory-mapped peripheral registers.

---

## 13. Debugging lessons learned

### 13.1 Assignment versus comparison in a macro

During debugging, the GPIO port-code macro was found to use `=` where `==` was required.

Incorrect pattern:

```c
(x = GPIOA)
```

Correct pattern:

```c
(x == GPIOA)
```

The assignment modified the GPIO pointer while evaluating the macro. Consequently, the EXTI source selection could identify the wrong GPIO port.

This was an important debugging lesson: a macro may look like a comparison while actually modifying its argument.

### 13.2 Inspecting register values

The peripheral registers provide direct evidence of the hardware configuration.

For PC13, verify:

| Register or field | Expected value |
|---|---|
| `GPIOC->MODER[27:26]` | `00` — input mode |
| `SYSCFG->EXTICR[3][7:4]` | `0010` — GPIOC selected |
| `EXTI->FTSR[13]` | `1` — falling-edge trigger enabled |
| `EXTI->RTSR[13]` | `0` — rising-edge trigger disabled |
| `EXTI->IMR[13]` | `1` — interrupt unmasked |
| `NVIC_ISER1[8]` | `1` — IRQ 40 enabled |

The register values should be inspected after initialization has executed, not only before it.

### 13.3 Debugging the complete signal path

A useful debugging sequence is:

```text
GPIO configuration
       |
       v
SYSCFG EXTI source selection
       |
       v
EXTI trigger and interrupt mask
       |
       v
EXTI pending flag
       |
       v
NVIC enable and priority
       |
       v
Interrupt vector table
       |
       v
ISR execution
       |
       v
PA4 output transition
       |
       v
External LED response
```

If the debugger never enters the ISR, investigate the EXTI configuration, NVIC state, and vector table before debugging the LED output.

If the ISR executes but the LED does not change state, inspect the PA4 mode, output-data register, physical output voltage, current-limiting resistor, and LED wiring.

---

## 14. Common failure modes

| Symptom | Possible cause |
|---|---|
| Button changes state but ISR is never entered | Wrong EXTI port mapping, trigger configuration, mask, NVIC enable, or vector handler |
| `GPIOC->MODER` does not show input mode | GPIO initialization did not configure the intended pin |
| EXTI13 pending flag does not become set | Wrong edge, wrong pin mapping, or no electrical transition |
| EXTI13 becomes pending but the ISR is not entered | NVIC IRQ is disabled, interrupts are masked, or handler/vector mapping is incorrect |
| ISR keeps executing repeatedly | Pending flag is not correctly acknowledged or another enabled source is pending |
| ISR executes but LED state does not change | Incorrect PA4 mode, wrong GPIO pointer, incorrect toggle operation, or hardware wiring problem |
| Driver configures a different port than requested | Incorrect pointer comparison, assignment in a macro, or wrong peripheral base address |
| Interrupt configuration works only after reset | Driver relies on register reset values instead of explicitly setting or clearing fields |

---

## 15. Key takeaways

This exercise established the distinction between GPIO pin configuration, EXTI peripheral configuration, NVIC interrupt control, and ISR execution.

The most important concepts are:

- EXTI detects configured transitions; NVIC controls delivery of interrupt requests to the processor.
- SYSCFG maps a GPIO port and pin to an EXTI line.
- Multiple EXTI lines can share a single NVIC IRQ handler.
- An EXTI pending flag must be cleared using the peripheral's write-one-to-clear behavior.
- NVIC IRQ numbers map to a specific enable register and bit position.
- The vector table determines the ISR entered by the processor.
- `memset()` initializes software structures but does not configure hardware.
- Direct register inspection is a practical method for identifying the exact point where an interrupt path fails.
- Embedded C macros require careful attention to operators, pointer side effects, and bit-field manipulation.

The next step is to apply the same interrupt architecture to another GPIO input, then extend the driver to support reusable interrupt configuration and robust button-debounce handling.

---

## 16. Reference documentation

1. **STM32F446 Reference Manual — RM0390:** GPIO, SYSCFG, EXTI, RCC, and interrupt-related peripheral registers.  
   https://www.st.com/en/microcontrollers-microprocessors/stm32f446/documentation.html

2. **STM32 Cortex-M4 Programming Manual — PM0214:** Cortex-M4 core, NVIC, interrupt priorities, and vector-table behavior.  
   https://www.st.com/resource/en/programming_manual/dm00046982-stm32-cortex-m4-mcus-and-mpus-programming-manual-stmicroelectronics.pdf

3. **STM32 Nucleo-64 Board User Manual — UM1724:** Board hardware, user button, GPIO connections, and LED information.  
   https://www.st.com/resource/en/user_manual/dm00105823.pdf
