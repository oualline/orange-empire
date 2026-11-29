/**
 * @brief Ring the bell once
 *
 * Usage: ding <ding-us>
 */
#include <iostream>
#include <unistd.h>

#include <wiringPi.h>

static const int BELL_GPIO = 29;	///< wiringPi pin for the bell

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
	std::cerr << "Usage is " << argv[0] << " <ding-ms>" << std::endl;
	exit(8);
    }
    // Time to sleep for the bell
    useconds_t sleep_time = atol(argv[1]);

    wiringPiSetup();	// Setup the GPI
    pinMode(BELL_GPIO, OUTPUT);

    digitalWrite(BELL_GPIO, 1);
    usleep(sleep_time);
    digitalWrite(BELL_GPIO, 0);
    return (0);
}

