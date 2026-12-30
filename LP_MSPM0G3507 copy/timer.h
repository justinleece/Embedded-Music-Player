#ifndef TIMER_H_
#define TIMER_H_

#include <ti/devices/msp/msp.h>
#include "bsp.h"

/*!
 *  @brief  Configuration struct for timer clock configuration
 */
typedef struct {
    uint32_t clockSel;      // Selects timer module clock source
    uint32_t divideRatio;   // Clock divider is divideRatio + 1.
    uint8_t prescale;       // Clock PreScale (CPS) division is prescale + 1
} Timer_ClockConfig;

/*!
 * @brief Configuration struct for timer configuration.
 */
typedef struct {
    uint32_t timerMode; // One shot or Periodic mode configuration.
    uint32_t period;    // Timer load value
} Timer_TimerConfig;

/*!
 * @brief Configuration struct for PWM output on capture/compare channel 0.
 */
typedef struct {
    uint32_t index;     // PINCM index of the output pin
    uint32_t iomuxMode; // IOMUX PINCM value (PC connected | peripheral mode)
    uint32_t ccr;       // Initial capture/compare value
    uint32_t ccpd;      // CCP direction (output) for the channel
    uint32_t ccctl;     // Capture/compare control (compare mode)
    uint32_t octl;      // Output control
    uint32_t ccact;     // Signal generator actions (e.g. load -> high, compare down -> low)
    uint32_t duty;      // Duty cycle (application use)
} Timer_PWMConfig;

/*!
 * @brief Configuration struct for timer interrupts.
 */
typedef struct {
    uint32_t imask;     // Mask value for the CPU_INT.IMASK register (TRM 7.2.5.1)
    uint32_t priority;  // NVIC interrupt priority
    IRQn_Type IRQnum;   // NVIC interrupt number
} Timer_InterruptConfig;

void InitializeTimerClock(GPTIMER_Regs *timer, Timer_ClockConfig *clock_config);
void TimeDelay(GPTIMER_Regs *timer, Timer_TimerConfig *timer_config);
void InitializeTimerCompare(GPTIMER_Regs *timer, Timer_TimerConfig *timer_config);
void InitializeTimerPWM(GPTIMER_Regs *timer, Timer_PWMConfig *pwm_config);
void InitializeTimerInterrupt(GPTIMER_Regs *timer, Timer_InterruptConfig *interrupt_config);
void EnableTimer(GPTIMER_Regs *timer);
void DisableTimer(GPTIMER_Regs *timer);

#endif /* TIMER_H_ */
