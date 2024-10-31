/*
 * kbd -- Lock on to the keyboard and display the codes being sent
 */
#include <iostream>
#include <stdlib.h>
#include <unistd.h>
#include <linux/input.h>
#include <fcntl.h>
#include <stdint.h>

#include "device.h"

static bool verbose = false;	// Are we verblose
/*
 * grab_dev -- Get exclusive use of the device
 */
static void grab_dev(const int fd) 
{
    if (ioctl(fd, EVIOCGRAB, (void *)1) != 0) {
	std::cout << "Grab failed for fd=" << fd << " aborting" << std::endl;
	exit(8);
    }
}

/********************************************************
 * xlate -- Translate character and code into character
 *
 * Parameters
 * 	code -- Keycode
 * 	shift -- Shift state
 *
 * Returns
 * 	Translated character
 *
 * Note: Works on letters, digits, and capitol digits only
 ********************************************************/
static char xlate(const uint16_t code, const bool shift)
{
    switch (code)
    {
	case KEY_0: if (shift) return (')'); else return ('0');
	case KEY_1: if (shift) return ('!'); else return ('1');
	case KEY_2: if (shift) return ('@'); else return ('2');
	case KEY_3: if (shift) return ('#'); else return ('3');
	case KEY_4: if (shift) return ('$'); else return ('4');
	case KEY_5: if (shift) return ('%'); else return ('5');
	case KEY_6: if (shift) return ('^'); else return ('6');
	case KEY_7: if (shift) return ('&'); else return ('7');
	case KEY_8: if (shift) return ('*'); else return ('8');
	case KEY_9: if (shift) return ('('); else return ('9');
	case KEY_A: if (shift) return ('A'); else return ('a');
	case KEY_B: if (shift) return ('B'); else return ('b');
	case KEY_C: if (shift) return ('C'); else return ('c');
	case KEY_D: if (shift) return ('D'); else return ('d');
	case KEY_E: if (shift) return ('E'); else return ('e');
	case KEY_F: if (shift) return ('F'); else return ('f');
	case KEY_G: if (shift) return ('G'); else return ('g');
	case KEY_H: if (shift) return ('H'); else return ('h');
	case KEY_I: if (shift) return ('I'); else return ('i');
	case KEY_J: if (shift) return ('J'); else return ('j');
	case KEY_K: if (shift) return ('K'); else return ('k');
	case KEY_L: if (shift) return ('L'); else return ('l');
	case KEY_M: if (shift) return ('M'); else return ('m');
	case KEY_N: if (shift) return ('N'); else return ('n');
	case KEY_O: if (shift) return ('O'); else return ('o');
	case KEY_P: if (shift) return ('P'); else return ('p');
	case KEY_Q: if (shift) return ('Q'); else return ('q');
	case KEY_R: if (shift) return ('R'); else return ('r');
	case KEY_S: if (shift) return ('S'); else return ('s');
	case KEY_T: if (shift) return ('T'); else return ('t');
	case KEY_U: if (shift) return ('U'); else return ('u');
	case KEY_V: if (shift) return ('V'); else return ('v');
	case KEY_W: if (shift) return ('W'); else return ('w');
	case KEY_X: if (shift) return ('X'); else return ('x');
	case KEY_Y: if (shift) return ('Y'); else return ('y');
	case KEY_Z: if (shift) return ('Z'); else return ('z');
	case KEY_ENTER: return ('\n');
	default: 
	    std::cout << "Keycode " << code << std::endl;
	    return (-1);
    }
}

/*
 * get_key -- Read a key from a keyboard and print it
 *
 * Parameters
 * 	fd -- FD of the keyboard
 */
static void get_key(const int fd)
{
    static bool shift = false;	// Are we shifted
    // Event we read from the raw event system
    struct input_event event;

    // Read event, get size
    int read_size = read(fd, &event, sizeof(event));
    if (read_size <= 0) {
	std::cout <<  "Read error when reading event from " << fd << std::endl;
    }
    switch (event.type)
    {
	case EV_KEY:
	    if (verbose)
		std::cout << event.code << " pressed " << event.value << std::endl;

	    if ((event.code == KEY_LEFTSHIFT) || (event.code == KEY_RIGHTSHIFT)) {
		bool old_shift = shift;	// Old value of the shift code
		shift = event.value != 0;
		if (shift != old_shift)
		    std::cout << "Shift: " << shift << std::endl;
	    }
	    else
	    {
		// Get the character pressed
		char ch = xlate(event.code, shift);
		if (ch != 0xFF)
		{
		    if (ch == '\n')
			std::cout << "Key: enter ";
		    else
			std::cout << "Key: " << ch;
		    if (event.value != 0)
			std::cout << " pressed " << std::endl;
		    else
			std::cout << " released " << std::endl;
		}
	    }
	    break;
	case EV_REL:
	    std::cout << event.code << " released " << std::endl;
	    break;
	default:
	    if (verbose)
		std::cout << event.code << " type " << event.type << std::endl;
	    break;
    }
}
/*
 * generic_input -- Read an input device and handle the key presses
 *
 * Parameters
 * 	device -- Device to read
 */
static void generic_input(const char* const device)
{
    while (true) {
	std::cout << "Waiting on keyboard to appear " << std::endl;

	int fd;	// The fd of the device

	// Loop until we get the device
	while (true) {
	    // Get the device
	    fd = open(device, O_RDONLY);
	    if (fd >= 0) {
		break;
	    }
	    sleep(10);
	}
	std::cout << "Keyboard present" << std::endl;
	grab_dev(fd);

	while (access(device, R_OK) == 0) {
	    // Get key code
	    get_key(fd);
	}
	close(fd);
    }
}

int main()
{
    generic_input(GEARHEAD_KEYBOARD);
    return (0);
}
