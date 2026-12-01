/**
 * @brief Ring the bell once
 *
 * Usage: ding <ding-us>
 */
#include <iostream>
#include <stdlib.h>
#include <unistd.h>

#include "gpio.h"

static const char* const BELL_GPIO = "GPIO21";	///< Pin for the bell (wiringPi pin 29)

/**
 * @brief Turn the bell on for the given time, then off
 *
 * @param argc Number of arguments
 * @param argv argv[1] is the ring time in microseconds
 * @return 0
 */
int main(int argc, char* argv[])
{
    if (argc != 2) {
	std::cerr << "Usage is " << argv[0] << " <ding-us>" << std::endl;
	exit(8);
    }
    // Time to sleep for the bell
    useconds_t sleep_time = atol(argv[1]);

    GpioPin Bell(BELL_GPIO);	// The bell
    try {
	Bell.OpenOutput(false);
    }
    catch (const std::exception& error) {
	std::cerr << "Unable to open bell " << BELL_GPIO << ": " << error.what() << std::endl;
	exit(8);
    }

    Bell.Set(true);
    usleep(sleep_time);
    Bell.Set(false);
    return (0);
}
