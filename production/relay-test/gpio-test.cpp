/**
 * @brief Toggle a GPIO pin (wiringPi pin 4) each time Enter is pressed
 */
#include <iostream>
#include <wiringPi.h>
#include <stdlib.h>

static const int PIN=4;	///< wiringPi pin to toggle
/**
 * @brief Toggle the pin each time Enter is pressed
 *
 * @return Never returns
 */
int main() {
    if (wiringPiSetup() != 0) {
	std::cerr << "ERROR: wiringPiSetup returned error" << std::endl;
	exit(8);
    }
    pinMode(PIN, OUTPUT);

    while (true) {
	std::cout << "Low" << std::endl;
	digitalWrite(PIN, LOW);
	std::string cmd;	// Commad
	std::getline(std::cin, cmd);

	std::cout << "High" << std::endl;
	digitalWrite(PIN, HIGH);
	std::getline(std::cin, cmd);
    }
}


