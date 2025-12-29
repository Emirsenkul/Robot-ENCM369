// GROUP 17 Project Code
// Program 1: Motor Controller AVR
#include <avr/io.h>

void init_PWM(void) {
    // Set PA0 (WO0) as output for PWM
    PORTA.DIRSET = PIN0_bm;

    // Enable split mode for TCA0
    TCA0.SINGLE.CTRLD = TCA_SINGLE_SPLITM_bm;

    // Set period for WO0 (8-bit PWM, so 0xFF = 100% duty cycle max)
    TCA0.SPLIT.LPER = 0xFF; // Max count for low byte (WO0)

    // Set initial duty cycle
    TCA0.SPLIT.LCMP0 = 0xBF; //BF for 50, FF for 100

    // Enable WO0 output (enable compare channel 0)
    TCA0.SPLIT.CTRLB = TCA_SPLIT_LCMP0EN_bm;

    // Start timer with CLK/64 (adjust for speed)
    TCA0.SPLIT.CTRLA = TCA_SPLIT_CLKSEL_DIV64_gc | TCA_SPLIT_ENABLE_bm;
}

int main(void) {
    // Set PORTA as output (other bits)
    PORTA.DIR = 0xFF;

    // Set PORTD as input with pull-ups
    PORTD.DIR = 0x00;
    PORTD.PIN0CTRL = PORT_PULLUPEN_bm;
    PORTD.PIN1CTRL = PORT_PULLUPEN_bm;
    PORTD.PIN2CTRL = PORT_PULLUPEN_bm;
    PORTD.PIN3CTRL = PORT_PULLUPEN_bm;
    PORTD.PIN4CTRL = PORT_PULLUPEN_bm;
    PORTD.PIN5CTRL = PORT_PULLUPEN_bm;
    PORTD.PIN6CTRL = PORT_PULLUPEN_bm;
    PORTD.PIN7CTRL = PORT_PULLUPEN_bm;

    init_PWM(); // Initialize PWM on PA0

    while (1) {
        uint8_t pd = PORTD.IN;

        if (pd & (1 << 1)) {
            PORTA.OUT = 0b010101; // REVERSE
        }
        else if (pd & (1 << 2)) {
            PORTA.OUT = 0b1001; // RIGHT
        }
        else if (pd & (1 << 3)) {
            PORTA.OUT = 0b100001; // LEFT
        }
        else if (pd & (1 << 4)) {
            PORTA.OUT = 0b101001; // FORWARD
        }
        else {
            PORTA.OUT = 0; // STOP or IDLE
        }
    }
}
