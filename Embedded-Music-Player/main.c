#include <ti/devices/msp/msp.h>
#include "../../LP_MSPM0G3507/MKII.h"
#include "../../LP_MSPM0G3507/tone_pitch.h"
#include "../../LP_MSPM0G3507/bsp.h"
#include "../../LP_MSPM0G3507/LCD.h"
#include "../../LP_MSPM0G3507/mspm0g350x_int.h"

#define FALSE 0
#define TRUE 1

#define CLOCK_FREQUENCY  32000000
#define BUTTON_PRIORITY  2

// Pushbutton values
#define INACTIVE 0
#define ACTIVE 1

// FSM input is (S1,S2) as a 2 bit value
#define NUM_INPUTS 4
#define FSM_INPUT(S1,S2) (((S1) << 1) | (S2))

// FSM states
typedef enum {Pause, Start} FSMState;   // Start = start/resume
#define NUM_STATES 2

// Next-state table
const FSMState TransitionTable[NUM_STATES][NUM_INPUTS] =
{
//  (0,0)   (0,1)   (1,0)   (1,1)
    {Pause, Pause,  Start,  Pause},  // Pause
    {Start, Pause,  Start,  Pause}   // Start/Resume
};

// Current state. The button interrupt changes it, main() reads it,
// so it's volatile. The song starts paused until S1 is pushed.
volatile FSMState CurrentState = Pause;

void Group1CallbackFunction(void *CallbackObject);
Callback_s Group1 = {(void *) 0, Group1CallbackFunction};


//INITIALIZATIONS AND FUNCTIONS
void Buzzer_Init(void){
    // Reset and power TIMA1
    TIMA1->GPRCM.RSTCTL = 0xB1000003; //key 0xb1 and value 1 in bit 1,0
    TIMA1->GPRCM.PWREN = 0x26000001; //key 0x26 and enable

    // Clock select, clock divider, clock enable
    TIMA1->CLKSEL = 0x8; //bit 3 busclk
    TIMA1->CLKDIV = 0x0; //div by 1
    TIMA1->COMMONREGS.CCLKCTL = 0x1; //clockenable

    // Prescaler
    TIMA1->COMMONREGS.CPS = 0x1F; //pcnt = 31

    // Counter mode (EN off), compare actions
    TIMA1->COUNTERREGS.CTRCTL = 0x6; //CM = down, repeat = 3, en =off
    TIMA1->COUNTERREGS.CCACT_01[0] = 0x81; //zact set high, cdact set low

    // Channel 0 direction = output
    TIMA1->COMMONREGS.CCPD = 0x1; //output

    // PB4 pin mux
    IOMUX->SECCFG.PINCM[16] = 0x84; //pc bit 7 + pf=4,

    //Start the counter (set EN)
    TIMA1->COUNTERREGS.CTRCTL = 0x7; //just set bit 0 to 1

}

void Delay_Init(void){
    // Reset and power TIMA0
    TIMA0->GPRCM.RSTCTL = 0xB1000003; //key 0xb1 and value 1 in bit 1,0
    TIMA0->GPRCM.PWREN = 0x26000001; //key 0x26 and enable

    // Clock select, clock divider, clock enable
    TIMA0->CLKSEL = 0x8;
    TIMA0->CLKDIV = 0x7;
    TIMA0->COMMONREGS.CCLKCTL = 0x1; //clockenable

    // Prescaler
    TIMA0->COMMONREGS.CPS = 0xC7; //cps = 199

    // counter mode (EN off) repeat0/oneshot
    TIMA0->COUNTERREGS.CTRCTL = 0x0;
}

void Delay_Start(uint32_t duration_ms){
    //writes duration * 20 (ms to tick) into load
    TIMA0->COUNTERREGS.LOAD = (duration_ms * 20);

    //start counter (set EN)
    TIMA0->COUNTERREGS.CTRCTL = 0x1;

    //loop until EN is 0, or stop early if S2 paused the song
    while(((TIMA0->COUNTERREGS.CTRCTL & 0x1) == 1) && (CurrentState == Start)){}

    //stop the counter in case we left early
    TIMA0->COUNTERREGS.CTRCTL = 0x0;
}

void Set_Note(int16_t freq){
    TIMA1->COUNTERREGS.CCACT_01[0] = 0x81; //sets zero action event (ZACT) high, resetting blank note
    TIMA1->COUNTERREGS.LOAD = (CLOCK_FREQUENCY/((TIMA1->COMMONREGS.CPS + 1)*(TIMA1->CLKDIV + 1)*(freq))) - 1; // ticks. timer counts down from load to 0 each period
    TIMA1->COUNTERREGS.CC_01[0] = (TIMA1->COUNTERREGS.LOAD)/2; //50% of load into channel 0, when it passes
}

