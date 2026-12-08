/**
 * @brief display the status of the silent switch
 */
#include <iostream>
#include <syslog.h>

#include "gpio.h"
#define GEN_INFO
#define GEN_PIN
#include "gpio-list.h"

int main()
{
    std::cout << "Switch is " << GInfo(GPIO_ENUM::SILENT_SWITCH).PinName << 
                 " Pin " << GInfo(GPIO_ENUM::SILENT_SWITCH).Physical << 
                 " Description " << GInfo(GPIO_ENUM::SILENT_SWITCH).Name << 
	    std::endl;
    try {
	GPin(GPIO_ENUM::SILENT_SWITCH).OpenInput();
    }
    catch (std::exception& error) {
	std::cerr << "Unable to open silence switch " << GInfo(GPIO_ENUM::SILENT_SWITCH).PinName << ": " << error.what() << " -- abort",
	exit(8);
    }
    if (GPin(GPIO_ENUM::SILENT_SWITCH).Get() == GPIO_STATE::GPIO_ON) {
	std::cout << "Silent is on" << std::endl;
    } else {
	std::cout << "Silent is off" << std::endl;
    }
    return (0);
}

