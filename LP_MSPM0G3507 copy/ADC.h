// ADC.h
// Runs on LP-MSPM0G3507
// You may use, edit, run or distribute this file 
// You are free to change the syntax/organization of this file

// Nicola Ames 8/23/2026, peb7cr@virginia.edu
#ifndef ADC_H_
#define ADC_H_

#include <ti/devices/msp/msp.h>

typedef struct {
    uint32_t clkcfg;      // ADC clock configuration
    uint32_t clkfreq;     // ADC frequency range
    uint32_t ctl0;        // ADC CTL0 register settings
    uint32_t ctl1;        // ADC CTL1 register settings
    uint32_t ctl2;        // ADC CTL2 register settings
    uint8_t  scomp0;      // default sample time for MEMx
} ADC12_Config;

typedef struct {
    ADC12_Regs *adc;        // pointer to ADC peripheral
    uint8_t  pin_idx;       // physical pin
    uint32_t iomux_mode;    // pin mux mode
    uint8_t  mem_idx;       // MEM0, MEM1, ...
    uint8_t  channel;       // ADC channel number
} ADC12_ChannelConfig;

void ADC12_Init(ADC12_Regs *adc, ADC12_Config *cfg);
void ADC12_InitChannel(ADC12_ChannelConfig *cfg);
uint32_t ReadADC12(ADC12_Regs *adc, uint8_t mem);

#endif