void Blank_Note(void){
    TIMA1->COUNTERREGS.CCACT_01[0] = 0x82; //sets zact low for whichever comes first, zero or compare
}

void Buttons_Init(void){
    // BoosterPack S1 (PA11) and S2 (PA12) are active low, so a rising edge
    // means the button was released. Interrupt on release so a push is a
    // full press and release.
    BP_S1_PORT->POLARITY15_0 |= (GPIO_POLARITY_15_0(BP_S1_PIN, GPIO_POL_RISING) |
                                 GPIO_POLARITY_15_0(BP_S2_PIN, GPIO_POL_RISING));

    // Clear anything pending, then unmask both pins
    BP_S1_PORT->CPU_INT.ICLR = (BP_S1_MASK | BP_S2_MASK);
    BP_S1_PORT->CPU_INT.IMASK |= (BP_S1_MASK | BP_S2_MASK);

    // GPIOA interrupts go through the GROUP1 IRQ
    __NVIC_SetPriority(GPIOA_INT_IRQn, BUTTON_PRIORITY);
    __NVIC_EnableIRQ(GPIOA_INT_IRQn);
}

// Pushbutton interrupt handler. Runs when S1 or S2 is released.
void Group1CallbackFunction(void *CallbackObject){
    uint32_t S1 = INACTIVE;
    uint32_t S2 = INACTIVE;

    // Read the interrupt index register (reading it clears the interrupt).
    // IIDX holds the pin number + 1 of the pin that fired.
    uint32_t iidx = BP_S1_PORT->CPU_INT.IIDX;

    if (iidx == (BP_S2_PIN + 1)) {
        S2 = ACTIVE;
    }
    else if (iidx == (BP_S1_PIN + 1)) {
        S1 = ACTIVE;
    }

    // Next state from the table
    CurrentState = TransitionTable[CurrentState][FSM_INPUT(S1,S2)];
}


//NOTE PLAYER AND SONG ARRAY
typedef struct NoteStruct {
    int16_t frequency;
    uint32_t duration;
    char display_string[3];
} NoteType;

struct NoteStruct song[] = {
    {NOTE_E4, 500, "E4"},
    {NOTE_D4, 500, "D4"},
    {NOTE_C4, 1000, "C4"},
    {NOTE_E4, 500, "E4"},
    {NOTE_D4, 500, "D4"},
    {NOTE_C4, 1000, "C4"},
    {NOTE_C4, 210, "C4"},
    {0, 40, "  "},
    {NOTE_C4, 210, "C4"},
    {0, 40, "  "},
    {NOTE_C4, 210, "C4"},
    {0, 40, "  "},
    {NOTE_C4, 210, "C4"},
    {0, 40, "  "},
    {NOTE_D4, 210, "D4"},
    {0, 40, "  "},
    {NOTE_D4, 210, "D4"},
    {0, 40, "  "},
    {NOTE_D4, 210, "D4"},
    {0, 40, "  "},
    {NOTE_D4, 210, "D4"},
    {0, 40, "  "},
    {NOTE_E4, 500, "E4"},
    {NOTE_D4, 500, "D4"},
    {NOTE_C4, 1000, "C4"}
};

#define NUM_NOTES (sizeof(song)/sizeof(song[0]))


int main(void) {
    InitializeBoosterpack(CLOCK_FREQUENCY);
    Buzzer_Init();
    Blank_Note();   // silent until S1 is pushed
    Delay_Init();
    LCD_Init();
    LCD_FillScreen(LCD_BLACK);
    LCD_SetTextColor(LCD_CYAN);

    __disable_irq();
    Buttons_Init();
    __enable_irq();

    uint16_t index = 0;          // note counter
    uint32_t paused = TRUE;      // TRUE once the pause has been applied

    while (1) {
        // Pause state: silence the buzzer (0% duty) and blank the LCD once,
        // then wait for S1
        if (CurrentState == Pause) {
            if (!paused) {
                Blank_Note();
                LCD_FillScreen(LCD_BLACK);
                paused = TRUE;
            }
            continue;
        }
        paused = FALSE;

        // Start/Resume state: play the current note
        NoteType curr_note = song[index];

        if(curr_note.frequency == 0){
            Blank_Note();
        }
        else{
            Set_Note(curr_note.frequency);
        }

        LCD_SetCursor(0, 0);
        LCD_OutString(curr_note.display_string);
        Delay_Start(curr_note.duration);

        // Only move on if the note finished. If S2 cut it off, S1 replays it.
        if (CurrentState == Start) {
            index += 1;
            if(index >= NUM_NOTES){
                index = 0;
            }
        }
    }
}
