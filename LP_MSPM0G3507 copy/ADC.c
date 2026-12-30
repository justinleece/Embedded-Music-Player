// ADC.c
// Runs on LP-MSPM0G3507
// You may use, edit, run or distribute this file 
// You are free to change the syntax/organization of this file

// Nicola Ames 8/23/2026, peb7cr@virginia.edu

#include "ADC.h"
#include "MKII.h"
#include "clock.h"

void ADC12_Init(ADC12_Regs *adc, ADC12_Config *cfg)
{
    // Reset and power on ADC
    adc->ULLMEM.GPRCM.RSTCTL = ADC12_RSTCTL_KEY_UNLOCK_W |
                               ADC12_RSTCTL_RESETSTKYCLR_CLR |
                               ADC12_RSTCTL_RESETASSERT_ASSERT;
    adc->ULLMEM.GPRCM.PWREN = ADC12_PWREN_KEY_UNLOCK_W |
                              ADC12_PWREN_ENABLE_ENABLE;
    
    // Wait to ensure that power and reset are finished
    ClockDelay_1ms(25);

    // Set clocks
    adc->ULLMEM.GPRCM.CLKCFG = cfg->clkcfg;
    adc->ULLMEM.CLKFREQ = cfg->clkfreq;

    // Set control registers
    adc->ULLMEM.CTL0 = cfg->ctl0;
    adc->ULLMEM.CTL1 = cfg->ctl1;
    adc->ULLMEM.CTL2 = cfg->ctl2;

    // Set default sample time
    adc->ULLMEM.SCOMP0 = cfg->scomp0;
}


void ADC12_InitChannel(ADC12_ChannelConfig *cfg)
{
    // configure pin
    IOMUX->SECCFG.PINCM[cfg->pin_idx] = cfg->iomux_mode;

    // configure MEMx
    cfg->adc->ULLMEM.MEMCTL[cfg->mem_idx] = cfg->channel |
                                       ADC12_MEMCTL_VRSEL_VDDA_VSSA |
                                       ADC12_MEMCTL_STIME_SEL_SCOMP0 |
                                       ADC12_MEMCTL_TRIG_TRIGGER_NEXT;

}


// configured as: manual, software-triggered, one-shot
uint32_t ReadADC12(ADC12_Regs *adc, uint8_t mem) { 
    // rearm the PWRDN_MANUAL 
    adc->ULLMEM.CTL0 |= ADC12_CTL0_ENC_ON;

    // start sample phase
    adc->ULLMEM.CTL1 |= ADC12_CTL1_SC_START;

    // short sample time (tune later)
    ClockDelay_1ms(1);

    // end sample phase = conversion phase starts
    adc->ULLMEM.CTL1 &= ~ADC12_CTL1_SC_START;

    // wait until conversion is complete
    while (adc->ULLMEM.STATUS & ADC12_STATUS_BUSY_MASK) { }

    // return result
    return (uint32_t) (adc->ULLMEM.MEMRES[mem] & 0x0FFF);
}