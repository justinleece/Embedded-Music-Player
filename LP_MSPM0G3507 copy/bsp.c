#include "bsp.h"

// Valid clock frequencies are 4 MHz, 32 MHz, 40 MHz, and 80 MHz
uint32_t ClockFrequency __attribute__((weak)) = 32000000; // 32 MHz

void Error_Handler(void)
{
    __disable_irq();

    while (1) {
        __NOP();
    }
}

uint32_t CPUCyclesPer1us(void)
{
    uint32_t ReturnValue = 0;

    switch (ClockFrequency) {
    case 4000000: ReturnValue = 4; break;
    case 40000000: ReturnValue = 40; break;
    case 80000000: ReturnValue = 80; break;
    default: ReturnValue = 32;
    }

    return ReturnValue;
}

uint32_t CPUCyclesPer1ms(void)
{
    uint32_t ReturnValue = 1000*CPUCyclesPer1us();

    return ReturnValue;
}

void ActivatePortAandB(void)
{
    // Reset ports A and B, and then enable power.
    /*** Reset must occur before enabling power ***/
    GPIOA->GPRCM.RSTCTL = (GPIO_RSTCTL_KEY_UNLOCK_W | 
    GPIO_RSTCTL_RESETASSERT_ASSERT | GPIO_RSTCTL_RESETSTKYCLR_CLR);
    GPIOB->GPRCM.RSTCTL = (GPIO_RSTCTL_KEY_UNLOCK_W | 
    GPIO_RSTCTL_RESETASSERT_ASSERT | GPIO_RSTCTL_RESETSTKYCLR_CLR);

    GPIOA->GPRCM.PWREN = (GPIO_PWREN_KEY_UNLOCK_W | GPIO_PWREN_ENABLE_ENABLE);
    GPIOB->GPRCM.PWREN = (GPIO_PWREN_KEY_UNLOCK_W | GPIO_PWREN_ENABLE_ENABLE);


       
    // Wait for power to stabilize.
    ClockDelay(POWER_STARTUP_DELAY);
}

void InitializeLaunchpad(uint32_t ClockFrequency)
{
    ActivatePortAandB();

    // IOMUX configuration
    // Red LED: Peripheral connected and IOMUX mode 1
    IOMUX->SECCFG.PINCM[RED_LED_INDEX] = (IOMUX_PINCM_PC_CONNECTED | 
    IOMUX_MODE1);
    //RGB LED
    IOMUX->SECCFG.PINCM[RGB_R_INDEX] = (IOMUX_PINCM_PC_CONNECTED | IOMUX_MODE1);
    IOMUX->SECCFG.PINCM[RGB_G_INDEX] = (IOMUX_PINCM_PC_CONNECTED | IOMUX_MODE1);
    IOMUX->SECCFG.PINCM[RGB_B_INDEX] = (IOMUX_PINCM_PC_CONNECTED | IOMUX_MODE1);


    // S1: Input enabled, pull-down resistor enabled
    // Peripheral connected, IOMUX mode 1
    IOMUX->SECCFG.PINCM[S1_INDEX] = (IOMUX_PINCM_PC_CONNECTED | 
    IOMUX_MODE1 | IOMUX_PINCM_INENA_ENABLE | IOMUX_PINCM_PIPD_ENABLE);
    // S2: 
    IOMUX->SECCFG.PINCM[S2_INDEX] = (IOMUX_PINCM_PC_CONNECTED |
    IOMUX_MODE1 | IOMUX_PINCM_INENA_ENABLE | IOMUX_PINCM_PIPU_ENABLE);

    // Enable outputs in the Data Output Enable (DOE) register.
    RED_LED_PORT->DOE31_0 |= RED_LED_MASK;
    RGB_R_PORT->DOE31_0 |= RGB_R_MASK;
    RGB_G_PORT->DOE31_0 |= RGB_G_MASK;
    RGB_B_PORT->DOE31_0 |= RGB_B_MASK;


    // Turn off LEDs initially.
    TurnOffLED1();
    TurnOffLED2Red();
    TurnOffLED2Green();
    TurnOffLED2Blue();

    // Finally, initialize the clocking system.
    switch (ClockFrequency) {
        case 40000000: ClockInitialization_40MHz(); break;
        case 80000000: ClockInitialization_80MHz(0); break;// disable clk_out
        default: ClockInitialization_4MHz_32MHz(ClockFrequency);
    }
}

uint32_t ReadS1(void)
{
    uint32_t ReturnValue = 0;

    // Read input register
    // Mask off S1 bit using S1_MASK
    // Store value in LSB by shifting right S1_PIN bits

    ReturnValue = (S1_PORT->DIN31_0 & S1_MASK) >> S1_PIN;

    return ReturnValue;
}

uint32_t ReadS2(void)
{
    uint32_t ReturnValue = 0;

    // S2 is active-low: DIN bit reads 0 when pressed.
    // Invert DIN, mask off S2 bit, then shift to LSB
    // so the function returns 1 when pressed.

    ReturnValue = ((~S2_PORT->DIN31_0) & S2_MASK) >> S2_PIN;

    return ReturnValue;
}

void TurnOnLED1(void)
{
    RED_LED_PORT->DOUT31_0 &= ~RED_LED_MASK;
}

void TurnOffLED1(void)
{
    RED_LED_PORT->DOUT31_0 |= RED_LED_MASK;
}

void ToggleLED1(void)
{
    RED_LED_PORT->DOUT31_0 ^= RED_LED_MASK;
}

void TurnOnLED2Red(void)
{
    RGB_R_PORT->DOUT31_0 |= RGB_R_MASK;   // active-high: set = on
}

void TurnOffLED2Red(void)
{
    RGB_R_PORT->DOUT31_0 &= ~RGB_R_MASK;
}

void ToggleLED2Red(void)
{
    RGB_R_PORT->DOUT31_0 ^= RGB_R_MASK;
}

void TurnOnLED2Green(void)
{
    RGB_G_PORT->DOUT31_0 |= RGB_G_MASK;   // active-high: set = on
}

void TurnOffLED2Green(void)
{
    RGB_G_PORT->DOUT31_0 &= ~RGB_G_MASK;
}

void ToggleLED2Green(void)
{
    RGB_G_PORT->DOUT31_0 ^= RGB_G_MASK;
}

void TurnOnLED2Blue(void)
{
    RGB_B_PORT->DOUT31_0 |= RGB_B_MASK;   // active-high: set = on
}

void TurnOffLED2Blue(void)
{
    RGB_B_PORT->DOUT31_0 &= ~RGB_B_MASK;
}

void ToggleLED2Blue(void)
{
    RGB_B_PORT->DOUT31_0 ^= RGB_B_MASK;
}
