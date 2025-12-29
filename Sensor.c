// GROUP 17 Project Code
// Program 2: Sensor  AVR

#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include <stdint.h>

#define F_CPU 8000000UL

// === Proximity Sensor Pins ===
#define TRIG_PIN PIN2_bm   // PA2
#define ECHO_PIN PIN1_bm   // PA1

// === TM1637 Display Pins ===
#define TM_DIO_PIN PIN6_bm // PA6
#define TM_CLK_PIN PIN7_bm // PA7

// === Metal Detector Pins ===
// Input: PA0
// Output: PC3

volatile float pulse_width = 0;
volatile float distance = 0;

volatile unsigned int value[5];  // Last 5 pulse widths
volatile unsigned int count = 0;
volatile unsigned int duty = 250;
volatile unsigned int prev_avg = 0;
volatile unsigned int avg = 0;
volatile unsigned int sum = 0;
volatile uint16_t diff;
volatile uint8_t time_elapsed = 0;
volatile uint8_t t = 0;

// ==== Proximity Functions ====
void tm_delay(void) {
    _delay_us(5);
}

void tm_start(void) {
    PORTA.DIRSET = TM_DIO_PIN | TM_CLK_PIN;
    PORTA.OUTSET = TM_DIO_PIN | TM_CLK_PIN;
    tm_delay();
    PORTA.OUTCLR = TM_DIO_PIN;
    tm_delay();
}

void tm_stop(void) {
    PORTA.DIRSET = TM_DIO_PIN | TM_CLK_PIN;
    PORTA.OUTCLR = TM_CLK_PIN;
    tm_delay();
    PORTA.OUTCLR = TM_DIO_PIN;
    tm_delay();
    PORTA.OUTSET = TM_CLK_PIN;
    tm_delay();
    PORTA.OUTSET = TM_DIO_PIN;
}

void tm_write_byte(uint8_t b) {
    PORTA.DIRSET = TM_DIO_PIN;

    for (uint8_t i = 0; i < 8; i++) {
        PORTA.OUTCLR = TM_CLK_PIN;
        if (b & 0x01)
            PORTA.OUTSET = TM_DIO_PIN;
        else
            PORTA.OUTCLR = TM_DIO_PIN;
        tm_delay();
        PORTA.OUTSET = TM_CLK_PIN;
        tm_delay();
        b >>= 1;
    }

    // ACK bit
    PORTA.OUTCLR = TM_CLK_PIN;
    PORTA.DIRCLR = TM_DIO_PIN;
    tm_delay();
    PORTA.OUTSET = TM_CLK_PIN;
    tm_delay();
    PORTA.DIRSET = TM_DIO_PIN;
}

const uint8_t digitToSegment[] = {
    0x3f, 0x06, 0x5b, 0x4f,
    0x66, 0x6d, 0x7d, 0x07,
    0x7f, 0x6f, 0x00
};

void tm_display_number(uint16_t number) {
    uint8_t digits[4] = {10, 10, 10, 10}; // blank by default

    digits[3] = number % 10;
    digits[2] = (number / 10) % 10;
    digits[1] = (number / 100) % 10;
    digits[0] = (number / 1000) % 10;

    tm_start();
    tm_write_byte(0x40); // auto-increment mode
    tm_stop();

    tm_start();
    tm_write_byte(0xC0); // address 0
    for (int i = 0; i < 4; i++) {
        tm_write_byte(digitToSegment[digits[i]]);
    }
    tm_stop();

    tm_start();
    tm_write_byte(0x88 + 7); // brightness
    tm_stop();
}

float measure_distance(void) {
    PORTA.OUTSET = TRIG_PIN;
    _delay_us(10);
    PORTA.OUTCLR = TRIG_PIN;

    while (!(PORTA.IN & ECHO_PIN));
    TCA0.SINGLE.CNT = 0;
    while (PORTA.IN & ECHO_PIN);

    pulse_width = TCA0.SINGLE.CNT;
    distance = pulse_width / 58.0;
    return distance;
}

// === Setup Functions ===
void init_pins(void) {
    // Proximity
    PORTA.DIRSET = TRIG_PIN;
    PORTA.DIRCLR = ECHO_PIN;
    PORTA.OUTCLR = TRIG_PIN;

    // Display
    PORTA.DIRSET = TM_DIO_PIN | TM_CLK_PIN;
    PORTA.OUTSET = TM_DIO_PIN | TM_CLK_PIN;
    
   

    // Metal Detector
    PORTA.DIRCLR = PIN0_bm;     // PA0 input
    PORTC.DIRSET = PIN3_bm;     // PC3 output
    PORTC.OUTCLR = PIN3_bm;     // Initially off

    PORTD.DIRSET = PIN7_bm;     // PD7 output (used by metal detector)
    PORTD.OUTSET = PIN7_bm;
}

void init_timer(void) {
    TCA0.SINGLE.CTRLA = 0;
    TCA0.SINGLE.CTRLB = 0;
    TCA0.SINGLE.CTRLA = TCA_SINGLE_CLKSEL_DIV4_gc | TCA_SINGLE_ENABLE_bm;
}

void init_metal_detector(void) {
    CCP = 0xd8;
    CLKCTRL.OSCHFCTRLA = 0x14; // 8 MHz
    while (CLKCTRL.MCLKSTATUS & 0x01);

    EVSYS.CHANNEL0 = 0x40;       // PA0 as event source
    EVSYS.USERTCB2CAPT = 0x01;   // Route event to TCB2

    TCB2.INTCTRL = 0x01;
    TCB2.EVCTRL = 0x01;
    TCB2.CTRLB = 0x03;
    TCB2.CTRLA = 0x01;

    sei();
}

int main(void) {
    init_pins();
    init_timer();
    init_metal_detector();

    _delay_ms(5000); // Wait for 5 seconds for metal detector baseline
    time_elapsed = 1;

    while (1) {
        distance = measure_distance();
        tm_display_number((uint16_t)distance);
        _delay_ms(250);
    }
}

// === Interrupt Handler ===
ISR(TCB2_INT_vect) {
    TCB2.INTFLAGS = 0x01;  // Clear flag

    value[count] = TCB2.CCMP;
    sum += value[count];
    count++;

    if (count >= 5) {
        avg = sum / count;
        count = 0;
        sum = 0;

        if (time_elapsed == 1 && prev_avg == 0) {
            prev_avg = avg;
        } else if (time_elapsed == 1) {
            prev_avg = prev_avg * 0.69 + avg * 0.31;
        }

        diff = (avg > prev_avg) ? (avg - prev_avg) : (prev_avg - avg);

        if (diff >= 2) {
            PORTC.OUTSET = PIN3_bm;
            
            
            t = 1;
        } else {
            PORTC.OUTCLR = PIN3_bm;
           
        }
    }
}
