/*
 * Run the ACME signals 
 *
 * Usage:
 * 	demo [-v] [-s]
 *
 * 	-v Verbose 
 * 	-s Simulate
 */
#include <iostream>
#include <fstream>

#include <syslog.h>
#include <signal.h>
#include <unistd.h>
#include <stdlib.h>
#include <termios.h>
#include <errno.h>
#include <pthread.h>
#include <string.h>
#include <poll.h>

#include <wiringPi.h>

#define ACME
#include "relay.h"
#include "buttons.h"

// ### fixme -- add options to turn on and things
bool verbose = false;		// Chatter
bool simulate = false;		// Do not do the work

static const int PASSWORD_TIMEOUT = (30 * 1000);	// 30 seconds to enter the password


/********************************************************
 * byebye -- Respond to a termination and stop
 ********************************************************/
static void byebye(int)
{
    exit(0);
}

/********************************************************
 * setup the GPIO stuff				
 ********************************************************/
static void setup_gpio(void)
{
    if (wiringPiSetup() != 0) {
	std::cerr << "ERROR: wiringPiSetup failed" << std::endl;
	exit(8);
    }
    pinMode(GPIO_START_BUTTON, INPUT);	// Start button is an input

    // Add in the pull up resistor
    pullUpDnControl(GPIO_START_BUTTON, PUD_UP);
}

/********************************************************
 * main_loop -- process everything for the outer loop
 ********************************************************/
static void main_loop()
{
    while (true)
    {
	std::cout << "Button loop\r" << std::endl;
	waitForInterrupt(GPIO_START_BUTTON, -1);

	while (true)
	{
	    if (digitalRead(GPIO_START_BUTTON) != 0)
	    {
		std::cout << "### signal stuff here\r" << std::endl;
		sleep(10);
		std::cout << "## demo done\r" << std::endl;
	    }
	}
    }
}

int main()
{
    setup_gpio();
    signal(SIGTERM, byebye);
    signal(SIGINT, byebye);
    relay_setup();

    main_loop();
    // not reached
}
