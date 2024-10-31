#include <iostream>
#include <unistd.h>

#include <wiringPi.h>

static const int BELL_GPIO = 29;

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

