/*
 * Diagnose the bell
 *
 * Run the program and enter commands
 */
#include <iostream>

#include <unistd.h>
#include <stdlib.h>
#include <errno.h>
#include <string.h>
#include <poll.h>
#include <sys/wait.h>
#include <stdint.h>


#include "hw.h"

static int beat = 2;	// Time between beets
static int delay_time = 3;	// Time between bell on and off
bool simulate = false;	// Needed for relay
bool verbose = false;		// Chatter
/**
 * sleep for the given sec/10 time
 *
 * @param sleep_time Time to sleep in 1/10 second
 */
void sleep_10(unsigned int sleep_time)
{
    struct timespec to_sleep;
    to_sleep.tv_sec = sleep_time / 10;
    to_sleep.tv_nsec = sleep_time % 10 * 100000000;

    struct timespec remain;

    while (true)
    {
	if (nanosleep(&to_sleep, &remain) == 0)
	    return;
	to_sleep = remain;
    }
}
/**
 * Ding the bell once
 *
 * @param head The head to ding
 */
static void ding(const unsigned short int head)
{
    if (head == 1)
	RELAY("diag", RELAY_NAME::H1_BELL, RELAY_STATE::RELAY_ON);
    else
	RELAY("diag", RELAY_NAME::H2_BELL, RELAY_STATE::RELAY_ON);

    sleep_10(delay_time);	

    if (head == 1)
	RELAY("diag", RELAY_NAME::H1_BELL, RELAY_STATE::RELAY_OFF);
    else
	RELAY("diag", RELAY_NAME::H2_BELL, RELAY_STATE::RELAY_OFF);
}
/**
 * Play shafe and a hair cut
 */
static void shave(void)
{
    // Shave an a haircut
    ding(1);
    sleep_10(beat);

    ding(1);
    sleep_10(beat/2);

    ding(1);
    sleep_10(beat/2);

    ding(1);
    sleep_10(beat);

    ding(1);
    sleep_10(beat*2);

    ding(2);
    sleep_10(beat);

    ding(2);
    sleep_10(beat);
}

int main()
{
    RelaySetup();
    RelayReset();

    std::string cmd;	// Command line
    unsigned short int the_head = 1;	// Head to use

    while (true) 
    {
	std::cout << "Head " << the_head << " Delay:" << delay_time << " Beat: " << beat << std::endl;
	std::cout << "Cmd: ";
	std::getline(std::cin, cmd);

	if (cmd.length() == 0) {
	    ding(the_head);
	    continue;
	}

	switch (cmd.at(0)) {
	    case '1':
		the_head = 1;
		break;
	    case '2':
		the_head = 2;
		break;
	    case 'd':
		delay_time = atol(cmd.c_str() + 1);
		break;
	    case 'b':
		beat = atol(cmd.c_str() + 1);
		break;
	    case 's':
		shave();
		break;
	    case 'x':
		return (0);
	    default:
		std::cout << "1  Set head 1" << std::endl;
		std::cout << "2  Set head 2" << std::endl;
		std::cout << "d<number> Set delay" << std::endl;
		std::cout << "b<number> Set beat" << std::endl;
		std::cout << "s  Play save and haircut" << std::endl;
		break;
	}
    }
}


