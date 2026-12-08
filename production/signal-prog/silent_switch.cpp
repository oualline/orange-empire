/**
 * @brief display the status of the silent switch
 */
#include <iostream>
#include <syslog.h>

#include "gpio.h"
static const char* const SILENT_SWITCH = "GPIO23";	///< GPIO for silence
static GpioPin SilentGPIO(SILENT_SWITCH);		///< The pin for silence

int main()
{
    try {
	SilentGPIO.OpenInput();
    }
    catch (std::exception& error) {
	std::cerr << "Unable to open silence switch " << SILENT_SWITCH << ": " << error.what() << " -- abort",
	exit(8);
    }
    if (SilentGPIO.Get() == GPIO_STATE::GPIO_ON) {
	std::cout << "Silent is on" << std::endl;
    } else {
	std::cout << "Silent is off" << std::endl;
    }
    return (0);
}

