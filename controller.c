// GROUP 17 Project Code
// Program 3: Controller  AVR

#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h> 

int main() {

    PORTD.DIRCLR = 0b11111000;  // PD4 input

    // Enable internal pull-up on PD3-6
    PORTD.PIN3CTRL |= 0b00001000;
    PORTD.PIN4CTRL |= 0b00001000;
    PORTD.PIN5CTRL |= 0b00001000;
    PORTD.PIN6CTRL |= 0b00001000;//  bit 3 Enable
    PORTD.PIN7CTRL |= 0b00001000;

    // Set PA4 to PA7 as outputs
    PORTA.DIRSET = 0b11110000;  // PA4?PA7 output


    while (1) {
        if (!(PORTD.IN & 0b00001000)) {// PD3 is LOW send forward code 0001 
            PORTA.OUT = 11010000;
        } else if(!(PORTD.IN & 0b00010000)){ //PD4 LOW send Reverse Code 0010 
            PORTA.OUT = 0b01110000;
        } else if(!(PORTD.IN & 0b00100000)){ //PD5 LOW send Left Code 0011
            PORTA.OUT = 0b10110000; ;
        } else if(!(PORTD.IN & 0b01000000)){ //PD6 LOW send Right Code 0100
            PORTA.OUT = 0b11100000;
        //}else if(!(PORTD.IN & 0b10000000)){ 
            //PORTA.OUT = 0b11110000;
        }else {
            PORTA.OUT = 0b11110000;
        }
    }
}