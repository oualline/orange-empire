/*
 * Firmware for the AVR teensey.   Translates GPIO pins into
 * character. 
 *
 * B pins go to A-H.
 * D pins go to M-T.
 */

#include <stdbool.h>

#include <avr/io.h>
#include <avr/pgmspace.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include "usb_keyboard.h"

#define CPU_PRESCALE(n)	(CLKPR = 0x80, CLKPR = (n))

int main(void)
{
    uint8_t b;		  // Data from GPIO B register
    uint8_t d;		  // Data from GPIO B register
    uint8_t b_prev=0xFF;  // Last data from the B register
    uint8_t d_prev=0xFF;  // Last data from the D register

    // set for 16 MHz clock
    CPU_PRESCALE(0);

    // Configure all port B and port D pins as inputs with pullup resistors.
    // See the "Using I/O Pins" page for details.
    // http://www.pjrc.com/teensy/pins.html
    DDRD = 0x00;	// Configure register D as input
    DDRB = 0x00;	// Configure register B as input
    PORTB = 0xFF;	// Set B as pull up
    PORTD = 0xFF;	// Set D as pull up

    // Initialize the USB, and then wait for the host to set configuration.
    // If the Teensy is powered without a PC connected to the USB port,
    // this will wait forever.
    usb_init();
    while (!usb_configured()) 
	continue/* wait */ ;

    // Wait an extra second for the PC's operating system to load drivers
    // and do whatever it does to actually be ready for input
    _delay_ms(1000);

    while (1) {
	// read all port B and port D pins
	b = PINB;
	d = PIND;
	// check if any pins are low, but were high previously
	
	for (unsigned i=0; i<8; i++) {
	    unsigned int mask = 1 << i;

#define BOUNCE_TIME 100	// Bounce is 0.1 second
#define BOUNCE_DELAY 10	// Delay between bounce checks
#define BOUNCE_COUNT (BOUNCE_TIME / BOUNCE_DELAY)

	    bool bounce = false;	// Did we bounce?

	    // If a bit in "b" is low, then the button is pressed.
	    // If a bit in b_prev is low, the button was pressed when we started (ignore)
	    if (((b & mask) == 0) && (b_prev & mask) != 0) {
		// Loop through the bounce delay.  If the key comes up, it don't count
		for (unsigned int delay_count = 0; delay_count < BOUNCE_COUNT; ++delay_count) {
		    //  If the button comes up, the pullup resistor makes it 1
		    if ((PINB & mask) != 0) {
			bounce = true;
			break;
		    }
		    _delay_ms(BOUNCE_DELAY);
		}
		if (!bounce)
		    usb_keyboard_press(KEY_A+i, 0);
	    }
	    bounce = false;	// Did we bounce?

	    // @todo: Get rid of the copy and paste
	    // If a bit in "d" is low, then the button is pressed.
	    // If a bit in d_prev is low, the button was pressed when we started (ignore)
	    if (((d & mask) == 0) && (d_prev & mask) != 0) {
		// Loop through the bounce delay.  If the key comes up, it don't count
		for (unsigned int delay_count = 0; delay_count < BOUNCE_COUNT; ++delay_count) {
		    //  If the button comes up, the pullup resistor makes it 1
		    if ((PIND & mask) != 0) {
			bounce = true;
			break;
		    }
		    _delay_ms(BOUNCE_DELAY);
		}
		if (!bounce)
		    usb_keyboard_press(KEY_M+i, 0);
	    }
	}
	// now the current pins will be the previous, and
	// wait a short delay so we're not highly sensitive
	// to mechanical "bounce".
	b_prev = b;
	d_prev = d;
	_delay_ms(2);
    }
}
