/**
 * @brief Toggle a GPIO pin (BCM GPIO23, was wiringPi pin 4) each time Enter is pressed
 */
#include <iostream>
#include <string>
#include <stdlib.h>

#include "gpio.h"

static const char* const PIN = "GPIO23";	///< Pin to toggle (wiringPi pin 4)
/**
 * @brief Toggle the pin each time Enter is pressed
 *
 * @return Never returns
 */
int main() {
    GpioPin ThePin(PIN);	// The pin we are toggling
    try {
	ThePin.OpenOutput(false);
    }
    catch (const std::exception& error) {
	std::cerr << "ERROR: Unable to open " << PIN << ": " << error.what() << std::endl;
	exit(8);
    }

    while (true) {
	std::cout << "Low" << std::endl;
	ThePin.Set(false);
	std::string cmd;	// Command
	std::getline(std::cin, cmd);

	std::cout << "High" << std::endl;
	ThePin.Set(true);
	std::getline(std::cin, cmd);
    }
}
