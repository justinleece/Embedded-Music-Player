#include "timer.h"

void InitializeTimerClock(GPTIMER_Regs *timer, Timer_ClockConfig *clock_config)
{
    // The timer must first be reset and power enabled before configuration.
    timer->GPRCM.RSTCTL = (GPTIMER_RSTCTL_KEY_UNLOCK_W | GPTIMER_RSTCTL_RESETSTKYCLR_CLR 
    |GPTIMER_RSTCTL_RESETASSERT_ASSERT);
    timer->GPRCM.PWREN = (GPTIMER_PWREN_KEY_UNLOCK_W | GPTIMER_PWREN_ENABLE_ENABLE); 

    // Delay for power startup.
    ClockDelay(POWER_STARTUP_DELAY);

    // Assign clock select, clock divide, and pre-scale values
    timer->CLKSEL = clock_config->clockSel;
    timer->CLKDIV = clock_config->divideRatio;
    timer->COMMONREGS.CPS = clock_config->prescale;

    // Finally, enable the timer clock.
    timer->COMMONREGS.CCLKCTL = (GPTIMER_CCLKCTL_CLKEN_ENABLED);

}

void TimeDelay(GPTIMER_Regs *timer, Timer_TimerConfig *timer_config)
{
    // Load counter with delay value (in units of clock cycles)
    timer->COUNTERREGS.LOAD = timer_config->period;
    timer->COUNTERREGS.CTRCTL = timer_config->timerMode;
    // Set timer mode and enable timer.
    timer->COUNTERREGS.CTRCTL = timer_config->timerMode;
    timer->COUNTERREGS.CTRCTL |= GPTIMER_CTRCTL_EN_ENABLED;

    timer->CPU_INT.ICLR |= GPTIMER_CPU_INT_RIS_Z_SET; // clear event flag

    // Wait until timer counts down to zero.
    while ((timer->CPU_INT.RIS & GPTIMER_CPU_INT_RIS_Z_SET) == 0){};

    // Now, disable the timer.
    timer->COUNTERREGS.CTRCTL = GPTIMER_CTRCTL_EN_DISABLED;
}

void InitializeTimerCompare(GPTIMER_Regs *timer, Timer_TimerConfig *timer_config)
{
    // Load the period and set the counter mode (timer left disabled).
    timer->COUNTERREGS.LOAD = timer_config->period;
    timer->COUNTERREGS.CTRCTL = timer_config->timerMode;
}

void InitializeTimerPWM(GPTIMER_Regs *timer, Timer_PWMConfig *pwm_config)
{
    // Route the pin to the timer's CCP output.
    IOMUX->SECCFG.PINCM[pwm_config->index] = pwm_config->iomuxMode;

    // Configure capture/compare channel 0 as a PWM output.
    timer->COMMONREGS.CCPD = pwm_config->ccpd;
    timer->COUNTERREGS.CCCTL_01[0] = pwm_config->ccctl;
    timer->COUNTERREGS.OCTL_01[0] = pwm_config->octl;
    timer->COUNTERREGS.CCACT_01[0] = pwm_config->ccact;
    timer->COUNTERREGS.CC_01[0] = pwm_config->ccr;
}

void InitializeTimerInterrupt(GPTIMER_Regs *timer, Timer_InterruptConfig *interrupt_config)
{
    // Enable the CPU interrupt(s).
    timer->CPU_INT.IMASK |= interrupt_config->imask;

    __NVIC_EnableIRQ(interrupt_config->IRQnum);
    __NVIC_SetPriority(interrupt_config->IRQnum,interrupt_config->priority);
}

void EnableTimer(GPTIMER_Regs *timer)
{
    timer->COUNTERREGS.CTRCTL |= GPTIMER_CTRCTL_EN_ENABLED;
}

void DisableTimer(GPTIMER_Regs *timer)
{
    timer->COUNTERREGS.CTRCTL &= ~GPTIMER_CTRCTL_EN_MASK;
}
